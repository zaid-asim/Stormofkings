#ifndef RELIC_MOD_ASSETS_H
#define RELIC_MOD_ASSETS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RPAK_MAGIC            0x4B415052U /* "RPAK" LE */
#define RPAK_FORMAT_VERSION   1U
#define RPAK_HEADER_BYTES     32U
#define RPAK_ENTRY_BYTES      24U
#define RPAK_LRU_SLOT_SIZE    512U
#define RPAK_LRU_MAX_SLOTS    128U        /* 128 * 512 = 64 KB cap */
#define RPAK_MAX_PALETTES     128U        /* Host-endian unpacked palette cache (4 KB) */

/* AssetEntry.flags bits */
#define RPAK_FLAG_PAL_CYCLE        (1U << 0)
#define RPAK_FLAG_Y_SORT_TALL      (1U << 1)
#define RPAK_FLAG_FLIP_EAST_WEST   (1U << 2)

/* Customization ramp kinds for assets_get_custom_ramp_rgb565() */
enum {
    ASSET_RAMP_SKIN  = 0, /* 6 ramps x 3 RGB565 (indices 2..4) */
    ASSET_RAMP_HAIR  = 1, /* 8 ramps x 3 RGB565 (indices 5..7) */
    ASSET_RAMP_TUNIC = 2, /* 16 ramps x 4 RGB565 (indices 5..8) */
    ASSET_RAMP_BOOTS = 3  /* 8 ramps x 3 RGB565 (indices 9..11) */
};

/* Fixed-size metadata per LRU slot (8 bytes) */
typedef struct {
    uint16_t semantic_id;
    uint8_t  frame_idx;
    uint8_t  valid;
    uint32_t last_used;
} AssetLruSlot;

/* Pure C99 AssetManager — zero dynamic heap allocation, zero mutable globals */
typedef struct AssetManager {
    const uint8_t *rpak_data;
    size_t         rpak_len;
    uint8_t       *lru_mem;
    size_t         lru_cap;
    uint16_t       lru_slot_count;
    uint16_t       asset_count;
    uint16_t       palette_count;
    uint8_t        quality_tier;
    uint8_t        base_tile_px;
    uint32_t       palette_offset;
    uint32_t       payload_offset;
    uint32_t       payload_size;
    uint32_t       access_clock;
    AssetLruSlot   lru_slots[RPAK_LRU_MAX_SLOTS];
    uint16_t       palettes_rgb565[RPAK_MAX_PALETTES][16];
} AssetManager;

/* Initialize from read-only .rpak memory buffer + caller-owned LRU buffer (<= 64 KB).
 * Verifies magic, version, bounds, header CRC32, payload CRC32, and unpacks palettes. */
bool assets_init_from_memory(
    AssetManager  *mgr,
    const uint8_t *rpak_data,
    size_t         rpak_len,
    uint8_t       *lru_mem,
    size_t         lru_cap
);

/* Look up frame mapped from normalized anim_phase (0..255) -> (phase * frame_count) >> 8.
 * Returns pointer to 4bpp unpacked bytes (low nibble = even X, high nibble = odd X)
 * residing inside caller-owned LRU cache, or NULL on failure. */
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
);

/* Exact frame index lookup (clamped modulo frame_count). */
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
);

/* Returns host-endian 16-color RGB565 palette bank (or NULL if invalid). */
const uint16_t *assets_get_palette_rgb565(const AssetManager *mgr, uint8_t pal_id);

/* Returns pointer to RGB565 customization ramp (length 3 or 4 via out_len). */
const uint16_t *assets_get_custom_ramp_rgb565(
    const AssetManager *mgr,
    uint8_t             ramp_kind,
    uint8_t             ramp_index,
    uint8_t            *out_len
);

#endif /* RELIC_MOD_ASSETS_H */
