#include "mod_assets.h"
#include <string.h>

/* ---------- Explicit Little-Endian Readers (no packed structs / UB casts) ---------- */
static uint16_t rd_u16_le(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t rd_u32_le(const uint8_t *p) {
    return ((uint32_t)p[0]) |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

/* ---------- IEEE CRC32 ---------- */
static uint32_t crc32_calc(const uint8_t *data, size_t len) {
    uint32_t crc = 0xFFFFFFFFU;
    size_t i;
    int b;
    for (i = 0; i < len; ++i) {
        crc ^= (uint32_t)data[i];
        for (b = 0; b < 8; ++b) {
            if ((crc & 1U) != 0U) {
                crc = (crc >> 1) ^ 0xEDB88320U;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc ^ 0xFFFFFFFFU;
}

/* ---------- Parsed Directory Entry (natural C struct in RAM) ---------- */
typedef struct {
    uint16_t semantic_id;
    uint16_t fallback_id;
    uint16_t width_px;
    uint16_t height_px;
    uint8_t  anchor_x;
    uint8_t  anchor_y;
    uint8_t  frame_count;
    uint8_t  pixel_format;
    uint8_t  default_palette;
    uint8_t  compression;
    uint16_t flags;
    uint32_t frame_table_off;
    uint32_t unpacked_frame_sz;
} RpakDirEntry;

static bool read_entry(const AssetManager *mgr, uint16_t idx, RpakDirEntry *out) {
    size_t off;
    const uint8_t *e;
    if (idx >= mgr->asset_count) return false;
    off = RPAK_HEADER_BYTES + (size_t)idx * RPAK_ENTRY_BYTES;
    if (off + RPAK_ENTRY_BYTES > mgr->rpak_len) return false;
    e = mgr->rpak_data + off;
    out->semantic_id       = rd_u16_le(e + 0);
    out->fallback_id       = rd_u16_le(e + 2);
    out->width_px          = rd_u16_le(e + 4);
    out->height_px         = rd_u16_le(e + 6);
    out->anchor_x          = e[8];
    out->anchor_y          = e[9];
    out->frame_count       = e[10];
    out->pixel_format      = e[11];
    out->default_palette   = e[12];
    out->compression       = e[13];
    out->flags             = rd_u16_le(e + 14);
    out->frame_table_off   = rd_u32_le(e + 16);
    out->unpacked_frame_sz = rd_u32_le(e + 20);
    return true;
}

/* ---------- O(log N) Binary Search by semantic_id ---------- */
static bool find_entry_exact(const AssetManager *mgr, uint16_t id, RpakDirEntry *out) {
    int32_t lo = 0;
    int32_t hi = (int32_t)mgr->asset_count - 1;
    while (lo <= hi) {
        int32_t mid = lo + ((hi - lo) >> 1);
        RpakDirEntry tmp;
        if (!read_entry(mgr, (uint16_t)mid, &tmp)) return false;
        if (tmp.semantic_id == id) {
            *out = tmp;
            return true;
        }
        if (tmp.semantic_id < id) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return false;
}

/* Exact lookup with safe fallback resolution (default asset 0 if missing) */
static bool find_entry_with_fallback(const AssetManager *mgr, uint16_t id, RpakDirEntry *out) {
    if (find_entry_exact(mgr, id, out)) {
        return true;
    }
    /* Fallback to asset index 0 (guaranteed valid grass/void fallback) */
    if (mgr->asset_count > 0U && read_entry(mgr, 0U, out)) {
        return true;
    }
    return false;
}

/* ---------- RLE4 Byte-Stream Decoder ---------- */
static bool rle4_decode(
    const uint8_t *in,
    size_t         in_len,
    uint8_t       *out,
    size_t         out_expected
) {
    size_t ip = 0;
    size_t op = 0;
    while (op < out_expected) {
        uint8_t ctrl;
        if (ip >= in_len) return false;
        ctrl = in[ip++];
        if ((ctrl & 0x80U) != 0U) {
            size_t run = (size_t)(ctrl & 0x7FU) + 2U;
            uint8_t val;
            if (ip >= in_len || op + run > out_expected) return false;
            val = in[ip++];
            memset(out + op, (int)val, run);
            op += run;
        } else {
            size_t lit = (size_t)(ctrl & 0x7FU) + 1U;
            if (ip + lit > in_len || op + lit > out_expected) return false;
            memcpy(out + op, in + ip, lit);
            ip += lit;
            op += lit;
        }
    }
    return true;
}

/* ---------- LRU Cache Slot Management ---------- */
static uint8_t *lru_find_cached(AssetManager *mgr, uint16_t sem_id, uint8_t frame_idx) {
    uint16_t i;
    for (i = 0; i < mgr->lru_slot_count; ++i) {
        if (mgr->lru_slots[i].valid != 0U &&
            mgr->lru_slots[i].semantic_id == sem_id &&
            mgr->lru_slots[i].frame_idx == frame_idx) {
            mgr->access_clock++;
            mgr->lru_slots[i].last_used = mgr->access_clock;
            return mgr->lru_mem + (size_t)i * RPAK_LRU_SLOT_SIZE;
        }
    }
    return NULL;
}

static uint16_t lru_select_victim(AssetManager *mgr) {
    uint16_t i;
    uint16_t victim = 0U;
    uint32_t oldest = 0xFFFFFFFFU;
    for (i = 0; i < mgr->lru_slot_count; ++i) {
        if (mgr->lru_slots[i].valid == 0U) {
            return i;
        }
        if (mgr->lru_slots[i].last_used < oldest) {
            oldest = mgr->lru_slots[i].last_used;
            victim = i;
        }
    }
    return victim;
}

/* ---------- Public API ---------- */
bool assets_init_from_memory(
    AssetManager  *mgr,
    const uint8_t *rpak_data,
    size_t         rpak_len,
    uint8_t       *lru_mem,
    size_t         lru_cap
) {
    uint32_t magic;
    uint16_t ver;
    uint32_t hdr_crc;
    uint32_t pay_crc;
    uint32_t dir_end;
    uint32_t pal_end;
    uint16_t slots;
    uint16_t b;
    int c;

    if (!mgr || !rpak_data || !lru_mem) return false;
    if (rpak_len < RPAK_HEADER_BYTES || lru_cap < RPAK_LRU_SLOT_SIZE) return false;

    memset(mgr, 0, sizeof(*mgr));

    magic = rd_u32_le(rpak_data + 0);
    ver   = rd_u16_le(rpak_data + 4);
    if (magic != RPAK_MAGIC || ver != RPAK_FORMAT_VERSION) return false;

    hdr_crc = rd_u32_le(rpak_data + 24);
    if (crc32_calc(rpak_data, 24U) != hdr_crc) return false;

    mgr->quality_tier   = rpak_data[6];
    mgr->base_tile_px   = rpak_data[7];
    mgr->asset_count    = rd_u16_le(rpak_data + 8);
    mgr->palette_count  = rd_u16_le(rpak_data + 10);
    mgr->palette_offset = rd_u32_le(rpak_data + 12);
    mgr->payload_offset = rd_u32_le(rpak_data + 16);
    mgr->payload_size   = rd_u32_le(rpak_data + 20);
    pay_crc             = rd_u32_le(rpak_data + 28);

    if (mgr->palette_count > RPAK_MAX_PALETTES) return false;

    dir_end = RPAK_HEADER_BYTES + (uint32_t)mgr->asset_count * RPAK_ENTRY_BYTES;
    pal_end = mgr->palette_offset + (uint32_t)mgr->palette_count * 32U;
    if (mgr->palette_offset < dir_end ||
        mgr->payload_offset < pal_end ||
        (size_t)mgr->payload_offset + (size_t)mgr->payload_size > rpak_len) {
        return false;
    }

    if (crc32_calc(rpak_data + mgr->payload_offset, mgr->payload_size) != pay_crc) {
        return false;
    }

    slots = (uint16_t)(lru_cap / RPAK_LRU_SLOT_SIZE);
    if (slots > RPAK_LRU_MAX_SLOTS) slots = RPAK_LRU_MAX_SLOTS;
    if (slots == 0U) return false;

    mgr->rpak_data      = rpak_data;
    mgr->rpak_len       = rpak_len;
    mgr->lru_mem        = lru_mem;
    mgr->lru_cap        = lru_cap;
    mgr->lru_slot_count = slots;
    mgr->access_clock   = 1U;

    /* Unpack Little-Endian RGB565 palettes into aligned host-endian table */
    for (b = 0; b < mgr->palette_count; ++b) {
        const uint8_t *bp = rpak_data + mgr->palette_offset + (size_t)b * 32U;
        for (c = 0; c < 16; ++c) {
            mgr->palettes_rgb565[b][c] = rd_u16_le(bp + (size_t)c * 2U);
        }
    }

    return true;
}

static const uint8_t *decode_entry_frame(
    AssetManager       *mgr,
    const RpakDirEntry *entry,
    uint8_t             fidx
) {
    uint8_t *cached;
    uint16_t victim;
    uint8_t *dst;
    uint32_t tbl_off;
    uint32_t frame_off;

    if (!mgr || !entry || entry->frame_count == 0U) return NULL;
    if (entry->unpacked_frame_sz == 0U || entry->unpacked_frame_sz > RPAK_LRU_SLOT_SIZE) return NULL;

    fidx = (uint8_t)(fidx % entry->frame_count);

    cached = lru_find_cached(mgr, entry->semantic_id, fidx);
    if (cached != NULL) {
        return cached;
    }

    tbl_off = entry->frame_table_off + (uint32_t)fidx * 4U;
    if ((size_t)tbl_off + 4U > mgr->rpak_len) return NULL;
    frame_off = rd_u32_le(mgr->rpak_data + tbl_off);
    if ((size_t)frame_off + 2U > mgr->rpak_len) return NULL;

    victim = lru_select_victim(mgr);
    dst = mgr->lru_mem + (size_t)victim * RPAK_LRU_SLOT_SIZE;

    if (entry->compression == 0U) {
        if ((size_t)frame_off + (size_t)entry->unpacked_frame_sz > mgr->rpak_len) return NULL;
        memcpy(dst, mgr->rpak_data + frame_off, entry->unpacked_frame_sz);
    } else if (entry->compression == 1U) {
        uint16_t comp_len = rd_u16_le(mgr->rpak_data + frame_off);
        if ((size_t)frame_off + 2U + (size_t)comp_len > mgr->rpak_len) return NULL;
        if (!rle4_decode(mgr->rpak_data + frame_off + 2U, comp_len, dst, entry->unpacked_frame_sz)) {
            return NULL;
        }
    } else {
        return NULL;
    }

    mgr->access_clock++;
    mgr->lru_slots[victim].semantic_id = entry->semantic_id;
    mgr->lru_slots[victim].frame_idx   = fidx;
    mgr->lru_slots[victim].valid       = 1U;
    mgr->lru_slots[victim].last_used   = mgr->access_clock;
    return dst;
}

const uint8_t *assets_get_frame_by_index_4bpp(
    AssetManager *mgr,
    uint16_t      semantic_id,
    uint8_t       frame_idx,
    uint16_t     *out_w,
    uint16_t     *out_h,
    uint8_t      *out_ax,
    uint8_t      *out_ay,
    uint8_t      *out_pal,
    uint16_t     *out_flags
) {
    RpakDirEntry entry;
    const uint8_t *px;
    if (!mgr || mgr->rpak_data == NULL) return NULL;
    if (!find_entry_with_fallback(mgr, semantic_id, &entry)) return NULL;
    px = decode_entry_frame(mgr, &entry, frame_idx);
    if (!px) return NULL;
    if (out_w)     *out_w     = entry.width_px;
    if (out_h)     *out_h     = entry.height_px;
    if (out_ax)    *out_ax    = entry.anchor_x;
    if (out_ay)    *out_ay    = entry.anchor_y;
    if (out_pal)   *out_pal   = entry.default_palette;
    if (out_flags) *out_flags = entry.flags;
    return px;
}

const uint8_t *assets_get_frame_4bpp(
    AssetManager *mgr,
    uint16_t      semantic_id,
    uint8_t       anim_phase,
    uint16_t     *out_w,
    uint16_t     *out_h,
    uint8_t      *out_ax,
    uint8_t      *out_ay,
    uint8_t      *out_pal,
    uint16_t     *out_flags
) {
    RpakDirEntry entry;
    uint8_t fidx;
    const uint8_t *px;
    if (!mgr || mgr->rpak_data == NULL) return NULL;
    if (!find_entry_with_fallback(mgr, semantic_id, &entry)) return NULL;
    fidx = (uint8_t)(((uint32_t)anim_phase * (uint32_t)entry.frame_count) >> 8);
    px = decode_entry_frame(mgr, &entry, fidx);
    if (!px) return NULL;
    if (out_w)     *out_w     = entry.width_px;
    if (out_h)     *out_h     = entry.height_px;
    if (out_ax)    *out_ax    = entry.anchor_x;
    if (out_ay)    *out_ay    = entry.anchor_y;
    if (out_pal)   *out_pal   = entry.default_palette;
    if (out_flags) *out_flags = entry.flags;
    return px;
}

const uint16_t *assets_get_palette_rgb565(const AssetManager *mgr, uint8_t pal_id) {
    if (!mgr || pal_id >= mgr->palette_count) return NULL;
    return mgr->palettes_rgb565[pal_id];
}

const uint16_t *assets_get_custom_ramp_rgb565(
    const AssetManager *mgr,
    uint8_t             ramp_kind,
    uint8_t             ramp_index,
    uint8_t            *out_len
) {
    uint16_t bank_base;
    uint16_t stride;
    uint16_t count;
    uint16_t flat_idx;
    uint16_t bank;
    uint16_t col;

    if (!mgr) return NULL;

    switch (ramp_kind) {
        case ASSET_RAMP_SKIN:  bank_base = 16U; stride = 3U; count = 6U;  break;
        case ASSET_RAMP_HAIR:  bank_base = 18U; stride = 3U; count = 8U;  break;
        case ASSET_RAMP_TUNIC: bank_base = 20U; stride = 4U; count = 16U; break;
        case ASSET_RAMP_BOOTS: bank_base = 24U; stride = 3U; count = 8U;  break;
        default: return NULL;
    }

    if (ramp_index >= count) ramp_index = 0U;
    flat_idx = (uint16_t)((uint16_t)ramp_index * stride);
    bank = (uint16_t)(bank_base + (flat_idx >> 4));
    col  = (uint16_t)(flat_idx & 0x0FU);
    if (bank >= mgr->palette_count) return NULL;

    /* Note: SKIN ramp 5 starts at col 15 of bank 16; caller receives contiguous
     * pointer only within flat palettes_rgb565[128][16] array, which IS contiguous! */
    if (out_len) *out_len = (uint8_t)stride;
    return &mgr->palettes_rgb565[bank][col];
}
