/*
 * Zaid Asim — Portable ISO C99 .rpak Asset Compiler (tools/rpak_packer.c)
 * Zero external dependencies (no libpng, no cJSON). Zero __attribute__((packed)).
 *
 * Usage:
 *   rpak_packer [--manifest assets_src/manifest.json]
 *               [--palettes assets_src/palettes/master_palettes.json]
 *               [--out-rpak builds/v1/assets_tier1.rpak]
 *               [--out-ids  src/assets/asset_ids.h]
 *               [--out-pals src/assets/embedded_palettes.h]
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RPAK_MAGIC         0x4B415052U /* "RPAK" LE */
#define RPAK_FORMAT_VER    1U
#define RPAK_HEADER_BYTES  32U
#define RPAK_ENTRY_BYTES   24U
#define RPAK_LRU_SLOT_MAX  512U
#define MAX_ASSETS         512U
#define MAX_PALETTES       128U
#define MAX_NAME_LEN       64U
#define MAX_PATH_LEN       256U

typedef struct {
    uint16_t semantic_id;
    uint16_t fallback_id;
    uint16_t width_px;
    uint16_t height_px;
    uint8_t  anchor_x;
    uint8_t  anchor_y;
    uint8_t  frame_count;
    uint8_t  default_palette;
    uint16_t flags;
    char     enum_name[MAX_NAME_LEN];
    char     idx_file[MAX_PATH_LEN];
    uint32_t frame_table_off;
    uint32_t unpacked_frame_sz;
} AssetSpec;

typedef struct {
    uint16_t colors[16];
} PaletteBank;

/* ---------- Little-Endian Writers ---------- */
static void wr_u16_le(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFU);
    p[1] = (uint8_t)((v >> 8) & 0xFFU);
}

static void wr_u32_le(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFU);
    p[1] = (uint8_t)((v >> 8) & 0xFFU);
    p[2] = (uint8_t)((v >> 16) & 0xFFU);
    p[3] = (uint8_t)((v >> 24) & 0xFFU);
}

static uint16_t rd_u16_le(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

/* ---------- IEEE CRC32 ---------- */
static uint32_t crc32_compute(const uint8_t *data, size_t len) {
    uint32_t crc = 0xFFFFFFFFU;
    size_t i;
    int b;
    for (i = 0; i < len; ++i) {
        crc ^= (uint32_t)data[i];
        for (b = 0; b < 8; ++b) {
            if (crc & 1U) {
                crc = (crc >> 1) ^ 0xEDB88320U;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc ^ 0xFFFFFFFFU;
}

/* ---------- File I/O Helpers ---------- */
static uint8_t *slurp_file(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    long sz;
    uint8_t *buf;
    size_t rd;
    if (!f) {
        fprintf(stderr, "ERROR: cannot open '%s'\n", path);
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    sz = ftell(f);
    if (sz < 0) { fclose(f); return NULL; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return NULL; }
    buf = (uint8_t *)malloc((size_t)sz + 1U);
    if (!buf) { fclose(f); return NULL; }
    rd = fread(buf, 1U, (size_t)sz, f);
    fclose(f);
    if (rd != (size_t)sz) { free(buf); return NULL; }
    buf[sz] = 0;
    *out_len = (size_t)sz;
    return buf;
}

/* ---------- Minimal JSON Field Extractors ---------- */
static bool extract_str(const char *obj, const char *end, const char *key, char *out, size_t out_cap) {
    char pat[80];
    const char *p;
    const char *q;
    size_t n;
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    p = strstr(obj, pat);
    if (!p || p >= end) return false;
    p = strchr(p + strlen(pat), ':');
    if (!p || p >= end) return false;
    p = strchr(p, '"');
    if (!p || p >= end) return false;
    ++p;
    q = strchr(p, '"');
    if (!q || q >= end) return false;
    n = (size_t)(q - p);
    if (n >= out_cap) n = out_cap - 1U;
    memcpy(out, p, n);
    out[n] = '\0';
    return true;
}

static bool extract_u32(const char *obj, const char *end, const char *key, uint32_t *out) {
    char pat[80];
    const char *p;
    unsigned long v;
    char *ep = NULL;
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    p = strstr(obj, pat);
    if (!p || p >= end) return false;
    p = strchr(p + strlen(pat), ':');
    if (!p || p >= end) return false;
    ++p;
    while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) ++p;
    v = strtoul(p, &ep, 0);
    if (ep == p) return false;
    *out = (uint32_t)v;
    return true;
}

/* ---------- Parse master_palettes.json ---------- */
static bool parse_palettes_json(const char *text, PaletteBank *banks, uint16_t *out_count) {
    const char *p = strstr(text, "\"banks\"");
    uint16_t count = 0;
    if (!p) {
        fprintf(stderr, "ERROR: 'banks' missing in palettes JSON\n");
        return false;
    }
    while ((p = strstr(p, "\"rgb565\"")) != NULL) {
        const char *arr = strchr(p, '[');
        const char *arr_end;
        int i;
        if (!arr) return false;
        arr_end = strchr(arr, ']');
        if (!arr_end) return false;
        if (count >= MAX_PALETTES) {
            fprintf(stderr, "ERROR: too many palette banks (> %u)\n", MAX_PALETTES);
            return false;
        }
        p = arr + 1;
        for (i = 0; i < 16; ++i) {
            const char *q = strstr(p, "0x");
            if (!q || q >= arr_end) {
                fprintf(stderr, "ERROR: bank %u missing color %d\n", (unsigned)count, i);
                return false;
            }
            banks[count].colors[i] = (uint16_t)strtoul(q, NULL, 16);
            p = q + 2;
        }
        ++count;
        p = arr_end + 1;
    }
    if (count == 0) return false;
    *out_count = count;
    return true;
}

/* ---------- Parse manifest.json ---------- */
static bool parse_manifest_json(const char *text, AssetSpec *specs, uint16_t *out_count) {
    const char *p = strstr(text, "\"assets\"");
    uint16_t count = 0;
    if (!p) {
        fprintf(stderr, "ERROR: 'assets' array missing in manifest\n");
        return false;
    }
    p = strchr(p, '[');
    if (!p) return false;
    ++p;
    while (p && *p) {
        const char *obj = strchr(p, '{');
        const char *end;
        uint32_t v;
        if (!obj) break;
        end = strchr(obj, '}');
        if (!end) break;
        if (count >= MAX_ASSETS) {
            fprintf(stderr, "ERROR: exceeded MAX_ASSETS\n");
            return false;
        }
        memset(&specs[count], 0, sizeof(AssetSpec));
        if (!extract_u32(obj, end, "semantic_id", &v)) return false;
        specs[count].semantic_id = (uint16_t)v;
        if (!extract_u32(obj, end, "fallback_id", &v)) return false;
        specs[count].fallback_id = (uint16_t)v;
        if (!extract_u32(obj, end, "width_px", &v)) return false;
        specs[count].width_px = (uint16_t)v;
        if (!extract_u32(obj, end, "height_px", &v)) return false;
        specs[count].height_px = (uint16_t)v;
        if (!extract_u32(obj, end, "anchor_x", &v)) return false;
        specs[count].anchor_x = (uint8_t)v;
        if (!extract_u32(obj, end, "anchor_y", &v)) return false;
        specs[count].anchor_y = (uint8_t)v;
        if (!extract_u32(obj, end, "frame_count", &v)) return false;
        specs[count].frame_count = (uint8_t)v;
        if (!extract_u32(obj, end, "default_palette", &v)) return false;
        specs[count].default_palette = (uint8_t)v;
        if (!extract_u32(obj, end, "flags", &v)) v = 0;
        specs[count].flags = (uint16_t)v;
        if (!extract_str(obj, end, "enum_name", specs[count].enum_name, MAX_NAME_LEN)) return false;
        if (!extract_str(obj, end, "idx_file", specs[count].idx_file, MAX_PATH_LEN)) return false;
        ++count;
        p = end + 1;
    }
    *out_count = count;
    return count > 0;
}

/* ---------- Sort ascending by semantic_id ---------- */
static int cmp_asset_spec(const void *a, const void *b) {
    const AssetSpec *sa = (const AssetSpec *)a;
    const AssetSpec *sb = (const AssetSpec *)b;
    if (sa->semantic_id < sb->semantic_id) return -1;
    if (sa->semantic_id > sb->semantic_id) return 1;
    return 0;
}

static bool has_semantic_id(const AssetSpec *specs, uint16_t count, uint16_t id) {
    uint16_t i;
    for (i = 0; i < count; ++i) {
        if (specs[i].semantic_id == id) return true;
    }
    return false;
}

/* ---------- RLE4 Byte-Stream Encoder ---------- */
/* ctrl & 0x80: run of (ctrl & 0x7F) + 2 bytes of next byte
 * ctrl < 0x80: literal of (ctrl & 0x7F) + 1 following bytes */
static size_t rle4_encode(const uint8_t *in, size_t in_len, uint8_t *out, size_t out_cap) {
    size_t i = 0;
    size_t o = 0;
    while (i < in_len) {
        size_t run = 1;
        while (i + run < in_len && run < 129U && in[i + run] == in[i]) {
            ++run;
        }
        if (run >= 2U) {
            if (o + 2U > out_cap) return 0;
            out[o++] = (uint8_t)(0x80U | (run - 2U));
            out[o++] = in[i];
            i += run;
        } else {
            size_t lit = 1;
            while (i + lit < in_len && lit < 128U) {
                if (i + lit + 1U < in_len && in[i + lit] == in[i + lit + 1U]) {
                    break;
                }
                ++lit;
            }
            if (o + 1U + lit > out_cap) return 0;
            out[o++] = (uint8_t)(lit - 1U);
            memcpy(out + o, in + i, lit);
            o += lit;
            i += lit;
        }
    }
    return o;
}

/* ---------- Growable Output Buffer ---------- */
typedef struct {
    uint8_t *data;
    size_t   len;
    size_t   cap;
} ByteBuf;

static bool buf_reserve(ByteBuf *b, size_t extra) {
    size_t need = b->len + extra;
    size_t ncap;
    uint8_t *nd;
    if (need <= b->cap) return true;
    ncap = b->cap ? b->cap : 4096U;
    while (ncap < need) ncap *= 2U;
    nd = (uint8_t *)realloc(b->data, ncap);
    if (!nd) return false;
    b->data = nd;
    b->cap = ncap;
    return true;
}

static bool buf_append(ByteBuf *b, const uint8_t *src, size_t n) {
    if (!buf_reserve(b, n)) return false;
    memcpy(b->data + b->len, src, n);
    b->len += n;
    return true;
}

/* ---------- Frame-Blob Deduplication Hash Table (FNV-1a + memcmp) ---------- */
typedef struct {
    uint32_t hash;
    uint32_t rel_off; /* offset in payload.data where [u16 len, rle bytes] starts */
    uint16_t rlen;
    uint8_t  used;
    uint8_t  pad;
} BlobDedupEntry;

typedef struct {
    BlobDedupEntry *slots;
    size_t          cap;
    size_t          count;
} BlobDedupTable;

static uint32_t fnv1a_hash(const uint8_t *data, size_t len) {
    uint32_t h = 2166136261U;
    size_t i;
    for (i = 0; i < len; ++i) {
        h ^= (uint32_t)data[i];
        h *= 16777619U;
    }
    return h;
}

static bool dedup_init(BlobDedupTable *t, size_t initial_cap) {
    t->slots = (BlobDedupEntry *)calloc(initial_cap, sizeof(BlobDedupEntry));
    if (!t->slots) return false;
    t->cap = initial_cap;
    t->count = 0U;
    return true;
}

static void dedup_free(BlobDedupTable *t) {
    free(t->slots);
    t->slots = NULL;
    t->cap = 0U;
    t->count = 0U;
}

static bool dedup_grow(BlobDedupTable *t) {
    size_t new_cap = t->cap * 2U;
    BlobDedupEntry *nslots = (BlobDedupEntry *)calloc(new_cap, sizeof(BlobDedupEntry));
    size_t i;
    if (!nslots) return false;
    for (i = 0; i < t->cap; ++i) {
        if (t->slots[i].used) {
            size_t idx = (size_t)t->slots[i].hash & (new_cap - 1U);
            while (nslots[idx].used) {
                idx = (idx + 1U) & (new_cap - 1U);
            }
            nslots[idx] = t->slots[i];
        }
    }
    free(t->slots);
    t->slots = nslots;
    t->cap = new_cap;
    return true;
}

static bool dedup_find(
    const BlobDedupTable *t,
    const ByteBuf *payload,
    uint32_t hash,
    const uint8_t *rle,
    uint16_t rlen,
    uint32_t *out_rel_off
) {
    size_t idx = (size_t)hash & (t->cap - 1U);
    while (t->slots[idx].used) {
        const BlobDedupEntry *e = &t->slots[idx];
        if (e->hash == hash && e->rlen == rlen &&
            e->rel_off + 2U + (uint32_t)rlen <= payload->len &&
            memcmp(payload->data + e->rel_off + 2U, rle, (size_t)rlen) == 0) {
            *out_rel_off = e->rel_off;
            return true;
        }
        idx = (idx + 1U) & (t->cap - 1U);
    }
    return false;
}

static bool dedup_insert(BlobDedupTable *t, uint32_t hash, uint32_t rel_off, uint16_t rlen) {
    size_t idx;
    if ((t->count + 1U) * 2U > t->cap) {
        if (!dedup_grow(t)) return false;
    }
    idx = (size_t)hash & (t->cap - 1U);
    while (t->slots[idx].used) {
        idx = (idx + 1U) & (t->cap - 1U);
    }
    t->slots[idx].hash = hash;
    t->slots[idx].rel_off = rel_off;
    t->slots[idx].rlen = rlen;
    t->slots[idx].used = 1U;
    t->slots[idx].pad = 0U;
    ++t->count;
    return true;
}

/* ---------- Emit src/assets/asset_ids.h ---------- */
static bool write_asset_ids_h(const char *path, const AssetSpec *specs, uint16_t count, uint16_t pal_count) {
    FILE *f = fopen(path, "w");
    uint16_t i;
    if (!f) {
        fprintf(stderr, "ERROR: cannot write '%s'\n", path);
        return false;
    }
    fprintf(f, "/* AUTO-GENERATED by tools/rpak_packer.c — DO NOT EDIT BY HAND */\n");
    fprintf(f, "#ifndef RELIC_ASSET_IDS_H\n#define RELIC_ASSET_IDS_H\n\n");
    fprintf(f, "/* 4bpp packing convention: low nibble = even X, high nibble = odd X */\n");
    fprintf(f, "#define RPAK_TIER1_ASSET_COUNT     %uU\n", (unsigned)count);
    fprintf(f, "#define RPAK_TIER1_PALETTE_COUNT   %uU\n", (unsigned)pal_count);
    fprintf(f, "#define RPAK_LRU_SLOT_BYTES        %uU\n\n", (unsigned)RPAK_LRU_SLOT_MAX);

    fprintf(f, "/* Named Master Palette Banks (0..15) */\n");
    fprintf(f, "enum {\n");
    fprintf(f, "    PAL_WORLD_DAY       = 0,\n");
    fprintf(f, "    PAL_WORLD_DAWN      = 1,\n");
    fprintf(f, "    PAL_WORLD_DUSK      = 2,\n");
    fprintf(f, "    PAL_WORLD_NIGHT     = 3,\n");
    fprintf(f, "    PAL_DUNGEON         = 4,\n");
    fprintf(f, "    PAL_HERO_DEFAULT    = 5,\n");
    fprintf(f, "    PAL_WATER_CYCLE     = 6,\n");
    fprintf(f, "    PAL_TORCH_FORGE     = 7,\n");
    fprintf(f, "    PAL_STALKER_HUNTER  = 8,\n");
    fprintf(f, "    PAL_STALKER_TRAPPER = 9,\n");
    fprintf(f, "    PAL_STALKER_LURKER  = 10,\n");
    fprintf(f, "    PAL_MOB_SLIME       = 11,\n");
    fprintf(f, "    PAL_MOB_SCARAB      = 12,\n");
    fprintf(f, "    PAL_MOB_BAT         = 13,\n");
    fprintf(f, "    PAL_MOB_BONE        = 14,\n");
    fprintf(f, "    PAL_UI_AND_WEAPONS  = 15\n");
    fprintf(f, "};\n\n");

    fprintf(f, "/* Customization Ramp Bank Bases inside .rpak */\n");
    fprintf(f, "#define PAL_RAMP_SKIN_BANK_BASE    16U\n");
    fprintf(f, "#define PAL_RAMP_SKIN_COUNT        6U\n");
    fprintf(f, "#define PAL_RAMP_HAIR_BANK_BASE    18U\n");
    fprintf(f, "#define PAL_RAMP_HAIR_COUNT        8U\n");
    fprintf(f, "#define PAL_RAMP_TUNIC_BANK_BASE   20U\n");
    fprintf(f, "#define PAL_RAMP_TUNIC_COUNT       16U\n");
    fprintf(f, "#define PAL_RAMP_BOOTS_BANK_BASE   24U\n");
    fprintf(f, "#define PAL_RAMP_BOOTS_COUNT       8U\n\n");

    fprintf(f, "/* Character 96-frame layout (Body / Hair / Cloak 16x24, anchor (8,22)):\n");
    fprintf(f, " *   S: Idle 0..15,  Walk 16..31\n");
    fprintf(f, " *   N: Idle 32..47, Walk 48..63\n");
    fprintf(f, " *   E: Idle 64..79, Walk 80..95  (West flips East in blitter!)\n");
    fprintf(f, " * Weapon/Pickaxe 48-frame layout (32x32, anchor (16,16)):\n");
    fprintf(f, " *   S: 0..15, N: 16..31, E: 32..47 (West flips East!)\n");
    fprintf(f, " * Font 5x7 layout (96x8 x 6 frames = ASCII 32..127, 16 glyphs/frame of 6x8) */\n");
    fprintf(f, "#define CHAR_IDLE_FRAMES_PER_DIR   16U\n");
    fprintf(f, "#define CHAR_WALK_FRAMES_PER_DIR   16U\n");
    fprintf(f, "#define CHAR_FRAMES_PER_DIR        32U\n");
    fprintf(f, "#define WEAPON_FRAMES_PER_DIR      16U\n\n");

    fprintf(f, "enum {\n");
    for (i = 0; i < count; ++i) {
        fprintf(f, "    %s = %u%s\n",
                specs[i].enum_name,
                (unsigned)specs[i].semantic_id,
                (i + 1U < count) ? "," : "");
    }
    fprintf(f, "};\n\n#endif /* RELIC_ASSET_IDS_H */\n");
    fclose(f);
    return true;
}

/* ---------- Emit src/assets/embedded_palettes.h ---------- */
static bool write_embedded_palettes_h(const char *path, const PaletteBank *banks, uint16_t pal_count) {
    FILE *f = fopen(path, "w");
    uint16_t b;
    int i;
    if (!f) {
        fprintf(stderr, "ERROR: cannot write '%s'\n", path);
        return false;
    }
    fprintf(f, "/* AUTO-GENERATED by tools/rpak_packer.c — .rpak remains authoritative */\n");
    fprintf(f, "#ifndef RELIC_EMBEDDED_PALETTES_H\n#define RELIC_EMBEDDED_PALETTES_H\n\n");
    fprintf(f, "#include <stdint.h>\n\n");
    fprintf(f, "#define EMBEDDED_PALETTE_BANK_COUNT %uU\n\n", (unsigned)pal_count);
    fprintf(f, "static const uint16_t g_embedded_palettes_rgb565[%uU][16U] = {\n", (unsigned)pal_count);
    for (b = 0; b < pal_count; ++b) {
        fprintf(f, "    { ");
        for (i = 0; i < 16; ++i) {
            fprintf(f, "0x%04XU%s", (unsigned)banks[b].colors[i], (i < 15) ? ", " : "");
        }
        fprintf(f, " }%s\n", (b + 1U < pal_count) ? "," : "");
    }
    fprintf(f, "};\n\n#endif /* RELIC_EMBEDDED_PALETTES_H */\n");
    fclose(f);
    return true;
}

int main(int argc, char **argv) {
    const char *manifest_path = "assets_src/manifest.json";
    const char *palettes_path = "assets_src/palettes/master_palettes.json";
    const char *out_rpak = "builds/v1/assets_tier1.rpak";
    const char *out_ids = "src/assets/asset_ids.h";
    const char *out_pals = "src/assets/embedded_palettes.h";
    int a;
    size_t text_len = 0;
    uint8_t *manifest_raw;
    uint8_t *palettes_raw;
    PaletteBank banks[MAX_PALETTES];
    AssetSpec specs[MAX_ASSETS];
    uint16_t pal_count = 0;
    uint16_t asset_count = 0;
    uint16_t i;
    uint32_t palette_offset;
    uint32_t payload_offset;
    ByteBuf payload = { NULL, 0, 0 };
    uint32_t *frame_table_offsets = NULL;
    uint8_t header[RPAK_HEADER_BYTES];
    uint8_t *dir_bytes = NULL;
    uint8_t *pal_bytes = NULL;
    FILE *outf;
    size_t total_raw_bytes = 0;
    size_t total_frames = 0;
    BlobDedupTable dedup = { NULL, 0U, 0U };
    size_t unique_blobs = 0;
    size_t dedup_hits = 0;
    size_t dedup_saved_bytes = 0;

    for (a = 1; a < argc; ++a) {
        if (strcmp(argv[a], "--manifest") == 0 && a + 1 < argc) manifest_path = argv[++a];
        else if (strcmp(argv[a], "--palettes") == 0 && a + 1 < argc) palettes_path = argv[++a];
        else if (strcmp(argv[a], "--out-rpak") == 0 && a + 1 < argc) out_rpak = argv[++a];
        else if (strcmp(argv[a], "--out-ids") == 0 && a + 1 < argc) out_ids = argv[++a];
        else if (strcmp(argv[a], "--out-pals") == 0 && a + 1 < argc) out_pals = argv[++a];
    }

    manifest_raw = slurp_file(manifest_path, &text_len);
    if (!manifest_raw) return 1;
    palettes_raw = slurp_file(palettes_path, &text_len);
    if (!palettes_raw) { free(manifest_raw); return 1; }

    if (!parse_palettes_json((const char *)palettes_raw, banks, &pal_count)) return 1;
    if (!parse_manifest_json((const char *)manifest_raw, specs, &asset_count)) return 1;
    free(manifest_raw);
    free(palettes_raw);

    qsort(specs, asset_count, sizeof(AssetSpec), cmp_asset_spec);

    /* Hard compile-time validation gates */
    for (i = 0; i < asset_count; ++i) {
        if (i > 0 && specs[i].semantic_id == specs[i - 1].semantic_id) {
            fprintf(stderr, "ERROR: duplicate semantic_id %u\n", (unsigned)specs[i].semantic_id);
            return 1;
        }
        if ((specs[i].width_px & 1U) != 0U || specs[i].width_px == 0U || specs[i].height_px == 0U) {
            fprintf(stderr, "ERROR: asset '%s' bad dims %ux%u (even width required!)\n",
                    specs[i].enum_name, (unsigned)specs[i].width_px, (unsigned)specs[i].height_px);
            return 1;
        }
        if (specs[i].frame_count == 0U) {
            fprintf(stderr, "ERROR: asset '%s' has 0 frames\n", specs[i].enum_name);
            return 1;
        }
        if (specs[i].default_palette >= pal_count) {
            fprintf(stderr, "ERROR: asset '%s' palette %u >= %u\n",
                    specs[i].enum_name, (unsigned)specs[i].default_palette, (unsigned)pal_count);
            return 1;
        }
        if (!has_semantic_id(specs, asset_count, specs[i].fallback_id)) {
            fprintf(stderr, "ERROR: asset '%s' invalid fallback_id %u\n",
                    specs[i].enum_name, (unsigned)specs[i].fallback_id);
            return 1;
        }
        specs[i].unpacked_frame_sz = (uint32_t)(specs[i].width_px / 2U) * (uint32_t)specs[i].height_px;
        if (specs[i].unpacked_frame_sz > RPAK_LRU_SLOT_MAX) {
            fprintf(stderr, "ERROR: asset '%s' unpacked frame %u > LRU slot %u\n",
                    specs[i].enum_name, (unsigned)specs[i].unpacked_frame_sz, (unsigned)RPAK_LRU_SLOT_MAX);
            return 1;
        }
    }

    palette_offset = RPAK_HEADER_BYTES + (uint32_t)asset_count * RPAK_ENTRY_BYTES;
    payload_offset = palette_offset + (uint32_t)pal_count * 32U;

    if (!dedup_init(&dedup, 2048U)) return 1;

    /* Encode all assets & frames into payload ByteBuf */
    for (i = 0; i < asset_count; ++i) {
        size_t idx_len = 0;
        uint8_t *idx = slurp_file(specs[i].idx_file, &idx_len);
        uint16_t iw, ih;
        uint8_t ifc;
        size_t expect_px;
        uint8_t fidx;
        uint32_t tbl_pos;
        uint8_t packed[RPAK_LRU_SLOT_MAX];
        uint8_t rle[RPAK_LRU_SLOT_MAX * 2U];

        if (!idx) return 1;
        if (idx_len < 10U || memcmp(idx, "IDX4", 4) != 0) {
            fprintf(stderr, "ERROR: invalid IDX4 header in '%s'\n", specs[i].idx_file);
            free(idx);
            return 1;
        }
        iw = rd_u16_le(idx + 4);
        ih = rd_u16_le(idx + 6);
        ifc = idx[8];
        if (iw != specs[i].width_px || ih != specs[i].height_px || ifc != specs[i].frame_count) {
            fprintf(stderr, "ERROR: IDX4 dims mismatch for '%s'\n", specs[i].enum_name);
            free(idx);
            return 1;
        }
        expect_px = (size_t)iw * (size_t)ih * (size_t)ifc;
        if (idx_len != 10U + expect_px) {
            fprintf(stderr, "ERROR: IDX4 size mismatch for '%s'\n", specs[i].enum_name);
            free(idx);
            return 1;
        }

        /* Reserve frame offset table [frame_count * 4 bytes] inside payload */
        tbl_pos = (uint32_t)payload.len;
        specs[i].frame_table_off = payload_offset + tbl_pos;
        frame_table_offsets = (uint32_t *)calloc(ifc, sizeof(uint32_t));
        if (!frame_table_offsets) { free(idx); return 1; }
        {
            uint8_t zeros[256 * 4];
            memset(zeros, 0, (size_t)ifc * 4U);
            if (!buf_append(&payload, zeros, (size_t)ifc * 4U)) { free(idx); free(frame_table_offsets); return 1; }
        }

        for (fidx = 0; fidx < ifc; ++fidx) {
            const uint8_t *src = idx + 10U + (size_t)fidx * (size_t)iw * (size_t)ih;
            size_t p_pos = 0;
            size_t rlen;
            uint8_t len_hdr[2];
            uint32_t y, x;
            uint8_t used_mask[16];
            unsigned uniq = 0;
            memset(used_mask, 0, sizeof(used_mask));

            for (y = 0; y < ih; ++y) {
                for (x = 0; x < iw; x += 2U) {
                    uint8_t c0 = src[y * iw + x];
                    uint8_t c1 = src[y * iw + x + 1U];
                    if (c0 > 15U || c1 > 15U) {
                        fprintf(stderr, "ERROR: asset '%s' color index > 15\n", specs[i].enum_name);
                        free(idx);
                        free(frame_table_offsets);
                        return 1;
                    }
                    used_mask[c0] = 1U;
                    used_mask[c1] = 1U;
                    packed[p_pos++] = (uint8_t)((c0 & 0x0FU) | ((c1 & 0x0FU) << 4));
                }
            }
            for (x = 0; x < 16U; ++x) uniq += used_mask[x];
            if (uniq > 16U) {
                fprintf(stderr, "ERROR: asset '%s' > 16 colors\n", specs[i].enum_name);
                free(idx);
                free(frame_table_offsets);
                return 1;
            }

            total_raw_bytes += p_pos;
            ++total_frames;

            rlen = rle4_encode(packed, p_pos, rle, sizeof(rle));
            if (rlen == 0U || rlen > 65535U) {
                fprintf(stderr, "ERROR: RLE4 encode failed for '%s' frame %u\n",
                        specs[i].enum_name, (unsigned)fidx);
                free(idx);
                free(frame_table_offsets);
                return 1;
            }

            {
                uint32_t h = fnv1a_hash(rle, rlen);
                uint32_t existing_rel = 0U;
                if (dedup_find(&dedup, &payload, h, rle, (uint16_t)rlen, &existing_rel)) {
                    frame_table_offsets[fidx] = payload_offset + existing_rel;
                    ++dedup_hits;
                    dedup_saved_bytes += 2U + rlen;
                } else {
                    uint32_t rel_off = (uint32_t)payload.len;
                    frame_table_offsets[fidx] = payload_offset + rel_off;
                    wr_u16_le(len_hdr, (uint16_t)rlen);
                    if (!buf_append(&payload, len_hdr, 2U) || !buf_append(&payload, rle, rlen) ||
                        !dedup_insert(&dedup, h, rel_off, (uint16_t)rlen)) {
                        free(idx);
                        free(frame_table_offsets);
                        dedup_free(&dedup);
                        return 1;
                    }
                    ++unique_blobs;
                }
            }
        }

        /* Patch absolute frame offsets table back into payload */
        for (fidx = 0; fidx < ifc; ++fidx) {
            wr_u32_le(payload.data + tbl_pos + (size_t)fidx * 4U, frame_table_offsets[fidx]);
        }
        free(frame_table_offsets);
        frame_table_offsets = NULL;
        free(idx);
    }

    /* Serialize Directory Entries (strict 24B LE each) */
    dir_bytes = (uint8_t *)calloc(asset_count, RPAK_ENTRY_BYTES);
    pal_bytes = (uint8_t *)calloc(pal_count, 32U);
    if (!dir_bytes || !pal_bytes) return 1;

    for (i = 0; i < asset_count; ++i) {
        uint8_t *e = dir_bytes + (size_t)i * RPAK_ENTRY_BYTES;
        wr_u16_le(e + 0, specs[i].semantic_id);
        wr_u16_le(e + 2, specs[i].fallback_id);
        wr_u16_le(e + 4, specs[i].width_px);
        wr_u16_le(e + 6, specs[i].height_px);
        e[8]  = specs[i].anchor_x;
        e[9]  = specs[i].anchor_y;
        e[10] = specs[i].frame_count;
        e[11] = 0U; /* PIXFMT_4BPP_INDEXED */
        e[12] = specs[i].default_palette;
        e[13] = 1U; /* RLE4 compression */
        wr_u16_le(e + 14, specs[i].flags);
        wr_u32_le(e + 16, specs[i].frame_table_off);
        wr_u32_le(e + 20, specs[i].unpacked_frame_sz);
    }

    /* Serialize Palettes (RGB565 LE) */
    for (i = 0; i < pal_count; ++i) {
        int c;
        for (c = 0; c < 16; ++c) {
            wr_u16_le(pal_bytes + (size_t)i * 32U + (size_t)c * 2U, banks[i].colors[c]);
        }
    }

    /* Serialize 32-byte Header (strict LE, CRC32 over bytes 0..23 & payload) */
    memset(header, 0, sizeof(header));
    wr_u32_le(header + 0, RPAK_MAGIC);
    wr_u16_le(header + 4, RPAK_FORMAT_VER);
    header[6] = 1U;  /* quality_tier = 1 */
    header[7] = 16U; /* base_tile_px = 16 */
    wr_u16_le(header + 8, asset_count);
    wr_u16_le(header + 10, pal_count);
    wr_u32_le(header + 12, palette_offset);
    wr_u32_le(header + 16, payload_offset);
    wr_u32_le(header + 20, (uint32_t)payload.len);
    wr_u32_le(header + 24, crc32_compute(header, 24U));
    wr_u32_le(header + 28, crc32_compute(payload.data, payload.len));

    outf = fopen(out_rpak, "wb");
    if (!outf) {
        fprintf(stderr, "ERROR: cannot write '%s'\n", out_rpak);
        return 1;
    }
    if (fwrite(header, 1U, RPAK_HEADER_BYTES, outf) != RPAK_HEADER_BYTES ||
        fwrite(dir_bytes, 1U, (size_t)asset_count * RPAK_ENTRY_BYTES, outf) != (size_t)asset_count * RPAK_ENTRY_BYTES ||
        fwrite(pal_bytes, 1U, (size_t)pal_count * 32U, outf) != (size_t)pal_count * 32U ||
        fwrite(payload.data, 1U, payload.len, outf) != payload.len) {
        fprintf(stderr, "ERROR: write failure for '%s'\n", out_rpak);
        fclose(outf);
        return 1;
    }
    fclose(outf);

    if (!write_asset_ids_h(out_ids, specs, asset_count, pal_count)) return 1;
    if (!write_embedded_palettes_h(out_pals, banks, pal_count)) return 1;

    printf("Packed '%s': %u assets, %lu frames, %u palettes\n",
           out_rpak, (unsigned)asset_count, (unsigned long)total_frames, (unsigned)pal_count);
    printf("Frame dedupe: %lu frame refs -> %lu unique blobs (%lu deduped, saved %lu B / %.2f KB)\n",
           (unsigned long)total_frames,
           (unsigned long)unique_blobs,
           (unsigned long)dedup_hits,
           (unsigned long)dedup_saved_bytes,
           (double)dedup_saved_bytes / 1024.0);
    printf("Raw 4bpp payload: %lu B -> RLE4 payload: %lu B (%.1f%% ratio)\n",
           (unsigned long)total_raw_bytes,
           (unsigned long)payload.len,
           total_raw_bytes ? (100.0 * (double)payload.len / (double)total_raw_bytes) : 0.0);
    printf("Total .rpak file size: %lu B (%.2f KB)\n",
           (unsigned long)(payload_offset + payload.len),
           (double)(payload_offset + payload.len) / 1024.0);

    dedup_free(&dedup);
    free(dir_bytes);
    free(pal_bytes);
    free(payload.data);
    return 0;
}
