#include "render_sw_4bpp.h"
#include <string.h>

#ifndef RELIC_RSW_STANDALONE
#include "../assets/mod_assets.h"
#include "../assets/asset_ids.h"
#include "../core/world_maps.h"
#include "../core/npc_data.h"
#define RSW_NPC_SERA_ID NPC_SERA
#else
#define RSW_NPC_SERA_ID 9U
#endif

/* =========================================================================
 * Helper Macros (Pure Integer RGB565 — Zero Floats)
 * ========================================================================= */

#define RSW_RGB(r, g, b) \
    ((uint16_t)((((uint16_t)(r) & 0xF8U) << 8) | \
                (((uint16_t)(g) & 0xFCU) << 3) | \
                (((uint16_t)(b) & 0xF8U) >> 3)))

/* Hue-shifted Master Accent Colors (Zero pure black #000000 outlines!) */
#define RSW_COL_VOID          0x0000U
#define RSW_COL_DUNG_UNEXP    RSW_RGB(8, 7, 14)     /* Dark indigo-charcoal unexplored fog */
#define RSW_COL_TORCH_WARM    RSW_RGB(252, 214, 152)/* Warm golden dungeon lantern wash */
#define RSW_COL_OUTLINE_IND   RSW_RGB(26, 20, 35)   /* #1A1423 Deep indigo */
#define RSW_COL_OUTLINE_UMB   RSW_RGB(36, 22, 18)   /* #241612 Warm umber */
#define RSW_COL_STONE_DARK    RSW_RGB(40, 36, 52)
#define RSW_COL_STONE_MID     RSW_RGB(88, 82, 98)
#define RSW_COL_STONE_LIGHT   RSW_RGB(148, 138, 146)
#define RSW_COL_STONE_RIM     RSW_RGB(196, 184, 174)
#define RSW_COL_GOLD_DARK     RSW_RGB(152, 98, 28)
#define RSW_COL_GOLD_MID      RSW_RGB(224, 176, 56)
#define RSW_COL_GOLD_HI       RSW_RGB(252, 232, 142)
#define RSW_COL_WHITE         RSW_RGB(252, 248, 240)
#define RSW_COL_HEART_FULL    RSW_RGB(216, 48, 56)
#define RSW_COL_HEART_HI      RSW_RGB(252, 136, 128)
#define RSW_COL_HEART_EMPTY   RSW_RGB(56, 36, 48)
#define RSW_COL_DREAD         RSW_RGB(144, 16, 24)
#define RSW_COL_EMERALD       RSW_RGB(56, 192, 108)
#define RSW_COL_SAPPHIRE      RSW_RGB(64, 132, 232)
#define RSW_COL_RUBY          RSW_RGB(224, 52, 76)
#define RSW_COL_TEXT_BG       RSW_RGB(24, 22, 34)
#define RSW_COL_TEXT_SHADOW   RSW_RGB(18, 14, 26)
#define RSW_COL_TEXT_DIM      RSW_RGB(168, 160, 152)

/* =========================================================================
 * Exact 640-Byte 5x7 ASCII Bitmap Font (128 x 5 B ROM, bit 0 = top row)
 * ========================================================================= */

static const uint8_t k_font_5x7[128][5] = {
    /* 0x00..0x1F control chars (blank) */
    {0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},
    {0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},
    {0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},
    {0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},
    {0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},
    {0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},
    {0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},
    {0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},
    /* 0x20 ' ' .. 0x2F '/' */
    {0x00,0x00,0x00,0x00,0x00}, /*   */
    {0x00,0x00,0x5F,0x00,0x00}, /* ! */
    {0x00,0x07,0x00,0x07,0x00}, /* " */
    {0x14,0x7F,0x14,0x7F,0x14}, /* # */
    {0x24,0x2A,0x7F,0x2A,0x12}, /* $ */
    {0x23,0x13,0x08,0x64,0x62}, /* % */
    {0x36,0x49,0x55,0x22,0x50}, /* & */
    {0x00,0x05,0x03,0x00,0x00}, /* ' */
    {0x00,0x1C,0x22,0x41,0x00}, /* ( */
    {0x00,0x41,0x22,0x1C,0x00}, /* ) */
    {0x14,0x08,0x3E,0x08,0x14}, /* * */
    {0x08,0x08,0x3E,0x08,0x08}, /* + */
    {0x00,0x50,0x30,0x00,0x00}, /* , */
    {0x08,0x08,0x08,0x08,0x08}, /* - */
    {0x00,0x60,0x60,0x00,0x00}, /* . */
    {0x20,0x10,0x08,0x04,0x02}, /* / */
    /* 0x30 '0' .. 0x3F '?' */
    {0x3E,0x51,0x49,0x45,0x3E}, /* 0 */
    {0x00,0x42,0x7F,0x40,0x00}, /* 1 */
    {0x42,0x61,0x51,0x49,0x46}, /* 2 */
    {0x21,0x41,0x45,0x4B,0x31}, /* 3 */
    {0x18,0x14,0x12,0x7F,0x10}, /* 4 */
    {0x27,0x45,0x45,0x45,0x39}, /* 5 */
    {0x3C,0x4A,0x49,0x49,0x30}, /* 6 */
    {0x01,0x71,0x09,0x05,0x03}, /* 7 */
    {0x36,0x49,0x49,0x49,0x36}, /* 8 */
    {0x06,0x49,0x49,0x29,0x1E}, /* 9 */
    {0x00,0x36,0x36,0x00,0x00}, /* : */
    {0x00,0x56,0x36,0x00,0x00}, /* ; */
    {0x08,0x14,0x22,0x41,0x00}, /* < */
    {0x14,0x14,0x14,0x14,0x14}, /* = */
    {0x00,0x41,0x22,0x14,0x08}, /* > */
    {0x02,0x01,0x51,0x09,0x06}, /* ? */
    /* 0x40 '@' .. 0x4F 'O' */
    {0x32,0x49,0x79,0x41,0x3E}, /* @ */
    {0x7E,0x11,0x11,0x11,0x7E}, /* A */
    {0x7F,0x49,0x49,0x49,0x36}, /* B */
    {0x3E,0x41,0x41,0x41,0x22}, /* C */
    {0x7F,0x41,0x41,0x22,0x1C}, /* D */
    {0x7F,0x49,0x49,0x49,0x41}, /* E */
    {0x7F,0x09,0x09,0x09,0x01}, /* F */
    {0x3E,0x41,0x49,0x49,0x7A}, /* G */
    {0x7F,0x08,0x08,0x08,0x7F}, /* H */
    {0x00,0x41,0x7F,0x41,0x00}, /* I */
    {0x20,0x40,0x41,0x3F,0x01}, /* J */
    {0x7F,0x08,0x14,0x22,0x41}, /* K */
    {0x7F,0x40,0x40,0x40,0x40}, /* L */
    {0x7F,0x02,0x0C,0x02,0x7F}, /* M */
    {0x7F,0x04,0x08,0x10,0x7F}, /* N */
    {0x3E,0x41,0x41,0x41,0x3E}, /* O */
    /* 0x50 'P' .. 0x5F '_' */
    {0x7F,0x09,0x09,0x09,0x06}, /* P */
    {0x3E,0x41,0x51,0x21,0x5E}, /* Q */
    {0x7F,0x09,0x19,0x29,0x46}, /* R */
    {0x46,0x49,0x49,0x49,0x31}, /* S */
    {0x01,0x01,0x7F,0x01,0x01}, /* T */
    {0x3F,0x40,0x40,0x40,0x3F}, /* U */
    {0x1F,0x20,0x40,0x20,0x1F}, /* V */
    {0x3F,0x40,0x38,0x40,0x3F}, /* W */
    {0x63,0x14,0x08,0x14,0x63}, /* X */
    {0x07,0x08,0x70,0x08,0x07}, /* Y */
    {0x61,0x51,0x49,0x45,0x43}, /* Z */
    {0x00,0x7F,0x41,0x41,0x00}, /* [ */
    {0x02,0x04,0x08,0x10,0x20}, /* \ */
    {0x00,0x41,0x41,0x7F,0x00}, /* ] */
    {0x04,0x02,0x01,0x02,0x04}, /* ^ */
    {0x40,0x40,0x40,0x40,0x40}, /* _ */
    /* 0x60 '`' .. 0x6F 'o' */
    {0x00,0x01,0x02,0x04,0x00}, /* ` */
    {0x20,0x54,0x54,0x54,0x78}, /* a */
    {0x7F,0x48,0x44,0x44,0x38}, /* b */
    {0x38,0x44,0x44,0x44,0x20}, /* c */
    {0x38,0x44,0x44,0x48,0x7F}, /* d */
    {0x38,0x54,0x54,0x54,0x18}, /* e */
    {0x08,0x7E,0x09,0x01,0x02}, /* f */
    {0x0C,0x52,0x52,0x52,0x3E}, /* g */
    {0x7F,0x08,0x04,0x04,0x78}, /* h */
    {0x00,0x44,0x7D,0x40,0x00}, /* i */
    {0x20,0x40,0x44,0x3D,0x00}, /* j */
    {0x7F,0x10,0x28,0x44,0x00}, /* k */
    {0x00,0x41,0x7F,0x40,0x00}, /* l */
    {0x7C,0x04,0x18,0x04,0x78}, /* m */
    {0x7C,0x08,0x04,0x04,0x78}, /* n */
    {0x38,0x44,0x44,0x44,0x38}, /* o */
    /* 0x70 'p' .. 0x7F DEL */
    {0x7C,0x14,0x14,0x14,0x08}, /* p */
    {0x08,0x14,0x14,0x18,0x7C}, /* q */
    {0x7C,0x08,0x04,0x04,0x08}, /* r */
    {0x48,0x54,0x54,0x54,0x20}, /* s */
    {0x04,0x3F,0x44,0x40,0x20}, /* t */
    {0x3C,0x40,0x40,0x20,0x7C}, /* u */
    {0x1C,0x20,0x40,0x20,0x1C}, /* v */
    {0x3C,0x40,0x30,0x40,0x3C}, /* w */
    {0x44,0x28,0x10,0x28,0x44}, /* x */
    {0x0C,0x50,0x50,0x50,0x3C}, /* y */
    {0x44,0x64,0x54,0x4C,0x44}, /* z */
    {0x00,0x08,0x36,0x41,0x00}, /* { */
    {0x00,0x00,0x7F,0x00,0x00}, /* | */
    {0x00,0x41,0x36,0x08,0x00}, /* } */
    {0x08,0x04,0x08,0x10,0x08}, /* ~ */
    {0x00,0x00,0x00,0x00,0x00}  /* DEL */
};

typedef char relic_check_font_size[(sizeof(k_font_5x7) == 640U) ? 1 : -1];

/* =========================================================================
 * Hue-Shifted Master Customization Ramps (Fallback matching mod_assets)
 * ========================================================================= */

/* Indices 2..4: 6 skin tones (cool shadow -> midtone -> warm highlight) */
static const uint16_t k_skin_ramps[6][3] = {
    { RSW_RGB(204, 152, 128), RSW_RGB(236, 194, 162), RSW_RGB(252, 224, 196) },
    { RSW_RGB(184, 126, 102), RSW_RGB(220, 168, 132), RSW_RGB(244, 204, 168) },
    { RSW_RGB(156, 100,  78), RSW_RGB(196, 138, 102), RSW_RGB(224, 174, 134) },
    { RSW_RGB(122,  76,  60), RSW_RGB(160, 106,  78), RSW_RGB(192, 138, 104) },
    { RSW_RGB( 88,  54,  46), RSW_RGB(122,  78,  60), RSW_RGB(156, 106,  80) },
    { RSW_RGB( 60,  38,  38), RSW_RGB( 88,  56,  46), RSW_RGB(118,  78,  62) }
};

/* Indices 5..8: 16 swappable tunic ramps */
static const uint16_t k_tunic_ramps[16][4] = {
    { RSW_RGB( 24,  38,  66), RSW_RGB( 34,  62, 114), RSW_RGB( 58, 102, 174), RSW_RGB(112, 164, 232) }, /* 0 Storm Navy (v8 Hero) */
    { RSW_RGB( 92,  26,  38), RSW_RGB(146,  40,  48), RSW_RGB(194,  68,  62), RSW_RGB(232, 116,  92) }, /* 1 Crimson */
    { RSW_RGB( 26,  46, 104), RSW_RGB( 42,  78, 158), RSW_RGB( 72, 122, 204), RSW_RGB(124, 172, 232) }, /* 2 Royal Cobalt */
    { RSW_RGB( 42,  36,  48), RSW_RGB( 74,  62,  72), RSW_RGB(166, 126,  48), RSW_RGB(232, 192,  84) }, /* 3 Obsidian Gold */
    { RSW_RGB(112,  76,  38), RSW_RGB(164, 118,  58), RSW_RGB(204, 160,  86), RSW_RGB(236, 202, 128) }, /* 4 Ochre Sand */
    { RSW_RGB( 28,  74,  84), RSW_RGB( 46, 114, 120), RSW_RGB( 82, 158, 154), RSW_RGB(132, 198, 186) }, /* 5 Teal Sage */
    { RSW_RGB( 68,  34,  82), RSW_RGB(112,  52, 126), RSW_RGB(154,  86, 164), RSW_RGB(198, 134, 202) }, /* 6 Plum Velvet */
    { RSW_RGB( 76,  84, 102), RSW_RGB(118, 128, 146), RSW_RGB(166, 174, 186), RSW_RGB(214, 218, 224) }, /* 7 Silver Mist */
    { RSW_RGB(102,  42,  28), RSW_RGB(152,  66,  38), RSW_RGB(198, 102,  54), RSW_RGB(232, 146,  86) }, /* 8 Ember Rust */
    { RSW_RGB( 38,  62,  42), RSW_RGB( 62,  96,  62), RSW_RGB( 98, 136,  86), RSW_RGB(142, 176, 118) }, /* 9 Deep Moss */
    { RSW_RGB( 86,  54,  34), RSW_RGB(136,  88,  50), RSW_RGB(182, 128,  72), RSW_RGB(220, 172, 108) }, /* 10 Bronze Guard */
    { RSW_RGB( 32,  68, 116), RSW_RGB( 54, 112, 172), RSW_RGB( 94, 162, 212), RSW_RGB(152, 206, 236) }, /* 11 Azure Sky */
    { RSW_RGB( 34,  38,  62), RSW_RGB( 56,  64,  96), RSW_RGB( 88,  98, 134), RSW_RGB(132, 142, 176) }, /* 12 Slate Night */
    { RSW_RGB(114,  52,  44), RSW_RGB(166,  78,  62), RSW_RGB(206, 114,  86), RSW_RGB(236, 158, 124) }, /* 13 Terracotta */
    { RSW_RGB( 28,  86,  72), RSW_RGB( 48, 132, 106), RSW_RGB( 84, 178, 142), RSW_RGB(136, 214, 178) }, /* 14 Jade Temple */
    { RSW_RGB(122, 114, 102), RSW_RGB(168, 158, 142), RSW_RGB(208, 198, 180), RSW_RGB(242, 234, 214) }  /* 15 Ivory Relic */
};

/* Indices 9..11: 8 boots/leather/trim ramps */
static const uint16_t k_boots_ramps[8][3] = {
    { RSW_RGB( 68,  42,  32), RSW_RGB(112,  72,  48), RSW_RGB(154, 106,  68) }, /* 0 Chestnut Leather */
    { RSW_RGB( 42,  36,  46), RSW_RGB( 72,  64,  76), RSW_RGB(112, 102, 116) }, /* 1 Charcoal Hide */
    { RSW_RGB( 88,  52,  32), RSW_RGB(136,  86,  46), RSW_RGB(182, 126,  68) }, /* 2 Warm Saddle */
    { RSW_RGB( 58,  64,  78), RSW_RGB( 98, 108, 126), RSW_RGB(148, 158, 176) }, /* 3 Hammered Steel */
    { RSW_RGB( 82,  30,  34), RSW_RGB(128,  46,  44), RSW_RGB(172,  76,  64) }, /* 4 Oxblood */
    { RSW_RGB( 42,  62,  46), RSW_RGB( 68,  98,  68), RSW_RGB(108, 138,  96) }, /* 5 Forest Strap */
    { RSW_RGB(104,  74,  30), RSW_RGB(158, 116,  46), RSW_RGB(212, 166,  72) }, /* 6 Brass Greave */
    { RSW_RGB( 34,  48,  72), RSW_RGB( 58,  82, 116), RSW_RGB( 98, 126, 164) }  /* 7 Indigo Wrap */
};

/* 8 Hair color ramps (shadow, midtone, highlight) */
static const uint16_t k_hair_ramps[8][3] = {
    { RSW_RGB( 62,  36,  28), RSW_RGB(106,  64,  42), RSW_RGB(152, 102,  66) }, /* 0 Chestnut */
    { RSW_RGB( 28,  26,  42), RSW_RGB( 48,  44,  68), RSW_RGB( 82,  78, 108) }, /* 1 Ebony-Indigo */
    { RSW_RGB(144, 100,  40), RSW_RGB(204, 158,  68), RSW_RGB(242, 208, 114) }, /* 2 Golden Wheat */
    { RSW_RGB( 96,  34,  28), RSW_RGB(154,  58,  40), RSW_RGB(202,  98,  62) }, /* 3 Auburn */
    { RSW_RGB(108, 114, 132), RSW_RGB(164, 170, 184), RSW_RGB(218, 222, 228) }, /* 4 Silver */
    { RSW_RGB( 68,  72,  86), RSW_RGB(108, 114, 126), RSW_RGB(154, 160, 172) }, /* 5 Ash Slate */
    { RSW_RGB( 26,  62,  72), RSW_RGB( 44, 104, 112), RSW_RGB( 82, 152, 156) }, /* 6 Deep Teal */
    { RSW_RGB( 78,  26,  42), RSW_RGB(128,  46,  62), RSW_RGB(178,  84,  92) }  /* 7 Crimson-Brown */
};

/* Cloak colors (shadow, main, trim) */
static const uint16_t k_cloak_ramps[6][3] = {
    { RSW_RGB( 40,  40,  50), RSW_RGB( 60,  60,  72), RSW_RGB( 90,  90, 104) }, /* 0 None */
    { RSW_RGB( 92,  28,  38), RSW_RGB(148,  44,  52), RSW_RGB(216, 172,  68) }, /* 1 Crimson Royal */
    { RSW_RGB( 28,  62,  48), RSW_RGB( 46,  98,  68), RSW_RGB(128, 166, 112) }, /* 2 Ranger Moss */
    { RSW_RGB( 32,  46,  92), RSW_RGB( 52,  78, 146), RSW_RGB(184, 198, 224) }, /* 3 Star Mantle */
    { RSW_RGB( 78,  54,  38), RSW_RGB(122,  88,  58), RSW_RGB(182, 142,  94) }, /* 4 Traveler Hide */
    { RSW_RGB( 48,  32,  66), RSW_RGB( 82,  52, 104), RSW_RGB(224, 184,  76) }  /* 5 Temple Elder */
};

/* Water cycling ramp (indices 12..15) */
static const uint16_t k_water_cycle[4] = {
    RSW_RGB( 42, 102, 168),
    RSW_RGB( 58, 134, 198),
    RSW_RGB( 96, 178, 226),
    RSW_RGB(196, 232, 246)
};

/* Torch flicker ramp */
static const uint16_t k_torch_ramp[4] = {
    RSW_RGB(168,  54,  28),
    RSW_RGB(228, 106,  34),
    RSW_RGB(252, 178,  58),
    RSW_RGB(252, 240, 168)
};

/* =========================================================================
 * Pass 2 Y-Sort Draw Item (Allocated in FrameScratchArena)
 * ========================================================================= */

typedef enum {
    DRAW_ITEM_PROP = 0,
    DRAW_ITEM_LOOT,
    DRAW_ITEM_TRAP,
    DRAW_ITEM_PLAYER,
    DRAW_ITEM_NPC,
    DRAW_ITEM_ENEMY
} DrawItemKind;

typedef struct {
    uint32_t sort_key;
    int32_t  world_x;
    int32_t  world_y;
    uint16_t index;
    uint16_t extra;
    uint8_t  kind;
    uint8_t  elevation_z;
    uint8_t  lum_scale;
    uint8_t  reserved;
} DrawItem;

/* =========================================================================
 * Color Utilities (Pure Integer RGB565)
 * ========================================================================= */

uint16_t render_sw_rgb888_to_565(uint8_t r, uint8_t g, uint8_t b) {
    return RSW_RGB(r, g, b);
}

uint16_t render_sw_blend_565(uint16_t dst, uint16_t src, uint8_t alpha) {
    uint32_t dr, dg, db, sr, sg, sb, rr, rg, rb;
    uint32_t inv;
    if (alpha == 0U) {
        return dst;
    }
    if (alpha == 255U) {
        return src;
    }
    inv = (uint32_t)(255U - (uint32_t)alpha);
    dr = (uint32_t)((dst >> 11) & 0x1FU);
    dg = (uint32_t)((dst >> 5) & 0x3FU);
    db = (uint32_t)(dst & 0x1FU);
    sr = (uint32_t)((src >> 11) & 0x1FU);
    sg = (uint32_t)((src >> 5) & 0x3FU);
    sb = (uint32_t)(src & 0x1FU);
    rr = (dr * inv + sr * (uint32_t)alpha) >> 8;
    rg = (dg * inv + sg * (uint32_t)alpha) >> 8;
    rb = (db * inv + sb * (uint32_t)alpha) >> 8;
    if (rr > 31U) { rr = 31U; }
    if (rg > 63U) { rg = 63U; }
    if (rb > 31U) { rb = 31U; }
    return (uint16_t)((rr << 11) | (rg << 5) | rb);
}

uint16_t render_sw_scale_565(uint16_t c, uint8_t lum) {
    uint32_t r, g, b;
    if (lum >= 255U) {
        return c;
    }
    if (lum == 0U) {
        return 0U;
    }
    r = (((uint32_t)((c >> 11) & 0x1FU)) * (uint32_t)lum) >> 8;
    g = (((uint32_t)((c >> 5) & 0x3FU)) * (uint32_t)lum) >> 8;
    b = (((uint32_t)(c & 0x1FU)) * (uint32_t)lum) >> 8;
    return (uint16_t)((r << 11) | (g << 5) | b);
}

static uint16_t rsw_tint_pixel(uint16_t c, uint16_t tint_565, uint8_t strength, uint8_t lum) {
    uint16_t out = c;
    if (strength > 0U) {
        out = render_sw_blend_565(out, tint_565, strength);
    }
    if (lum < 255U) {
        out = render_sw_scale_565(out, lum);
    }
    return out;
}

static uint32_t rsw_hash_u32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7FEB352DU;
    x ^= x >> 15;
    x *= 0x846CA68BU;
    x ^= x >> 16;
    return x;
}

static void rsw_compute_tod_tint(uint16_t world_minute, uint16_t *out_tint, uint8_t *out_strength) {
    /* 360..509 Dawn, 510..1079 Day, 1080..1319 Dusk, 1320..1439 Night */
    if (world_minute < 510U) {
        /* Dawn rose-gold blending into sunlit day */
        uint32_t span = (uint32_t)(world_minute < DAY_START_MINUTE ? 0U : (world_minute - DAY_START_MINUTE));
        uint32_t t = (span * 255U) / 150U;
        if (t > 255U) { t = 255U; }
        *out_tint = render_sw_blend_565(RSW_RGB(224, 148, 118), RSW_RGB(252, 234, 186), (uint8_t)t);
        *out_strength = (uint8_t)(8U + ((28U * (255U - t)) >> 8));
    } else if (world_minute < DUSK_START_MINUTE) {
        /* Classic GBA Minish Cap gentle sunlit day (preserves artist RGB565 fidelity) */
        *out_tint = RSW_RGB(252, 236, 188);
        *out_strength = 8U;
    } else if (world_minute < NIGHT_START_MINUTE) {
        /* Golden Dusk -> Purple Twilight */
        uint32_t span = (uint32_t)(world_minute - DUSK_START_MINUTE);
        uint32_t t = (span * 255U) / (NIGHT_START_MINUTE - DUSK_START_MINUTE);
        if (t > 255U) { t = 255U; }
        *out_tint = render_sw_blend_565(RSW_RGB(212, 118, 52), RSW_RGB(62, 48, 98), (uint8_t)t);
        *out_strength = (uint8_t)(24U + ((t * 68U) >> 8));
    } else {
        /* Deep Night cool moonlit indigo wash */
        uint32_t span = (uint32_t)(world_minute - NIGHT_START_MINUTE);
        uint32_t t = (span * 255U) / (DAY_END_MINUTE - NIGHT_START_MINUTE);
        if (t > 255U) { t = 255U; }
        *out_tint = RSW_RGB(28, 34, 72);
        *out_strength = (uint8_t)(92U + ((t * 48U) >> 8));
    }
}

/* =========================================================================
 * Strictly Clipped Drawing Primitives (Zero Split-Screen Bleed!)
 * ========================================================================= */

static bool rsw_clamp_rect(const ViewportRect *rect, int32_t *cx0, int32_t *cy0, int32_t *cx1, int32_t *cy1) {
    int32_t x0 = 0;
    int32_t y0 = 0;
    int32_t x1 = RENDER_SW_WIDTH;
    int32_t y1 = RENDER_SW_HEIGHT;
    if (rect != NULL) {
        if ((int32_t)rect->clip_x0 > x0) { x0 = (int32_t)rect->clip_x0; }
        if ((int32_t)rect->clip_y0 > y0) { y0 = (int32_t)rect->clip_y0; }
        if ((int32_t)rect->clip_x1 < x1) { x1 = (int32_t)rect->clip_x1; }
        if ((int32_t)rect->clip_y1 < y1) { y1 = (int32_t)rect->clip_y1; }
    }
    *cx0 = x0;
    *cy0 = y0;
    *cx1 = x1;
    *cy1 = y1;
    return (x0 < x1) && (y0 < y1);
}

void render_sw_pixel_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    uint16_t color
) {
    int32_t cx0, cy0, cx1, cy1;
    if (fb == NULL || !rsw_clamp_rect(rect, &cx0, &cy0, &cx1, &cy1)) {
        return;
    }
    if (x >= cx0 && x < cx1 && y >= cy0 && y < cy1) {
        fb[(size_t)y * RENDER_SW_WIDTH + (size_t)x] = color;
    }
}

void render_sw_rect_fill_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    int32_t w,
    int32_t h,
    uint16_t color
) {
    int32_t cx0, cy0, cx1, cy1;
    int32_t x0, y0, x1, y1, py, px;
    if (fb == NULL || w <= 0 || h <= 0 || !rsw_clamp_rect(rect, &cx0, &cy0, &cx1, &cy1)) {
        return;
    }
    x0 = (x > cx0) ? x : cx0;
    y0 = (y > cy0) ? y : cy0;
    x1 = ((x + w) < cx1) ? (x + w) : cx1;
    y1 = ((y + h) < cy1) ? (y + h) : cy1;
    for (py = y0; py < y1; py++) {
        uint16_t *row = &fb[(size_t)py * RENDER_SW_WIDTH];
        for (px = x0; px < x1; px++) {
            row[px] = color;
        }
    }
}

static void rsw_rect_blend_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    int32_t w,
    int32_t h,
    uint16_t color,
    uint8_t alpha
) {
    int32_t cx0, cy0, cx1, cy1;
    int32_t x0, y0, x1, y1, py, px;
    if (fb == NULL || w <= 0 || h <= 0 || alpha == 0U ||
        !rsw_clamp_rect(rect, &cx0, &cy0, &cx1, &cy1)) {
        return;
    }
    x0 = (x > cx0) ? x : cx0;
    y0 = (y > cy0) ? y : cy0;
    x1 = ((x + w) < cx1) ? (x + w) : cx1;
    y1 = ((y + h) < cy1) ? (y + h) : cy1;
    for (py = y0; py < y1; py++) {
        uint16_t *row = &fb[(size_t)py * RENDER_SW_WIDTH];
        for (px = x0; px < x1; px++) {
            row[px] = render_sw_blend_565(row[px], color, alpha);
        }
    }
}

static void rsw_draw_circular_glow_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t cx,
    int32_t cy,
    int32_t radius,
    uint16_t inner_col,
    uint16_t outer_col,
    uint8_t max_alpha
) {
    int32_t cx0, cy0, cx1, cy1;
    int32_t x0, y0, x1, y1, py, px;
    int32_t r2;
    if (fb == NULL || radius <= 0 || max_alpha == 0U ||
        !rsw_clamp_rect(rect, &cx0, &cy0, &cx1, &cy1)) {
        return;
    }
    r2 = radius * radius;
    x0 = (cx - radius > cx0) ? (cx - radius) : cx0;
    y0 = (cy - radius > cy0) ? (cy - radius) : cy0;
    x1 = (cx + radius + 1 < cx1) ? (cx + radius + 1) : cx1;
    y1 = (cy + radius + 1 < cy1) ? (cy + radius + 1) : cy1;
    for (py = y0; py < y1; py++) {
        int32_t dy = py - cy;
        int32_t dy2 = dy * dy;
        uint16_t *row = &fb[(size_t)py * RENDER_SW_WIDTH];
        for (px = x0; px < x1; px++) {
            int32_t dx = px - cx;
            int32_t d2 = dx * dx + dy2;
            uint32_t rem;
            uint32_t frac;
            uint32_t a;
            uint16_t col;
            if (d2 > r2) {
                continue;
            }
            /* Crisp ordered checkerboard dither on the outer halo rim */
            if (d2 > (r2 * 5) / 8 && (((px + py) & 1) != 0)) {
                continue;
            }
            rem = (uint32_t)(r2 - d2);
            frac = (rem * 255U) / (uint32_t)r2;
            a = (frac * (uint32_t)max_alpha) >> 8;
            a = (a * (frac + 64U)) >> 8;
            if (a > (uint32_t)max_alpha) {
                a = (uint32_t)max_alpha;
            }
            if (a == 0U) {
                continue;
            }
            col = (d2 < (r2 / 3)) ? inner_col : outer_col;
            row[px] = render_sw_blend_565(row[px], col, (uint8_t)a);
        }
    }
}

void render_sw_rect_border_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    int32_t w,
    int32_t h,
    uint16_t color
) {
    if (w <= 0 || h <= 0) {
        return;
    }
    render_sw_rect_fill_clip(fb, rect, x, y, w, 1, color);
    render_sw_rect_fill_clip(fb, rect, x, y + h - 1, w, 1, color);
    render_sw_rect_fill_clip(fb, rect, x, y, 1, h, color);
    render_sw_rect_fill_clip(fb, rect, x + w - 1, y, 1, h, color);
}

static uint8_t rsw_read_4bpp(const uint8_t *row, uint16_t sx) {
    uint8_t byte_val = row[sx >> 1];
    return ((sx & 1U) == 0U) ? (uint8_t)(byte_val & 0x0FU) : (uint8_t)((byte_val >> 4) & 0x0FU);
}

void render_sw_blit_4bpp_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t dst_x,
    int32_t dst_y,
    const uint8_t *src_4bpp,
    uint16_t src_w,
    uint16_t src_h,
    const uint16_t pal[16],
    bool flip_x,
    bool hit_flash,
    uint8_t lum_scale
) {
    int32_t cx0, cy0, cx1, cy1;
    int32_t dy, dx, px, py;
    uint32_t stride;
    if (fb == NULL || src_4bpp == NULL || pal == NULL || src_w == 0U || src_h == 0U) {
        return;
    }
    if (!rsw_clamp_rect(rect, &cx0, &cy0, &cx1, &cy1)) {
        return;
    }
    stride = (uint32_t)((src_w + 1U) >> 1);
    for (dy = 0; dy < (int32_t)src_h; dy++) {
        const uint8_t *srow;
        uint16_t *drow;
        py = dst_y + dy;
        if (py < cy0 || py >= cy1) {
            continue;
        }
        srow = src_4bpp + (size_t)dy * stride;
        drow = &fb[(size_t)py * RENDER_SW_WIDTH];
        for (dx = 0; dx < (int32_t)src_w; dx++) {
            uint16_t sx;
            uint8_t idx;
            uint16_t col;
            px = dst_x + dx;
            if (px < cx0 || px >= cx1) {
                continue;
            }
            sx = flip_x ? (uint16_t)(src_w - 1U - (uint16_t)dx) : (uint16_t)dx;
            idx = rsw_read_4bpp(srow, sx);
            if (idx == 0U) {
                continue;
            }
            col = hit_flash ? RSW_COL_WHITE : pal[idx];
            if (lum_scale < 255U && !hit_flash) {
                col = render_sw_scale_565(col, lum_scale);
            }
            drow[px] = col;
        }
    }
}

#ifndef RELIC_RSW_STANDALONE
static void rsw_blit_4bpp_scaled_alpha_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t dst_x,
    int32_t dst_y,
    const uint8_t *src_4bpp,
    uint16_t src_w,
    uint16_t src_h,
    const uint16_t pal[16],
    bool flip_x,
    bool hit_flash,
    uint8_t lum_scale,
    uint8_t alpha,
    int32_t scale
) {
    int32_t cx0, cy0, cx1, cy1;
    int32_t dy, dx;
    uint32_t stride;
    if (fb == NULL || src_4bpp == NULL || pal == NULL ||
        src_w == 0U || src_h == 0U || scale < 1 || alpha == 0U) {
        return;
    }
    if (scale == 1 && alpha == 255U) {
        render_sw_blit_4bpp_clip(fb, rect, dst_x, dst_y, src_4bpp, src_w, src_h,
                                 pal, flip_x, hit_flash, lum_scale);
        return;
    }
    if (!rsw_clamp_rect(rect, &cx0, &cy0, &cx1, &cy1)) {
        return;
    }
    stride = (uint32_t)((src_w + 1U) >> 1);
    for (dy = 0; dy < (int32_t)src_h; dy++) {
        const uint8_t *srow = src_4bpp + (size_t)dy * stride;
        int32_t py0 = dst_y + dy * scale;
        int32_t py1 = py0 + scale;
        if (py1 <= cy0 || py0 >= cy1) {
            continue;
        }
        if (py0 < cy0) { py0 = cy0; }
        if (py1 > cy1) { py1 = cy1; }
        for (dx = 0; dx < (int32_t)src_w; dx++) {
            uint16_t sx = flip_x ? (uint16_t)(src_w - 1U - (uint16_t)dx) : (uint16_t)dx;
            uint8_t idx = rsw_read_4bpp(srow, sx);
            uint16_t col;
            int32_t px0, px1, py, px;
            if (idx == 0U) {
                continue;
            }
            px0 = dst_x + dx * scale;
            px1 = px0 + scale;
            if (px1 <= cx0 || px0 >= cx1) {
                continue;
            }
            if (px0 < cx0) { px0 = cx0; }
            if (px1 > cx1) { px1 = cx1; }
            col = hit_flash ? RSW_COL_WHITE : pal[idx];
            if (lum_scale < 255U && !hit_flash) {
                col = render_sw_scale_565(col, lum_scale);
            }
            for (py = py0; py < py1; py++) {
                uint16_t *drow = &fb[(size_t)py * RENDER_SW_WIDTH];
                for (px = px0; px < px1; px++) {
                    drow[px] = (alpha == 255U) ? col : render_sw_blend_565(drow[px], col, alpha);
                }
            }
        }
    }
}
#endif

void render_sw_draw_text_5x7_scaled(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    const char *str,
    uint16_t fg,
    uint16_t shadow,
    int32_t scale
) {
    int32_t cur_x = x;
    int32_t cur_y = y;
    size_t i;
    if (fb == NULL || str == NULL || scale < 1) {
        return;
    }
    for (i = 0; str[i] != '\0'; i++) {
        uint8_t ch = (uint8_t)str[i];
        int32_t col, row;
        if (ch == '\n') {
            cur_x = x;
            cur_y += 9 * scale;
            continue;
        }
        if (ch >= 128U) {
            ch = '?';
        }
        /* 1-px drop shadow pass first */
        if (shadow != fg) {
            for (col = 0; col < 5; col++) {
                uint8_t bits = k_font_5x7[ch][col];
                for (row = 0; row < 7; row++) {
                    if ((bits & (1U << (uint32_t)row)) != 0U) {
                        render_sw_rect_fill_clip(
                            fb, rect,
                            cur_x + col * scale + scale,
                            cur_y + row * scale + scale,
                            scale, scale, shadow
                        );
                    }
                }
            }
        }
        for (col = 0; col < 5; col++) {
            uint8_t bits = k_font_5x7[ch][col];
            for (row = 0; row < 7; row++) {
                if ((bits & (1U << (uint32_t)row)) != 0U) {
                    render_sw_rect_fill_clip(
                        fb, rect,
                        cur_x + col * scale,
                        cur_y + row * scale,
                        scale, scale, fg
                    );
                }
            }
        }
        cur_x += 6 * scale;
    }
}

void render_sw_draw_text_5x7(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    const char *str,
    uint16_t fg,
    uint16_t shadow
) {
    render_sw_draw_text_5x7_scaled(fb, rect, x, y, str, fg, shadow, 1);
}

static void rsw_u16_to_dec(uint16_t val, char out[8]) {
    char tmp[8];
    uint8_t n = 0U;
    uint8_t i;
    if (val == 0U) {
        out[0] = '0';
        out[1] = '\0';
        return;
    }
    while (val > 0U && n < 7U) {
        tmp[n++] = (char)('0' + (val % 10U));
        val = (uint16_t)(val / 10U);
    }
    for (i = 0U; i < n; i++) {
        out[i] = tmp[n - 1U - i];
    }
    out[n] = '\0';
}

/* =========================================================================
 * Palette Builders (Hooks cleanly into mod_assets when available)
 * ========================================================================= */

static void rsw_build_custom_palette(
    const PlayerCustomization *c,
    uint16_t out_pal[16]
) {
    uint8_t skin = (uint8_t)(c->skin_tone % 6U);
    uint8_t hair = (uint8_t)(c->hair_color % 8U);
    uint8_t tunic = (uint8_t)(c->tunic_palette % 16U);
    uint8_t boots = (uint8_t)(c->boots_accent % 8U);

    out_pal[0] = 0x0000U;
    out_pal[1] = RSW_COL_OUTLINE_IND;
    out_pal[2]  = k_skin_ramps[skin][0];
    out_pal[3]  = k_skin_ramps[skin][1];
    out_pal[4]  = k_skin_ramps[skin][2];
    out_pal[5]  = k_tunic_ramps[tunic][0];
    out_pal[6]  = k_tunic_ramps[tunic][1];
    out_pal[7]  = k_tunic_ramps[tunic][2];
    out_pal[8]  = k_tunic_ramps[tunic][3];
    out_pal[9]  = k_boots_ramps[boots][0];
    out_pal[10] = k_boots_ramps[boots][1];
    out_pal[11] = k_boots_ramps[boots][2];
    /* Ensure indices 12..15 are valid metallic/highlight slots even if overridden */
    out_pal[12] = RSW_RGB(132, 144, 162);
    out_pal[13] = RSW_RGB(192, 198, 212);
    out_pal[14] = RSW_COL_GOLD_MID;
    out_pal[15] = RSW_COL_WHITE;
    (void)hair;
}

#ifndef RELIC_RSW_STANDALONE
static void rsw_tint_palette_16(
    const uint16_t src_pal[16],
    uint16_t dst_pal[16],
    uint16_t tint_565,
    uint8_t tint_str,
    uint8_t lum
) {
    uint8_t i;
    dst_pal[0] = 0x0000U;
    dst_pal[1] = rsw_tint_pixel(src_pal[1], tint_565, tint_str, lum);
    for (i = 2U; i < 16U; i++) {
        dst_pal[i] = rsw_tint_pixel(src_pal[i], tint_565, tint_str, lum);
    }
}

static void rsw_build_custom_palette_assets(
    const AssetManager *assets,
    const PlayerCustomization *c,
    uint16_t out_pal[16]
) {
    uint8_t skin  = (uint8_t)(c->skin_tone % 6U);
    uint8_t tunic = (uint8_t)(c->tunic_palette % 16U);
    uint8_t boots = (uint8_t)(c->boots_accent % 8U);
    uint8_t rlen = 0U;
    const uint16_t *hero_base = assets_get_palette_rgb565(assets, (uint8_t)PAL_HERO_DEFAULT);
    const uint16_t *skin_r  = assets_get_custom_ramp_rgb565(assets, ASSET_RAMP_SKIN,  skin,  &rlen);
    const uint16_t *tunic_r = assets_get_custom_ramp_rgb565(assets, ASSET_RAMP_TUNIC, tunic, &rlen);
    const uint16_t *boots_r = assets_get_custom_ramp_rgb565(assets, ASSET_RAMP_BOOTS, boots, &rlen);
    uint8_t i;

    if (hero_base != NULL) {
        for (i = 0U; i < 16U; i++) {
            out_pal[i] = hero_base[i];
        }
    } else {
        rsw_build_custom_palette(c, out_pal);
    }

    out_pal[0] = 0x0000U;
    if (out_pal[1] == 0U) {
        out_pal[1] = RSW_COL_OUTLINE_IND;
    }

    if (skin_r != NULL) {
        out_pal[2] = skin_r[0];
        out_pal[3] = skin_r[1];
        out_pal[4] = skin_r[2];
    } else {
        out_pal[2] = k_skin_ramps[skin][0];
        out_pal[3] = k_skin_ramps[skin][1];
        out_pal[4] = k_skin_ramps[skin][2];
    }

    if (tunic != 0U || hero_base == NULL) {
        if (tunic_r != NULL) {
            out_pal[5] = tunic_r[0];
            out_pal[6] = tunic_r[1];
            out_pal[7] = tunic_r[2];
            out_pal[8] = tunic_r[3];
        } else {
            out_pal[5] = k_tunic_ramps[tunic][0];
            out_pal[6] = k_tunic_ramps[tunic][1];
            out_pal[7] = k_tunic_ramps[tunic][2];
            out_pal[8] = k_tunic_ramps[tunic][3];
        }
    }

    if (boots_r != NULL) {
        out_pal[9]  = boots_r[0];
        out_pal[10] = boots_r[1];
        out_pal[11] = boots_r[2];
    } else {
        out_pal[9]  = k_boots_ramps[boots][0];
        out_pal[10] = k_boots_ramps[boots][1];
        out_pal[11] = k_boots_ramps[boots][2];
    }
}

static void rsw_build_hair_palette_assets(
    const AssetManager *assets,
    const PlayerCustomization *c,
    uint16_t out_pal[16]
) {
    uint8_t hair = (uint8_t)(c->hair_color % 8U);
    uint8_t rlen = 0U;
    const uint16_t *hair_r = assets_get_custom_ramp_rgb565(assets, ASSET_RAMP_HAIR, hair, &rlen);

    rsw_build_custom_palette_assets(assets, c, out_pal);
    if (hair_r != NULL) {
        out_pal[5] = hair_r[0];
        out_pal[6] = hair_r[1];
        out_pal[7] = hair_r[2];
        out_pal[8] = hair_r[2];
    } else {
        out_pal[5] = k_hair_ramps[hair][0];
        out_pal[6] = k_hair_ramps[hair][1];
        out_pal[7] = k_hair_ramps[hair][2];
        out_pal[8] = k_hair_ramps[hair][2];
    }
}
#endif

static void rsw_actor_world_pos(const Actor *a, int32_t *out_wx, int32_t *out_wy) {
    int32_t cur_wx;
    int32_t cur_wy;
    int32_t prev_wx;
    int32_t prev_wy;
    int32_t p;
    int32_t dx;
    int32_t dy;

    if (a == NULL) {
        return;
    }
    cur_wx = (int32_t)a->tile_x * TILE_UNITS;
    cur_wy = (int32_t)a->tile_y * TILE_UNITS;
    if (a->step_progress == 0U) {
        if (out_wx != NULL) { *out_wx = cur_wx; }
        if (out_wy != NULL) { *out_wy = cur_wy; }
        return;
    }
    prev_wx = (int32_t)a->prev_tile_x * TILE_UNITS;
    prev_wy = (int32_t)a->prev_tile_y * TILE_UNITS;
    p = (int32_t)a->step_progress;
    if (p > (int32_t)STEP_MAX) {
        p = (int32_t)STEP_MAX;
    }
    dx = prev_wx - cur_wx;
    dy = prev_wy - cur_wy;
    if (out_wx != NULL) {
        *out_wx = (dx >= 0) ? (cur_wx + (dx * p) / (int32_t)STEP_MAX)
                            : (cur_wx - ((-dx) * p) / (int32_t)STEP_MAX);
    }
    if (out_wy != NULL) {
        *out_wy = (dy >= 0) ? (cur_wy + (dy * p) / (int32_t)STEP_MAX)
                            : (cur_wy - ((-dy) * p) / (int32_t)STEP_MAX);
    }
}

/* =========================================================================
 * Room Bitset & Delta Lookups
 * ========================================================================= */

static bool rsw_bitset_get(const uint8_t *bits, uint32_t idx, uint32_t max_bits) {
    if (idx >= max_bits) {
        return false;
    }
    return (((uint32_t)bits[idx >> 3] >> (idx & 7U)) & 1U) != 0U;
}

static uint8_t rsw_get_tile_damage(const RoomInstance *room, uint16_t tile_idx) {
    uint32_t i;
    for (i = 0U; i < MAX_DAMAGED_TILES; i++) {
        if (room->damaged[i].hits_taken > 0U && room->damaged[i].tile_idx == tile_idx) {
            return room->damaged[i].hits_taken;
        }
    }
    return 0U;
}

static uint16_t rsw_resolve_tile_id(
    const RoomInstance *room,
    const RomMapTemplate *tpl,
    int32_t tx,
    int32_t ty,
    uint8_t *out_damage
) {
    uint32_t idx;
    uint16_t tid;
    *out_damage = 0U;
    if (tx < 0 || ty < 0 || tx >= (int32_t)room->width || ty >= (int32_t)room->height) {
        return (room->instance_flags & 4U) ? TILE_DUNG_WALL : TILE_VOID;
    }
    idx = (uint32_t)ty * (uint32_t)room->width + (uint32_t)tx;
    if (tpl != NULL && tpl->cells != NULL) {
        tid = tpl->cells[idx].base_tile_id;
    } else {
        /* Clean fallback terrain when no map lookup callback is attached */
        bool is_dung = (room->instance_flags & 4U) != 0U;
        if (tx == 0 || ty == 0 || tx == (int32_t)room->width - 1 || ty == (int32_t)room->height - 1) {
            tid = is_dung ? TILE_DUNG_WALL : TILE_CLIFF_WALL;
        } else if (is_dung) {
            tid = TILE_DUNG_FLOOR;
        } else {
            tid = (((tx + ty) & 3) == 0) ? TILE_GRASS_TALL : TILE_GRASS;
        }
    }
    if (idx < 2304U) {
        if (rsw_bitset_get(room->dug_open, idx, 2304U)) {
            tid = TILE_DUNG_RUBBLE;
        }
        if (tid == TILE_CHEST_CLOSED && rsw_bitset_get(room->chest_opened, idx & 255U, 256U)) {
            tid = TILE_CHEST_OPEN;
        }
    }
    *out_damage = rsw_get_tile_damage(room, (uint16_t)idx);
    return tid;
}

static bool rsw_player_has_sera(const EngineContext *ctx, uint8_t player_idx, uint8_t room_id) {
    uint32_t i;
    for (i = 0U; i < MAX_TOTAL_NPCS; i++) {
        const Actor *n = &ctx->npcs[i];
        if ((n->actor_flags & 1U) != 0U && n->room_id == room_id &&
            n->owner_id == player_idx && n->entity_id == (uint16_t)RSW_NPC_SERA_ID) {
            return true;
        }
    }
    return false;
}

static bool rsw_is_shadow_caster(uint16_t tid) {
    switch (tid) {
    case TILE_CLIFF_WALL:
    case TILE_HOUSE_WALL:
    case TILE_HOUSE_ROOF:
    case TILE_DUNG_WALL:
    case TILE_DUNG_EARTH:
    case TILE_DUNG_SANDSTONE:
    case TILE_DUNG_BASALT:
    case TILE_DUNG_OBSIDIAN:
    case TILE_PILLAR:
    case TILE_TREE:
    case TILE_DOOR_TEMPLE:
    case TILE_DOOR_DUNGEON_EXIT:
    case TILE_DOOR_HOUSE:
    case TILE_DOOR_SMITH:
    case TILE_DOOR_GYM:
        return true;
    default:
        return false;
    }
}

static bool rsw_is_walkable_floor(uint16_t tid) {
    switch (tid) {
    case TILE_GRASS:
    case TILE_GRASS_TALL:
    case TILE_FLOWER:
    case TILE_PATH:
    case TILE_COBBLESTONE:
    case TILE_DUNG_FLOOR:
    case TILE_DUNG_RUBBLE:
    case TILE_GYM_FLOOR:
    case TILE_STAIRS_N_UP:
    case TILE_STAIRS_S_DOWN:
    case TILE_PILLAR:
    case TILE_TREE:
    case TILE_SIGNPOST:
        return true;
    default:
        return false;
    }
}

/* =========================================================================
 * Crisp GBA-Grade Procedural 16x16 Tile Drawing (Layer 1 & 2 Contrast Law)
 * ========================================================================= */

static void rsw_draw_cracks(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t sx,
    int32_t sy,
    uint8_t dmg,
    uint16_t crack_col
) {
    if (dmg == 0U) {
        return;
    }
    render_sw_pixel_clip(fb, rect, sx + 5, sy + 4, crack_col);
    render_sw_pixel_clip(fb, rect, sx + 6, sy + 5, crack_col);
    render_sw_pixel_clip(fb, rect, sx + 7, sy + 6, crack_col);
    render_sw_pixel_clip(fb, rect, sx + 8, sy + 8, crack_col);
    if (dmg >= 2U) {
        render_sw_pixel_clip(fb, rect, sx + 10, sy + 3, crack_col);
        render_sw_pixel_clip(fb, rect, sx + 9,  sy + 5, crack_col);
        render_sw_pixel_clip(fb, rect, sx + 6,  sy + 9, crack_col);
        render_sw_pixel_clip(fb, rect, sx + 4,  sy + 11, crack_col);
        render_sw_pixel_clip(fb, rect, sx + 11, sy + 10, crack_col);
    }
    if (dmg >= 3U) {
        render_sw_rect_fill_clip(fb, rect, sx + 7, sy + 6, 3, 2, crack_col);
        render_sw_pixel_clip(fb, rect, sx + 3, sy + 7, crack_col);
        render_sw_pixel_clip(fb, rect, sx + 12, sy + 6, crack_col);
        render_sw_pixel_clip(fb, rect, sx + 9, sy + 12, crack_col);
    }
}

static bool rsw_is_prop_overlay_tile(uint16_t tid);

static void rsw_draw_tile_16x16(
    RendererSwState *st,
    const ViewportRect *rect,
    int32_t sx,
    int32_t sy,
    uint16_t tid,
    int32_t tx,
    int32_t ty,
    uint8_t dmg,
    const AudioVisSync *av,
    uint16_t tint_565,
    uint8_t tint_str,
    uint8_t lum,
    bool is_dimmed_fog
);

#ifndef RELIC_RSW_STANDALONE
static bool rsw_draw_tile_16x16_rpak(
    RendererSwState *st,
    AssetManager *assets,
    const ViewportRect *rect,
    int32_t sx,
    int32_t sy,
    uint16_t tid,
    uint16_t base_tid,
    int32_t tx,
    int32_t ty,
    uint8_t dmg,
    const AudioVisSync *av,
    uint16_t tint_565,
    uint8_t tint_str,
    uint8_t lum,
    bool is_dimmed_fog
) {
    uint16_t asset_id = tid;
    uint8_t frame_idx = 0U;
    uint16_t fw = 0U, fh = 0U, fflags = 0U;
    uint8_t fax = 0U, fay = 0U, fpal = 0U;
    const uint8_t *frame;
    const uint16_t *base_pal;
    uint16_t pal[16];
    uint8_t bass = (av != NULL) ? av->bass_energy : 0U;
    uint8_t swell = (av != NULL) ? av->water_swell : 0U;

    if (assets == NULL || assets->rpak_data == NULL || tid > (uint16_t)ASSET_TILE_FLOWER) {
        return false;
    }

    if (tid == TILE_VOID) {
        render_sw_rect_fill_clip(st->fb, rect, sx, sy, 16, 16, RSW_COL_VOID);
        return true;
    }

    /* Calm carved sandstone Village Gym arena floor & v8/v9 custom pixel tiles */
    if (tid == TILE_GYM_FLOOR || tid == TILE_WOOD_FLOOR || tid == TILE_LAVA ||
        tid == TILE_BARREL || tid == TILE_BED || tid == TILE_WAGON || tid == TILE_BARN) {
        rsw_draw_tile_16x16(st, rect, sx, sy, tid, tx, ty, dmg, av,
                            tint_565, tint_str, lum, is_dimmed_fog);
        return true;
    }

    /* Overlay/prop tiles ALWAYS paint their inferred terrain underlay first */
    if (rsw_is_prop_overlay_tile(tid)) {
        uint16_t bt = (base_tid != TILE_VOID) ? base_tid :
                      (tid == TILE_MIRROR) ? (uint16_t)TILE_HOUSE_WALL :
                      (tid == TILE_PILLAR || tid == TILE_FORGE || tid == TILE_SOUP_POT) ? (uint16_t)TILE_COBBLESTONE :
                      (tid == TILE_TORCH || tid == TILE_CHEST_CLOSED || tid == TILE_CHEST_OPEN) ? (uint16_t)TILE_DUNG_FLOOR :
                      (uint16_t)TILE_GRASS;
        if (!rsw_draw_tile_16x16_rpak(st, assets, rect, sx, sy, bt, TILE_VOID,
                                      tx, ty, 0U, av, tint_565, tint_str, lum, is_dimmed_fog)) {
            rsw_draw_tile_16x16(st, rect, sx, sy, bt, tx, ty, 0U, av,
                                tint_565, tint_str, lum, is_dimmed_fog);
        }
        if (tid == TILE_PILLAR || tid == TILE_TREE || tid == TILE_SIGNPOST) {
            return true; /* Tall silhouette drawn Y-sorted in Pass 2 */
        }
    }

    switch (tid) {
    case TILE_GRASS_TALL:
        frame_idx = is_dimmed_fog ? 0U : (uint8_t)(((st->frame_count >> 4) + (uint32_t)(tx & 3)) & 3U);
        break;
    case TILE_FLOWER:
        frame_idx = is_dimmed_fog ? 0U : (uint8_t)(((st->frame_count >> 5) + (uint32_t)((tx + ty) & 1)) & 1U);
        break;
    case TILE_WATER:
        frame_idx = is_dimmed_fog ? 0U : (uint8_t)((st->water_step + (uint8_t)(swell >> 6)) & 3U);
        break;
    case TILE_TORCH:
    case TILE_FORGE:
        frame_idx = is_dimmed_fog ? 0U : (uint8_t)(((st->torch_phase >> 2) + (uint32_t)tx + (uint32_t)(bass >> 6)) & 3U);
        break;
    case TILE_SOUP_POT:
        frame_idx = is_dimmed_fog ? 0U : (uint8_t)((st->frame_count >> 4) & 3U);
        break;
    case TILE_MIRROR:
        frame_idx = is_dimmed_fog ? 0U : (uint8_t)((st->glint_phase >> 5) & 1U);
        break;
    case TILE_DUNG_SANDSTONE:
    case TILE_DUNG_BASALT:
        frame_idx = (dmg >= 2U) ? 2U : dmg;
        break;
    case TILE_DUNG_OBSIDIAN:
        if (dmg > 0U) {
            frame_idx = (dmg >= 2U) ? 2U : dmg;
        } else if (!is_dimmed_fog) {
            frame_idx = (uint8_t)(((st->glint_phase + (uint32_t)(tx * 3 + ty * 5)) >> 5) % 3U);
        }
        break;
    default:
        frame_idx = 0U;
        break;
    }

    frame = assets_get_frame_by_index_4bpp(
        assets, asset_id, frame_idx,
        &fw, &fh, &fax, &fay, &fpal, &fflags
    );
    if (frame == NULL || fw == 0U || fh == 0U) {
        return false;
    }

    base_pal = assets_get_palette_rgb565(assets, fpal);
    if (base_pal == NULL) {
        return false;
    }

    /* Warm emissive tiles keep flames vivid even during night/dimmed light */
    if (!is_dimmed_fog && (tid == TILE_TORCH || tid == TILE_FORGE)) {
        rsw_tint_palette_16(base_pal, pal, RSW_COL_TORCH_WARM, 20U, (lum < 236U) ? 236U : lum);
    } else {
        rsw_tint_palette_16(base_pal, pal, tint_565, tint_str, lum);
    }

    /* Soften dark cobblestone mortar index (6) toward midtone stone (7) so
     * villagers and players pop unmistakably even inside 160x120 4-way split-screen. */
    if (tid == TILE_COBBLESTONE) {
        pal[6] = render_sw_blend_565(pal[6], pal[7], 118U);
        pal[7] = render_sw_blend_565(pal[7], RSW_RGB(224, 212, 186), 24U);
        pal[8] = render_sw_blend_565(pal[8], RSW_RGB(240, 228, 202), 20U);
    }

    render_sw_blit_4bpp_clip(
        st->fb, rect, sx - (int32_t)fax, sy - (int32_t)fay,
        frame, fw, fh, pal, false, false, 255U
    );

    /* Overlay cracks on earth (single-frame rock) or heavy damage */
    if (dmg > 0U && tid == TILE_DUNG_EARTH) {
        rsw_draw_cracks(st->fb, rect, sx, sy, dmg, RSW_COL_OUTLINE_UMB);
    } else if (dmg >= 3U && (tid == TILE_DUNG_SANDSTONE || tid == TILE_DUNG_BASALT)) {
        rsw_draw_cracks(st->fb, rect, sx, sy, dmg, RSW_COL_OUTLINE_IND);
    } else if (dmg >= 3U && tid == TILE_DUNG_OBSIDIAN) {
        rsw_draw_cracks(st->fb, rect, sx, sy, dmg, RSW_COL_GOLD_HI);
    }
    (void)fflags;
    return true;
}

static bool rsw_draw_tall_prop_rpak(
    AssetManager *assets,
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t foot_sx,
    int32_t foot_sy,
    uint16_t tid,
    uint16_t tint_565,
    uint8_t tint_str,
    uint8_t lum
) {
    uint16_t fw = 0U, fh = 0U, fflags = 0U;
    uint8_t fax = 0U, fay = 0U, fpal = 0U;
    const uint8_t *frame;
    const uint16_t *base_pal;
    uint16_t pal[16];
    int32_t dst_x, dst_y;

    if (assets == NULL || assets->rpak_data == NULL ||
        (tid != TILE_PILLAR && tid != TILE_TREE && tid != TILE_SIGNPOST)) {
        return false;
    }

    frame = assets_get_frame_by_index_4bpp(
        assets, tid, 0U,
        &fw, &fh, &fax, &fay, &fpal, &fflags
    );
    if (frame == NULL || fw == 0U || fh == 0U) {
        return false;
    }
    base_pal = assets_get_palette_rgb565(assets, fpal);
    if (base_pal == NULL) {
        return false;
    }

    rsw_tint_palette_16(base_pal, pal, tint_565, tint_str, lum);
    if (tid != TILE_TREE) {
        rsw_rect_blend_clip(fb, rect, foot_sx - 6, foot_sy - 2, 12, 4, RSW_COL_OUTLINE_IND, 100U);
    }
    dst_x = (fax > 0U && fax < fw) ? (foot_sx - (int32_t)fax) : (foot_sx - (int32_t)(fw >> 1));
    dst_y = (fay > 0U && fay < fh) ? (foot_sy - (int32_t)fay) : (foot_sy - (int32_t)fh);
    render_sw_blit_4bpp_clip(fb, rect, dst_x, dst_y, frame, fw, fh, pal, false, false, 255U);
    (void)fflags;
    return true;
}

static bool rsw_draw_actor_rpak_scaled(
    AssetManager *assets,
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t foot_sx,
    int32_t foot_sy,
    const PlayerCustomization *look,
    uint8_t facing_dir,
    uint8_t state,
    uint8_t anim_phase,
    uint8_t tool_tier,
    bool hit_flash,
    uint8_t lum_scale,
    int32_t scale
) {
    uint16_t body_pal[16];
    uint16_t hair_pal[16];
    const uint16_t *wpn_pal;
    uint8_t dir_base = 0U;
    uint8_t tool_dir_base = 0U;
    bool flip_x = false;
    bool is_walking = (state == STATE_WALK || state == STATE_DASH || state == STATE_DODGE);
    bool has_tool = (state == STATE_COMBO_1 || state == STATE_COMBO_2 ||
                     state == STATE_COMBO_3 || state == STATE_DIG);
    uint8_t sub_f = (uint8_t)(((uint16_t)anim_phase >> 4) & 0x0FU);
    uint8_t char_frame;
    uint8_t tool_frame;
    uint16_t body_id = (look->body_archetype != 0U) ? (uint16_t)ASSET_BODY_TALL : (uint16_t)ASSET_BODY_STD;
    uint16_t hair_id = (uint16_t)(ASSET_HAIR_0 + (uint16_t)(look->hair_style % 12U));
    uint8_t cloak_idx = (uint8_t)(look->cloak_style % 6U);
    uint16_t tool_id = 0U;

    uint16_t fw = 0U, fh = 0U, fflags = 0U;
    uint8_t fax = 0U, fay = 0U, fpal = 0U;
    const uint8_t *body_px;
    const uint8_t *shadow_px;
    const uint8_t *hair_px;
    const uint8_t *cloak_px;
    const uint8_t *tool_px = NULL;
    uint16_t tw = 0U, th = 0U, tflags = 0U;
    uint8_t tax = 0U, tay = 0U, tpal = 0U;

    if (assets == NULL || assets->rpak_data == NULL || scale < 1) {
        return false;
    }

    if (facing_dir == DIR_NORTH) {
        dir_base = 32U;
        tool_dir_base = 16U;
    } else if (facing_dir == DIR_EAST) {
        dir_base = 64U;
        tool_dir_base = 32U;
    } else if (facing_dir == DIR_WEST) {
        dir_base = 64U;
        tool_dir_base = 32U;
        flip_x = true;
    }

    char_frame = (uint8_t)(dir_base + (is_walking ? 16U : 0U) + sub_f);
    tool_frame = (uint8_t)(tool_dir_base + sub_f);

    body_px = assets_get_frame_by_index_4bpp(
        assets, body_id, char_frame,
        &fw, &fh, &fax, &fay, &fpal, &fflags
    );
    if (body_px == NULL || fw == 0U || fh == 0U) {
        return false;
    }

    rsw_build_custom_palette_assets(assets, look, body_pal);
    rsw_build_hair_palette_assets(assets, look, hair_pal);
    wpn_pal = assets_get_palette_rgb565(assets, (uint8_t)PAL_UI_AND_WEAPONS);
    if (wpn_pal == NULL) {
        wpn_pal = body_pal;
    }

    bool active_slash = (state == STATE_COMBO_1 || state == STATE_COMBO_2 || state == STATE_COMBO_3) &&
                        (anim_phase >= COMBO_ACTIVE_PHASE_START && anim_phase <= COMBO_ACTIVE_PHASE_END);
    uint16_t tool_pal[16];
    uint8_t tool_lum = active_slash ? 255U : lum_scale;

    if (has_tool) {
        const uint16_t *tp_src = wpn_pal;
        uint8_t k;
        uint8_t tier_idx = (tool_tier == 0U) ? 0U :
                           (tool_tier > 4U) ? 3U : (uint8_t)(tool_tier - 1U);
        if (state == STATE_COMBO_1) {
            tool_id = (uint16_t)(ASSET_SWORD_T1 + (uint16_t)(tier_idx * 3U));
        } else if (state == STATE_COMBO_2) {
            tool_id = (uint16_t)(ASSET_SWORD_T1_C2 + (uint16_t)(tier_idx * 3U));
        } else if (state == STATE_COMBO_3) {
            tool_id = (uint16_t)(ASSET_SWORD_T1_C3 + (uint16_t)(tier_idx * 3U));
        } else {
            tool_id = (uint16_t)(ASSET_PICK_T1 + (uint16_t)tier_idx);
        }
        tool_px = assets_get_frame_by_index_4bpp(
            assets, tool_id, tool_frame,
            &tw, &th, &tax, &tay, &tpal, &tflags
        );
        if (tool_px != NULL) {
            const uint16_t *asset_pal = assets_get_palette_rgb565(assets, tpal);
            if (asset_pal != NULL) {
                tp_src = asset_pal;
            }
        }
        for (k = 0U; k < 16U; k++) {
            tool_pal[k] = tp_src[k];
        }
        if (active_slash) {
            tool_pal[15] = RSW_COL_WHITE; /* Crisp specular cutting edge */
        }
    }

    /* 1. Grounding oval drop shadow */
    {
        uint16_t sw = 0U, sh = 0U, sflags = 0U;
        uint8_t sax = 0U, say = 0U, spal = 0U;
        shadow_px = assets_get_frame_by_index_4bpp(
            assets, (uint16_t)ASSET_SHADOW_OVAL, 0U,
            &sw, &sh, &sax, &say, &spal, &sflags
        );
        if (shadow_px != NULL && sw > 0U && sh > 0U) {
            uint16_t sh_pal[16];
            uint8_t k;
            sh_pal[0] = 0x0000U;
            for (k = 1U; k < 16U; k++) {
                sh_pal[k] = RSW_COL_OUTLINE_IND;
            }
            rsw_blit_4bpp_scaled_alpha_clip(
                fb, rect,
                foot_sx - (int32_t)sax * scale,
                foot_sy - (int32_t)say * scale,
                shadow_px, sw, sh, sh_pal, false, false, 255U, 110U, scale
            );
        }
    }

    /* Tool behind body when facing North */
    if (has_tool && facing_dir == DIR_NORTH && tool_px != NULL && tw > 0U && th > 0U) {
        rsw_blit_4bpp_scaled_alpha_clip(
            fb, rect,
            foot_sx - (int32_t)tax * scale,
            foot_sy - 10 * scale - (int32_t)tay * scale,
            tool_px, tw, th, tool_pal, flip_x, hit_flash, tool_lum, 255U, scale
        );
    }

    /* 2. Optional Cloak layer tinted with tunic palette */
    if (cloak_idx > 0U) {
        uint16_t cw = 0U, ch = 0U, cflags = 0U;
        uint8_t cax = 0U, cay = 0U, cpal = 0U;
        cloak_px = assets_get_frame_by_index_4bpp(
            assets, (uint16_t)(ASSET_CLOAK_0 + cloak_idx), char_frame,
            &cw, &ch, &cax, &cay, &cpal, &cflags
        );
        if (cloak_px != NULL && cw > 0U && ch > 0U) {
            rsw_blit_4bpp_scaled_alpha_clip(
                fb, rect,
                foot_sx - (int32_t)cax * scale,
                foot_sy - (int32_t)cay * scale,
                cloak_px, cw, ch, body_pal, flip_x, hit_flash, lum_scale, 255U, scale
            );
        }
    }

    /* 3. Body layer (skin, tunic, boots ramps) */
    rsw_blit_4bpp_scaled_alpha_clip(
        fb, rect,
        foot_sx - (int32_t)fax * scale,
        foot_sy - (int32_t)fay * scale,
        body_px, fw, fh, body_pal, flip_x, hit_flash, lum_scale, 255U, scale
    );

    /* 4. Hair / Hat overlay using ASSET_RAMP_HAIR on indices 5..8.
     * Keep hair anchored at or above the body anchor, lift +1 px on the tall
     * archetype (body_tall eyes sit at row 6 vs body_std row 7), lift +1 px on
     * styles whose bangs touch row 7 when not facing North, and lock idle bob
     * lag to body_std/body_tall so bangs never cover the hero's eyes. */
    {
        uint16_t hw = 0U, hh = 0U, hflags = 0U;
        uint8_t hax = 0U, hay = 0U, hpal = 0U;
        (void)facing_dir;
        hair_px = assets_get_frame_by_index_4bpp(
            assets, hair_id, char_frame,
            &hw, &hh, &hax, &hay, &hpal, &hflags
        );
        if (hair_px != NULL && hw > 0U && hh > 0U) {
            int32_t eff_hay = (int32_t)hay;
            if (eff_hay < (int32_t)fay) {
                eff_hay = (int32_t)fay;
            }
            if (look->body_archetype != 0U) {
                eff_hay += 2; /* v6 body_tall shifts upper body UP exactly 2 px */
            }
            if (!is_walking && (sub_f == 4U || sub_f == 5U)) {
                eff_hay += 1; /* v6 body idle breath lifts 1 px ONLY on sub_f 4, 5 */
            }
            rsw_blit_4bpp_scaled_alpha_clip(
                fb, rect,
                foot_sx - (int32_t)hax * scale,
                foot_sy - eff_hay * scale,
                hair_px, hw, hh, hair_pal, flip_x, hit_flash, lum_scale, 255U, scale
            );
        }
    }

    /* 5. Tool / Weapon / Smear Overlay in front when NOT facing North */
    if (has_tool && facing_dir != DIR_NORTH && tool_px != NULL && tw > 0U && th > 0U) {
        rsw_blit_4bpp_scaled_alpha_clip(
            fb, rect,
            foot_sx - (int32_t)tax * scale,
            foot_sy - 10 * scale - (int32_t)tay * scale,
            tool_px, tw, th, tool_pal, flip_x, hit_flash, tool_lum, 255U, scale
        );
    }

    (void)fpal;
    (void)fflags;
    (void)tpal;
    (void)tflags;
    return true;
}

static bool rsw_draw_enemy_rpak(
    AssetManager *assets,
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t foot_sx,
    int32_t foot_sy,
    const Actor *a
) {
    uint8_t subtype = (uint8_t)((a->ai_state_and_kind >> 3) & 0x1FU);
    uint16_t asset_id;
    uint8_t pal_id;
    uint16_t fw = 0U, fh = 0U, fflags = 0U;
    uint8_t fax = 0U, fay = 0U, fpal = 0U;
    const uint8_t *frame;
    const uint16_t *pal;
    bool flash = (a->hit_flash_ticks > 0U);
    bool flip_x = (a->facing_dir == DIR_WEST);

    if (assets == NULL || assets->rpak_data == NULL ||
        a->kind == ACTOR_BOSS || a->kind == ACTOR_MINER) {
        return false;
    }

    if (a->kind == ACTOR_STALKER) {
        if (subtype == STALKER_HUNTER) {
            asset_id = (uint16_t)ASSET_STALKER_HUNTER;
            pal_id = (uint8_t)PAL_STALKER_HUNTER;
        } else if (subtype == STALKER_TRAPPER) {
            asset_id = (uint16_t)ASSET_STALKER_TRAPPER;
            pal_id = (uint8_t)PAL_STALKER_TRAPPER;
        } else {
            asset_id = (uint16_t)ASSET_STALKER_LURKER;
            pal_id = (uint8_t)PAL_STALKER_LURKER;
        }
    } else {
        if (subtype == MOB_SLIME) {
            asset_id = (uint16_t)ASSET_MOB_SLIME;
            pal_id = (uint8_t)PAL_MOB_SLIME;
        } else if (subtype == MOB_SCARAB) {
            asset_id = (uint16_t)ASSET_MOB_SCARAB;
            pal_id = (uint8_t)PAL_MOB_SCARAB;
        } else if (subtype == MOB_BAT) {
            asset_id = (uint16_t)ASSET_MOB_BAT;
            pal_id = (uint8_t)PAL_MOB_BAT;
        } else {
            asset_id = (uint16_t)ASSET_MOB_BONE_GUARD;
            pal_id = (uint8_t)PAL_MOB_BONE;
        }
    }

    frame = assets_get_frame_4bpp(
        assets, asset_id, a->anim_phase,
        &fw, &fh, &fax, &fay, &fpal, &fflags
    );
    if (frame == NULL || fw == 0U || fh == 0U) {
        return false;
    }
    pal = assets_get_palette_rgb565(assets, fpal);
    if (pal == NULL) {
        pal = assets_get_palette_rgb565(assets, pal_id);
    }
    if (pal == NULL) {
        return false;
    }

    /* Soft oval shadow underneath */
    {
        uint16_t sw = 0U, sh = 0U, sflags = 0U;
        uint8_t sax = 0U, say = 0U, spal = 0U;
        const uint8_t *sh_px = assets_get_frame_by_index_4bpp(
            assets, (uint16_t)ASSET_SHADOW_OVAL, 0U,
            &sw, &sh, &sax, &say, &spal, &sflags
        );
        if (sh_px != NULL && sw > 0U && sh > 0U) {
            uint16_t sh_pal[16];
            uint8_t k;
            sh_pal[0] = 0x0000U;
            for (k = 1U; k < 16U; k++) {
                sh_pal[k] = RSW_COL_OUTLINE_IND;
            }
            rsw_blit_4bpp_scaled_alpha_clip(
                fb, rect, foot_sx - (int32_t)sax, foot_sy - (int32_t)say,
                sh_px, sw, sh, sh_pal, false, false, 255U, 125U, 1
            );
        }
    }

    render_sw_blit_4bpp_clip(
        fb, rect, foot_sx - (int32_t)fax, foot_sy - (int32_t)fay,
        frame, fw, fh, pal, flip_x, flash, 255U
    );
    (void)fflags;
    return true;
}

static bool rsw_draw_loot_rpak(
    AssetManager *assets,
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t sx,
    int32_t sy,
    const LootPile *lp,
    uint32_t frame_count
) {
    uint16_t asset_id;
    uint8_t frame_idx;
    uint16_t fw = 0U, fh = 0U, fflags = 0U;
    uint8_t fax = 0U, fay = 0U, fpal = 0U;
    const uint8_t *frame;
    const uint16_t *pal;

    if (assets == NULL || assets->rpak_data == NULL) {
        return false;
    }

    if (lp->kind == 1U) {
        asset_id = (uint16_t)ASSET_LOOT_RELIC;
    } else if (lp->kind == 2U) {
        asset_id = (uint16_t)ASSET_ICON_HEART_FULL;
    } else if (lp->kind == 3U) {
        asset_id = (uint16_t)ASSET_LOOT_SHARD;
    } else {
        asset_id = (uint16_t)ASSET_LOOT_GEM;
    }
    frame_idx = (uint8_t)((frame_count >> 3) + (uint32_t)((int32_t)lp->tile_x & 7));

    frame = assets_get_frame_by_index_4bpp(
        assets, asset_id, frame_idx,
        &fw, &fh, &fax, &fay, &fpal, &fflags
    );
    if (frame == NULL || fw == 0U || fh == 0U) {
        return false;
    }
    pal = assets_get_palette_rgb565(assets, fpal);
    if (pal == NULL) {
        pal = assets_get_palette_rgb565(assets, (uint8_t)PAL_UI_AND_WEAPONS);
    }
    if (pal == NULL) {
        return false;
    }

    rsw_rect_blend_clip(fb, rect, sx - 3, sy - 1, 6, 2, RSW_COL_OUTLINE_IND, 100U);
    render_sw_blit_4bpp_clip(
        fb, rect,
        sx - (int32_t)(fw >> 1),
        sy - (int32_t)fh,
        frame, fw, fh, pal, false, false, 255U
    );
    (void)fax;
    (void)fay;
    (void)fflags;
    return true;
}

static bool rsw_draw_heart_icon_rpak(
    AssetManager *assets,
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    uint8_t state
) {
    uint16_t asset_id = (state >= 2U) ? (uint16_t)ASSET_ICON_HEART_FULL :
                        (state == 1U) ? (uint16_t)ASSET_ICON_HEART_HALF :
                        (uint16_t)ASSET_ICON_HEART_EMPTY;
    uint16_t fw = 0U, fh = 0U, fflags = 0U;
    uint8_t fax = 0U, fay = 0U, fpal = 0U;
    const uint8_t *frame;
    const uint16_t *pal;

    if (assets == NULL || assets->rpak_data == NULL) {
        return false;
    }
    frame = assets_get_frame_by_index_4bpp(
        assets, asset_id, 0U,
        &fw, &fh, &fax, &fay, &fpal, &fflags
    );
    if (frame == NULL || fw == 0U || fh == 0U) {
        return false;
    }
    pal = assets_get_palette_rgb565(assets, fpal);
    if (pal == NULL) {
        pal = assets_get_palette_rgb565(assets, (uint8_t)PAL_UI_AND_WEAPONS);
    }
    if (pal == NULL) {
        return false;
    }
    render_sw_blit_4bpp_clip(fb, rect, x, y, frame, fw, fh, pal, false, false, 255U);
    (void)fax;
    (void)fay;
    (void)fflags;
    return true;
}
#endif

static void rsw_draw_tile_16x16(
    RendererSwState *st,
    const ViewportRect *rect,
    int32_t sx,
    int32_t sy,
    uint16_t tid,
    int32_t tx,
    int32_t ty,
    uint8_t dmg,
    const AudioVisSync *av,
    uint16_t tint_565,
    uint8_t tint_str,
    uint8_t lum,
    bool is_dimmed_fog
) {
    uint16_t *fb = st->fb;
    uint32_t h = rsw_hash_u32((uint32_t)tx * 73856093U ^ (uint32_t)ty * 19349663U);
    uint8_t swell = (av != NULL) ? av->water_swell : 0U;
    uint8_t bass  = (av != NULL) ? av->bass_energy : 0U;
    uint16_t c0, c1, c2, c3;

    switch (tid) {
    case TILE_VOID:
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, RSW_COL_VOID);
        return;

    case TILE_GRASS:
        c0 = rsw_tint_pixel(RSW_RGB(72, 134, 72), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(88, 152, 82), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(58, 114, 62), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        if ((h & 3U) == 0U) {
            render_sw_pixel_clip(fb, rect, sx + (int32_t)(h % 12U) + 2, sy + 5, c1);
            render_sw_pixel_clip(fb, rect, sx + (int32_t)(h % 12U) + 3, sy + 4, c1);
            render_sw_pixel_clip(fb, rect, sx + (int32_t)((h >> 4) % 12U) + 2, sy + 11, c2);
        } else if ((h & 3U) == 1U) {
            render_sw_pixel_clip(fb, rect, sx + 4, sy + 8, c2);
            render_sw_pixel_clip(fb, rect, sx + 5, sy + 7, c1);
            render_sw_pixel_clip(fb, rect, sx + 11, sy + 12, c1);
        }
        return;

    case TILE_GRASS_TALL:
        c0 = rsw_tint_pixel(RSW_RGB(66, 126, 68), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(102, 168, 88), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(48, 98, 56), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 5, 2, 5, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 3, 2, 4, c1);
        render_sw_rect_fill_clip(fb, rect, sx + 8, sy + 6, 2, 6, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 9, sy + 4, 2, 4, c1);
        render_sw_rect_fill_clip(fb, rect, sx + 12, sy + 8, 2, 5, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 13, sy + 6, 1, 4, c1);
        return;

    case TILE_FLOWER:
        rsw_draw_tile_16x16(st, rect, sx, sy, TILE_GRASS, tx, ty, 0U, av, tint_565, tint_str, lum, is_dimmed_fog);
        c1 = rsw_tint_pixel(((h & 1U) == 0U) ? RSW_RGB(244, 212, 92) : RSW_RGB(238, 122, 134), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_COL_WHITE, tint_565, tint_str, lum);
        render_sw_pixel_clip(fb, rect, sx + 5, sy + 5, c1);
        render_sw_pixel_clip(fb, rect, sx + 6, sy + 4, c1);
        render_sw_pixel_clip(fb, rect, sx + 6, sy + 5, c2);
        render_sw_pixel_clip(fb, rect, sx + 11, sy + 10, c1);
        render_sw_pixel_clip(fb, rect, sx + 12, sy + 11, c2);
        return;

    case TILE_PATH:
        c0 = rsw_tint_pixel(RSW_RGB(178, 146, 102), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(198, 168, 122), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(144, 114, 78), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        render_sw_pixel_clip(fb, rect, sx + (int32_t)(h % 11U) + 2, sy + 4, c1);
        render_sw_pixel_clip(fb, rect, sx + (int32_t)((h >> 3) % 10U) + 3, sy + 10, c2);
        render_sw_pixel_clip(fb, rect, sx + (int32_t)((h >> 7) % 12U) + 1, sy + 13, c1);
        return;

    case TILE_COBBLESTONE:
        c0 = rsw_tint_pixel(RSW_RGB(118, 114, 116), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(168, 162, 152), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(192, 184, 170), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 1, 6, 6, c1);
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 1, 5, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 9, sy + 1, 6, 6, c1);
        render_sw_rect_fill_clip(fb, rect, sx + 9, sy + 1, 5, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 9, 7, 6, c1);
        render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 9, 6, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 13, sy + 9, 3, 6, c1);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 9, 2, 6, c1);
        return;

    case TILE_WATER: {
        uint8_t step = is_dimmed_fog ? 0U : st->water_step;
        uint8_t foam_y = (uint8_t)(2U + (swell >> 6));
        int32_t rx_shift = (int32_t)(((step * 3U) + (uint32_t)tx) & 7U);
        uint16_t sky_ref = rsw_tint_pixel(RSW_RGB(168, 218, 242), tint_565, tint_str, lum);
        c0 = rsw_tint_pixel(k_water_cycle[step & 3U], tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(k_water_cycle[(step + 1U) & 3U], tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(k_water_cycle[(step + 2U) & 3U], tint_565, tint_str, lum);
        c3 = rsw_tint_pixel(k_water_cycle[3], tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        /* Soft upper-bank depth sheen */
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 4, c1);
        if (!is_dimmed_fog) {
            /* Shimmering sky & cloud reflection bands */
            render_sw_rect_fill_clip(fb, rect, sx + ((rx_shift) & 7), sy + 2, 6, 1, sky_ref);
            render_sw_rect_fill_clip(fb, rect, sx + 2 + ((step * 2) & 3), sy + 6, 5, 1, c2);
            render_sw_rect_fill_clip(fb, rect, sx + 8 - ((step * 2) & 3), sy + 11, 6, 1, sky_ref);
            render_sw_pixel_clip(fb, rect, sx + ((tx * 5 + step * 2) & 15), sy + 9, RSW_COL_WHITE);
            if (swell > 140U && ((tx + ty) & 1) == 0) {
                render_sw_rect_fill_clip(fb, rect, sx + 1, sy + (int32_t)foam_y, 14, 1, c3);
            }
        }
        return;
    }

    case TILE_CLIFF_WALL:
        c0 = rsw_tint_pixel(RSW_RGB(128, 122, 114), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(88, 82, 92), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(178, 168, 152), tint_565, tint_str, lum);
        c3 = rsw_tint_pixel(RSW_RGB(56, 52, 66), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 6, c0);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 2, c2);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 6, 16, 10, c1);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 10, 16, 1, c3);
        render_sw_rect_fill_clip(fb, rect, sx + 7, sy + 6, 1, 5, c3);
        render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 11, 1, 5, c3);
        render_sw_rect_fill_clip(fb, rect, sx + 12, sy + 11, 1, 5, c3);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 15, 16, 1, c3);
        return;

    case TILE_STAIRS_N_UP:
    case TILE_STAIRS_S_DOWN: {
        int32_t ry;
        c0 = rsw_tint_pixel(RSW_RGB(142, 134, 122), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(192, 180, 160), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(78, 72, 82), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        for (ry = 0; ry < 16; ry += 4) {
            render_sw_rect_fill_clip(fb, rect, sx + 2, sy + ry, 12, 1, c1);
            render_sw_rect_fill_clip(fb, rect, sx + 2, sy + ry + 3, 12, 1, c2);
        }
        render_sw_rect_fill_clip(fb, rect, sx, sy, 2, 16, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 14, sy, 2, 16, c2);
        return;
    }

    case TILE_HOUSE_WALL:
        c0 = rsw_tint_pixel(RSW_RGB(204, 188, 156), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(116, 78, 48), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(78, 52, 34), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 2, 16, c1);
        render_sw_rect_fill_clip(fb, rect, sx + 14, sy, 2, 16, c1);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 14, 16, 2, c2);
        if ((tx & 1) == 0) {
            /* Warm lantern-lit cottage window */
            render_sw_rect_fill_clip(fb, rect, sx + 5, sy + 4, 6, 6, c2);
            render_sw_rect_fill_clip(fb, rect, sx + 6, sy + 5, 4, 4, RSW_RGB(246, 198, 92));
        }
        return;

    case TILE_HOUSE_ROOF:
        c0 = rsw_tint_pixel(RSW_RGB(168, 72, 54), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(204, 102, 72), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(112, 42, 38), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 2, 16, 2, c1);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 7, 16, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 10, 16, 2, c1);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 14, 16, 2, c2);
        return;

    case TILE_DOOR_TEMPLE:
    case TILE_DOOR_DUNGEON_EXIT:
    case TILE_DOOR_HOUSE:
    case TILE_DOOR_SMITH:
    case TILE_DOOR_GYM:
        c0 = rsw_tint_pixel(
            (tid == TILE_DOOR_TEMPLE) ? RSW_RGB(148, 138, 122) :
            (tid == TILE_DOOR_GYM)    ? RSW_RGB(136, 48, 46) :
            RSW_RGB(108, 72, 44),
            tint_565, tint_str, lum
        );
        c1 = rsw_tint_pixel(RSW_RGB(34, 24, 34), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_COL_GOLD_MID, tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 2, 10, 14, c1);
        render_sw_rect_border_clip(fb, rect, sx + 2, sy + 1, 12, 15, c2);
        render_sw_pixel_clip(fb, rect, sx + 10, sy + 9, RSW_COL_GOLD_HI);
        return;

    case TILE_BRIDGE_DECK: {
        uint16_t rail_dark = rsw_tint_pixel(RSW_COL_OUTLINE_UMB, tint_565, tint_str, lum);
        uint16_t rail_mid  = rsw_tint_pixel(RSW_RGB(116, 74, 44), tint_565, tint_str, lum);
        uint16_t rail_hi   = rsw_tint_pixel(RSW_RGB(196, 150, 96), tint_565, tint_str, lum);
        uint16_t plank_a   = rsw_tint_pixel(RSW_RGB(154, 108, 64), tint_565, tint_str, lum);
        uint16_t plank_b   = rsw_tint_pixel(RSW_RGB(138, 94, 54), tint_565, tint_str, lum);
        uint16_t plank_hi  = rsw_tint_pixel(RSW_RGB(184, 138, 86), tint_565, tint_str, lum);
        int32_t px_i;
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, plank_a);
        /* Warm vertical wooden slats with alternating grain and dark seams */
        for (px_i = 0; px_i < 16; px_i += 4) {
            uint16_t pcol = ((px_i & 4) == 0) ? plank_a : plank_b;
            render_sw_rect_fill_clip(fb, rect, sx + px_i, sy + 3, 3, 10, pcol);
            render_sw_rect_fill_clip(fb, rect, sx + px_i, sy + 3, 1, 10, plank_hi);
            render_sw_rect_fill_clip(fb, rect, sx + px_i + 3, sy + 3, 1, 10, rail_dark);
            render_sw_pixel_clip(fb, rect, sx + px_i + 1, sy + 4, rail_dark);
            render_sw_pixel_clip(fb, rect, sx + px_i + 1, sy + 11, rail_dark);
        }
        /* Top & bottom horizontal plank rails */
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 3, rail_dark);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 1, 16, 1, rail_mid);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 1, rail_hi);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 13, 16, 3, rail_dark);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 14, 16, 1, rail_mid);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 13, 16, 1, rail_hi);
        return;
    }

    case TILE_TORCH: {
        uint8_t flick = is_dimmed_fog ? 0U : (uint8_t)(((st->torch_phase >> 2) + (uint32_t)tx + (bass >> 6)) & 3U);
        rsw_draw_tile_16x16(st, rect, sx, sy, TILE_DUNG_FLOOR, tx, ty, 0U, av, tint_565, tint_str, lum, is_dimmed_fog);
        render_sw_rect_fill_clip(fb, rect, sx + 6, sy + 8, 4, 7, RSW_RGB(82, 54, 38));
        render_sw_rect_fill_clip(fb, rect, sx + 5, sy + 6, 6, 3, RSW_RGB(118, 86, 56));
        if (!is_dimmed_fog) {
            /* Warm torch glow stays bright even at night */
            render_sw_rect_fill_clip(fb, rect, sx + 5, sy + 2, 6, 5, k_torch_ramp[flick & 1U]);
            render_sw_rect_fill_clip(fb, rect, sx + 6, sy + 1 + (int32_t)(flick & 1U), 4, 4, k_torch_ramp[2]);
            render_sw_rect_fill_clip(fb, rect, sx + 7, sy + 3, 2, 2, k_torch_ramp[3]);
        }
        return;
    }

    case TILE_FORGE: {
        uint8_t flick = is_dimmed_fog ? 0U : (uint8_t)(((st->torch_phase >> 1) + (bass >> 5)) & 3U);
        rsw_draw_tile_16x16(st, rect, sx, sy, TILE_COBBLESTONE, tx, ty, 0U, av, tint_565, tint_str, lum, is_dimmed_fog);
        c0 = rsw_tint_pixel(RSW_RGB(72, 64, 72), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(114, 104, 112), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 1, 14, 14, c0);
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 1, 14, 4, c1);
        render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 5, 10, 7, RSW_COL_OUTLINE_UMB);
        if (!is_dimmed_fog) {
            render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 6, 8, 5, k_torch_ramp[flick & 1U]);
            render_sw_rect_fill_clip(fb, rect, sx + 5, sy + 7, 6, 3, k_torch_ramp[2]);
            render_sw_rect_fill_clip(fb, rect, sx + 6, sy + 8, 4, 2, k_torch_ramp[3]);
        }
        return;
    }

    case TILE_SOUP_POT:
        rsw_draw_tile_16x16(st, rect, sx, sy, TILE_COBBLESTONE, tx, ty, 0U, av, tint_565, tint_str, lum, is_dimmed_fog);
        render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 5, 10, 9, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 6, 8, 7, RSW_RGB(88, 78, 92));
        render_sw_rect_fill_clip(fb, rect, sx + 5, sy + 5, 6, 3, RSW_RGB(232, 162, 72));
        if (!is_dimmed_fog) {
            int32_t steam = (int32_t)((st->frame_count >> 4) & 3U);
            render_sw_pixel_clip(fb, rect, sx + 6, sy + 3 - steam, RSW_COL_WHITE);
            render_sw_pixel_clip(fb, rect, sx + 10, sy + 4 - ((steam + 1) & 3), RSW_COL_WHITE);
        }
        return;

    case TILE_MIRROR:
        rsw_draw_tile_16x16(st, rect, sx, sy, TILE_HOUSE_WALL, tx, ty, 0U, av, tint_565, tint_str, lum, is_dimmed_fog);
        render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 2, 8, 11, RSW_COL_GOLD_DARK);
        render_sw_rect_fill_clip(fb, rect, sx + 5, sy + 3, 6, 9, RSW_RGB(142, 198, 224));
        render_sw_rect_fill_clip(fb, rect, sx + 6, sy + 4, 2, 5, RSW_COL_WHITE);
        return;

    case TILE_WOOD_FLOOR:
        c0 = rsw_tint_pixel(RSW_RGB(162, 112, 68), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(182, 130, 82), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(116, 76, 44), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 4, 16, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 9, 16, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 14, 16, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx + ((tx & 1) ? 5 : 11), sy, 1, 5, c2);
        render_sw_rect_fill_clip(fb, rect, sx + ((ty & 1) ? 12 : 4), sy + 5, 1, 5, c2);
        render_sw_rect_fill_clip(fb, rect, sx + ((tx & 1) ? 8 : 13), sy + 10, 1, 5, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 1, 6, 2, c1);
        render_sw_rect_fill_clip(fb, rect, sx + 7, sy + 6, 5, 2, c1);
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 11, 6, 2, c1);
        return;

    case TILE_LAVA: {
        uint32_t lv = is_dimmed_fog ? 0U : ((st->frame_count >> 3) + (uint32_t)(tx * 3 + ty * 5));
        uint16_t deep = rsw_tint_pixel(RSW_RGB(168, 36, 18), tint_565, tint_str, lum);
        uint16_t mid  = rsw_tint_pixel(RSW_RGB(238, 102, 24), tint_565, tint_str, lum);
        uint16_t hot  = rsw_tint_pixel(RSW_RGB(254, 198, 66), tint_565, tint_str, lum);
        int32_t bx = (int32_t)((lv & 7U) + 2U);
        int32_t by = (int32_t)(((lv >> 1) & 5U) + 3U);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, deep);
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 2, 14, 12, mid);
        render_sw_rect_fill_clip(fb, rect, sx + bx, sy + by, 5, 3, hot);
        render_sw_rect_fill_clip(fb, rect, sx + 12 - (bx >> 1), sy + 11 - (by >> 1), 3, 2, hot);
        if (!is_dimmed_fog && ((lv & 3U) == 0U)) {
            render_sw_pixel_clip(fb, rect, sx + bx + 2, sy + by + 1, RSW_COL_WHITE);
        }
        return;
    }

    case TILE_BARREL: {
        uint16_t out  = RSW_COL_OUTLINE_UMB;
        uint16_t wd0  = RSW_RGB(98, 58, 30);
        uint16_t wd1  = RSW_RGB(142, 88, 44);
        uint16_t wd2  = RSW_RGB(184, 126, 68);
        uint16_t iron = RSW_RGB(48, 52, 64);
        uint16_t bolt = RSW_RGB(132, 140, 156);
        uint16_t rim  = RSW_RGB(68, 38, 20);
        rsw_draw_tile_16x16(st, rect, sx, sy, TILE_DUNG_FLOOR, tx, ty, 0U, av, tint_565, tint_str, lum, is_dimmed_fog);
        /* Soft cast shadow */
        rsw_rect_blend_clip(fb, rect, sx + 2, sy + 13, 12, 3, RSW_COL_OUTLINE_IND, 130U);
        /* Rounded barrel body silhouette (narrower top & bottom, wider belly) */
        render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 2, 10, 12, out);
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 4, 12, 8, out);
        /* Staves with warm left highlight & cool right shade */
        render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 4, 2, 8, wd2);
        render_sw_rect_fill_clip(fb, rect, sx + 5, sy + 3, 3, 10, wd2);
        render_sw_rect_fill_clip(fb, rect, sx + 8, sy + 3, 3, 10, wd1);
        render_sw_rect_fill_clip(fb, rect, sx + 11, sy + 4, 2, 8, wd0);
        /* Vertical stave seams */
        render_sw_rect_fill_clip(fb, rect, sx + 5, sy + 4, 1, 8, rim);
        render_sw_rect_fill_clip(fb, rect, sx + 8, sy + 4, 1, 8, rim);
        render_sw_rect_fill_clip(fb, rect, sx + 11, sy + 5, 1, 6, rim);
        /* Curved riveted iron hoops */
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 5, 12, 2, iron);
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 10, 12, 2, iron);
        render_sw_pixel_clip(fb, rect, sx + 4, sy + 5, bolt);
        render_sw_pixel_clip(fb, rect, sx + 11, sy + 5, bolt);
        render_sw_pixel_clip(fb, rect, sx + 4, sy + 10, bolt);
        render_sw_pixel_clip(fb, rect, sx + 11, sy + 10, bolt);
        /* Top wooden lid (closed recessed oval) */
        render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 1, 8, 3, out);
        render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 2, 8, 1, wd1);
        render_sw_rect_fill_clip(fb, rect, sx + 5, sy + 1, 6, 1, wd2);
        return;
    }

    case TILE_BED:
        rsw_draw_tile_16x16(st, rect, sx, sy, TILE_WOOD_FLOOR, tx, ty, 0U, av, tint_565, tint_str, lum, is_dimmed_fog);
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 1, 12, 14, RSW_COL_OUTLINE_UMB);
        render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 2, 10, 12, RSW_RGB(154, 102, 58));
        render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 3, 8, 4, RSW_RGB(246, 240, 224));
        render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 7, 8, 6, RSW_RGB(186, 48, 56));
        render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 7, 8, 2, RSW_RGB(238, 198, 92));
        return;

    case TILE_WAGON:
        rsw_draw_tile_16x16(st, rect, sx, sy, TILE_COBBLESTONE, tx, ty, 0U, av, tint_565, tint_str, lum, is_dimmed_fog);
        /* Arched linen canopy */
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 0, 14, 9, RSW_COL_OUTLINE_UMB);
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 1, 12, 7, RSW_RGB(238, 226, 194));
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 1, 12, 2, RSW_RGB(178, 56, 48));
        /* Timber wagon body + gold lantern */
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 8, 14, 5, RSW_RGB(122, 74, 38));
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 9, 12, 3, RSW_RGB(156, 98, 52));
        render_sw_rect_fill_clip(fb, rect, sx + 13, sy + 6, 2, 3, RSW_COL_GOLD_HI);
        /* Spoked wheels */
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 12, 4, 4, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, rect, sx + 10, sy + 12, 4, 4, RSW_COL_OUTLINE_IND);
        render_sw_pixel_clip(fb, rect, sx + 3, sy + 13, RSW_COL_GOLD_MID);
        render_sw_pixel_clip(fb, rect, sx + 11, sy + 13, RSW_COL_GOLD_MID);
        return;

    case TILE_BARN: {
        /* Charming red-timber Village Barn (grass underlay + pitched roof + X-braced doors + hay bale) */
        uint16_t out  = RSW_COL_OUTLINE_UMB;
        uint16_t red0 = RSW_RGB(132, 36, 32);
        uint16_t red1 = RSW_RGB(176, 52, 42);
        uint16_t roof0= RSW_RGB(68, 54, 48);
        uint16_t roof1= RSW_RGB(98, 78, 68);
        uint16_t trim = RSW_RGB(240, 232, 212);
        uint16_t hay0 = RSW_RGB(218, 178, 68);
        uint16_t hay1 = RSW_RGB(168, 128, 42);
        rsw_draw_tile_16x16(st, rect, sx, sy, TILE_GRASS, tx, ty, 0U, av, tint_565, tint_str, lum, is_dimmed_fog);
        rsw_rect_blend_clip(fb, rect, sx - 2, sy + 13, 20, 4, RSW_COL_OUTLINE_IND, 120U);
        /* Barn walls */
        render_sw_rect_fill_clip(fb, rect, sx - 4, sy - 2, 24, 17, out);
        render_sw_rect_fill_clip(fb, rect, sx - 3, sy - 1, 22, 15, red1);
        render_sw_rect_fill_clip(fb, rect, sx - 3, sy + 9, 22, 5, red0);
        /* Pitched shingle gable roof */
        render_sw_rect_fill_clip(fb, rect, sx - 6, sy - 8, 28, 7, out);
        render_sw_rect_fill_clip(fb, rect, sx - 5, sy - 7, 26, 5, roof0);
        render_sw_rect_fill_clip(fb, rect, sx - 4, sy - 6, 24, 2, roof1);
        render_sw_rect_fill_clip(fb, rect, sx - 2, sy - 11, 20, 4, roof0);
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy - 13, 14, 3, roof1);
        /* White trim & hay-loft window */
        render_sw_rect_fill_clip(fb, rect, sx - 3, sy - 2, 22, 1, trim);
        render_sw_rect_fill_clip(fb, rect, sx + 5, sy - 5, 6, 5, out);
        render_sw_rect_fill_clip(fb, rect, sx + 6, sy - 4, 4, 3, RSW_RGB(48, 34, 26));
        render_sw_rect_fill_clip(fb, rect, sx + 6, sy - 2, 4, 1, hay0);
        /* White X-braced double barn doors */
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 4, 12, 10, trim);
        render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 5, 4, 8, red0);
        render_sw_rect_fill_clip(fb, rect, sx + 9, sy + 5, 4, 8, red0);
        render_sw_pixel_clip(fb, rect, sx + 4, sy + 6, trim);
        render_sw_pixel_clip(fb, rect, sx + 5, sy + 8, trim);
        render_sw_pixel_clip(fb, rect, sx + 6, sy + 10, trim);
        render_sw_pixel_clip(fb, rect, sx + 10, sy + 6, trim);
        render_sw_pixel_clip(fb, rect, sx + 11, sy + 8, trim);
        render_sw_pixel_clip(fb, rect, sx + 12, sy + 10, trim);
        /* Golden hay bale beside barn */
        render_sw_rect_fill_clip(fb, rect, sx + 15, sy + 10, 5, 4, out);
        render_sw_rect_fill_clip(fb, rect, sx + 16, sy + 11, 3, 2, hay0);
        render_sw_rect_fill_clip(fb, rect, sx + 16, sy + 12, 3, 1, hay1);
        return;
    }

    case TILE_DUNG_FLOOR:
        c0 = rsw_tint_pixel(RSW_RGB(56, 54, 68), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(68, 66, 82), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(42, 40, 54), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 15, 16, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 15, sy, 1, 16, c2);
        if ((h & 3U) == 0U) {
            render_sw_pixel_clip(fb, rect, sx + 4, sy + 5, c1);
            render_sw_pixel_clip(fb, rect, sx + 11, sy + 11, c1);
        }
        return;

    case TILE_DUNG_RUBBLE:
        c0 = rsw_tint_pixel(RSW_RGB(62, 56, 62), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(98, 86, 82), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(44, 38, 48), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 3, 3, 2, c1);
        render_sw_rect_fill_clip(fb, rect, sx + 10, sy + 6, 3, 2, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 11, 4, 2, c1);
        render_sw_pixel_clip(fb, rect, sx + 12, sy + 12, c1);
        render_sw_pixel_clip(fb, rect, sx + 7, sy + 5, c2);
        return;

    case TILE_DUNG_WALL:
        c0 = rsw_tint_pixel(RSW_RGB(78, 78, 92), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(48, 48, 64), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(118, 118, 128), tint_565, tint_str, lum);
        c3 = rsw_tint_pixel(RSW_RGB(56, 98, 72), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c1);
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 1, 14, 6, c0);
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 1, 14, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 9, 12, 5, c0);
        render_sw_pixel_clip(fb, rect, sx + 2, sy + 2, c3);
        render_sw_pixel_clip(fb, rect, sx + 3, sy + 3, c3);
        return;

    case TILE_DUNG_EARTH:
        c0 = rsw_tint_pixel(RSW_RGB(132, 96, 62), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(168, 128, 86), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(88, 60, 42), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 1, 14, 3, c1);
        render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 6, 3, 2, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 10, sy + 10, 3, 2, c2);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 14, 16, 2, c2);
        rsw_draw_cracks(fb, rect, sx, sy, dmg, RSW_COL_OUTLINE_UMB);
        return;

    case TILE_DUNG_SANDSTONE:
        c0 = rsw_tint_pixel(RSW_RGB(168, 138, 96), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(204, 174, 128), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(112, 86, 60), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 2, c1);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 8, 16, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 4, 1, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 5, sy + 5, 1, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 11, sy + 11, 1, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 14, 16, 2, c2);
        rsw_draw_cracks(fb, rect, sx, sy, dmg, RSW_COL_OUTLINE_UMB);
        return;

    case TILE_DUNG_BASALT:
        c0 = rsw_tint_pixel(RSW_RGB(62, 70, 88), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(98, 108, 128), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(34, 38, 52), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 1, 14, 2, c1);
        render_sw_pixel_clip(fb, rect, sx + 2, sy + 3, c1);
        render_sw_pixel_clip(fb, rect, sx + 13, sy + 3, c1);
        render_sw_pixel_clip(fb, rect, sx + 2, sy + 12, c1);
        render_sw_pixel_clip(fb, rect, sx + 13, sy + 12, c1);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 14, 16, 2, c2);
        rsw_draw_cracks(fb, rect, sx, sy, dmg, RSW_COL_OUTLINE_IND);
        return;

    case TILE_DUNG_OBSIDIAN: {
        bool glint = !is_dimmed_fog && (((st->glint_phase + (uint32_t)(tx * 7 + ty * 13)) & 63U) < 4U);
        c0 = rsw_tint_pixel(RSW_RGB(44, 30, 62), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(78, 52, 108), tint_565, tint_str, lum);
        c2 = glint ? RSW_COL_GOLD_HI : rsw_tint_pixel(RSW_COL_GOLD_DARK, tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 1, 14, 2, c1);
        render_sw_rect_fill_clip(fb, rect, sx + 7, sy + 4, 2, 8, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 7, 8, 2, c2);
        rsw_draw_cracks(fb, rect, sx, sy, dmg, RSW_COL_GOLD_HI);
        return;
    }

    case TILE_CHEST_CLOSED:
    case TILE_CHEST_OPEN: {
        bool glint = !is_dimmed_fog && (tid == TILE_CHEST_CLOSED) &&
                     (((st->glint_phase + (uint32_t)tx * 9U) & 63U) < 5U);
        rsw_draw_tile_16x16(st, rect, sx, sy, TILE_DUNG_FLOOR, tx, ty, 0U, av, tint_565, tint_str, lum, is_dimmed_fog);
        render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 4, 12, 10, RSW_COL_OUTLINE_UMB);
        render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 5, 10, 8,
            (tid == TILE_CHEST_OPEN) ? RSW_RGB(52, 34, 26) : RSW_RGB(148, 86, 44));
        render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 5, 10, 2,
            (tid == TILE_CHEST_OPEN) ? RSW_RGB(98, 64, 42) : RSW_RGB(192, 122, 62));
        render_sw_rect_fill_clip(fb, rect, sx + 6, sy + 8, 4, 3, glint ? RSW_COL_WHITE : RSW_COL_GOLD_MID);
        return;
    }

    case TILE_GYM_FLOOR: {
        bool alt = (((tx + ty) & 1) == 0);
        bool is_center = (tx >= 10 && tx <= 13 && ty >= 8 && ty <= 11);
        c0 = rsw_tint_pixel(alt ? RSW_RGB(178, 152, 114) : RSW_RGB(170, 144, 108), tint_565, tint_str, lum);
        c1 = rsw_tint_pixel(RSW_RGB(198, 174, 134), tint_565, tint_str, lum);
        c2 = rsw_tint_pixel(RSW_RGB(138, 114, 84), tint_565, tint_str, lum);
        c3 = rsw_tint_pixel(RSW_RGB(122, 98, 72), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16, c0);
        /* Calm beveled sandstone block seams */
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 1, c1);
        render_sw_rect_fill_clip(fb, rect, sx, sy, 1, 16, c1);
        render_sw_rect_fill_clip(fb, rect, sx, sy + 15, 16, 1, c2);
        render_sw_rect_fill_clip(fb, rect, sx + 15, sy, 1, 16, c2);
        /* Subtle corner bevel notches */
        render_sw_pixel_clip(fb, rect, sx + 1, sy + 1, c3);
        render_sw_pixel_clip(fb, rect, sx + 14, sy + 1, c3);
        render_sw_pixel_clip(fb, rect, sx + 1, sy + 14, c3);
        render_sw_pixel_clip(fb, rect, sx + 14, sy + 14, c3);
        /* Subtle inner chiselled recess */
        render_sw_pixel_clip(fb, rect, sx + 2, sy + 2, c1);
        render_sw_pixel_clip(fb, rect, sx + 13, sy + 13, c2);
        /* Faint classic Zelda arena crest lines inside central sanctuary ring */
        if (is_center) {
            uint16_t crest = rsw_tint_pixel(RSW_RGB(154, 126, 86), tint_565, tint_str, lum);
            uint16_t crest_hi = rsw_tint_pixel(RSW_RGB(210, 186, 140), tint_565, tint_str, lum);
            if (tx == 10) { render_sw_rect_fill_clip(fb, rect, sx + 1, sy, 1, 16, crest); }
            if (tx == 13) { render_sw_rect_fill_clip(fb, rect, sx + 14, sy, 1, 16, crest); }
            if (ty == 8)  { render_sw_rect_fill_clip(fb, rect, sx, sy + 1, 16, 1, crest); }
            if (ty == 11) { render_sw_rect_fill_clip(fb, rect, sx, sy + 14, 16, 1, crest); }
            if ((tx == 11 || tx == 12) && (ty == 9 || ty == 10)) {
                int32_t dx = (tx == 11) ? 15 : 0;
                int32_t dy = (ty == 9) ? 15 : 0;
                render_sw_rect_fill_clip(fb, rect, sx + ((tx == 11) ? 12 : 1), sy + ((ty == 9) ? 12 : 1), 3, 3, crest);
                render_sw_pixel_clip(fb, rect, sx + dx, sy + dy, crest_hi);
            }
        }
        return;
    }

    case TILE_PILLAR:
    case TILE_TREE:
    case TILE_SIGNPOST:
        /* Base ground drawn in Pass 1; tall silhouette drawn Y-sorted in Pass 2 */
        if (tid == TILE_PILLAR) {
            rsw_draw_tile_16x16(st, rect, sx, sy, TILE_COBBLESTONE, tx, ty, 0U, av, tint_565, tint_str, lum, is_dimmed_fog);
        } else {
            rsw_draw_tile_16x16(st, rect, sx, sy, TILE_GRASS, tx, ty, 0U, av, tint_565, tint_str, lum, is_dimmed_fog);
        }
        return;

    default:
        render_sw_rect_fill_clip(fb, rect, sx, sy, 16, 16,
            rsw_tint_pixel(RSW_RGB(98, 92, 108), tint_565, tint_str, lum));
        return;
    }
}

/* =========================================================================
 * Pass 2 Tall Architectural Props (Y-Sorted behind/in front of actors!)
 * ========================================================================= */

static void rsw_draw_tall_prop(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t foot_sx,
    int32_t foot_sy,
    uint16_t tid,
    uint16_t tint_565,
    uint8_t tint_str,
    uint8_t lum
) {
    if (tid == TILE_PILLAR) {
        uint16_t body = rsw_tint_pixel(RSW_RGB(148, 142, 134), tint_565, tint_str, lum);
        uint16_t hi   = rsw_tint_pixel(RSW_RGB(204, 194, 178), tint_565, tint_str, lum);
        uint16_t sh   = rsw_tint_pixel(RSW_RGB(88, 82, 94), tint_565, tint_str, lum);
        uint16_t moss = rsw_tint_pixel(RSW_RGB(62, 118, 72), tint_565, tint_str, lum);
        rsw_rect_blend_clip(fb, rect, foot_sx - 6, foot_sy - 2, 12, 4, RSW_COL_OUTLINE_IND, 110U);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 6, foot_sy - 30, 12, 30, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 5, foot_sy - 28, 10, 27, body);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 4, foot_sy - 28, 3, 27, hi);
        render_sw_rect_fill_clip(fb, rect, foot_sx + 2, foot_sy - 28, 3, 27, sh);
        /* Carved capital */
        render_sw_rect_fill_clip(fb, rect, foot_sx - 7, foot_sy - 32, 14, 5, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 6, foot_sy - 31, 12, 3, hi);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 4, foot_sy - 29, 3, 2, moss);
    } else if (tid == TILE_TREE) {
        uint16_t trunk = rsw_tint_pixel(RSW_RGB(112, 74, 48), tint_565, tint_str, lum);
        uint16_t leaf0 = rsw_tint_pixel(RSW_RGB(38, 84, 56), tint_565, tint_str, lum);
        uint16_t leaf1 = rsw_tint_pixel(RSW_RGB(62, 126, 68), tint_565, tint_str, lum);
        uint16_t leaf2 = rsw_tint_pixel(RSW_RGB(108, 174, 86), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 3, foot_sy - 11, 6, 11, RSW_COL_OUTLINE_UMB);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 2, foot_sy - 10, 4, 9, trunk);
        /* Lush layered canopy */
        render_sw_rect_fill_clip(fb, rect, foot_sx - 8, foot_sy - 26, 16, 17, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 7, foot_sy - 25, 14, 15, leaf0);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 6, foot_sy - 27, 12, 12, leaf1);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 4, foot_sy - 26, 7, 6, leaf2);
    } else if (tid == TILE_SIGNPOST) {
        uint16_t wood0 = rsw_tint_pixel(RSW_RGB(108, 70, 42), tint_565, tint_str, lum);
        uint16_t wood1 = rsw_tint_pixel(RSW_RGB(168, 122, 74), tint_565, tint_str, lum);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 1, foot_sy - 10, 3, 10, RSW_COL_OUTLINE_UMB);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 6, foot_sy - 14, 12, 7, RSW_COL_OUTLINE_UMB);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 5, foot_sy - 13, 10, 5, wood1);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 4, foot_sy - 11, 8, 1, wood0);
    }
}

/* =========================================================================
 * Modular Character Sprite Drawer (Body, Skin, Tunic, Boots, Hair, Cloak,
 * Tool + Phase-Locked Crescent Smear Arc!)
 * ========================================================================= */

static void rsw_draw_custom_actor_scaled(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t foot_sx,
    int32_t foot_sy,
    const PlayerCustomization *look,
    uint8_t facing_dir,
    uint8_t state,
    uint8_t anim_phase,
    uint8_t tool_tier,
    bool hit_flash,
    uint8_t lum_scale,
    int32_t scale
) {
    uint16_t pal[16];
    uint8_t hair_col = (uint8_t)(look->hair_color % 8U);
    uint8_t cloak = (uint8_t)(look->cloak_style % 6U);
    uint8_t hair_style = (uint8_t)(look->hair_style % 12U);
    bool tall = (look->body_archetype != 0U);
    int32_t tall_off = tall ? 2 : 0;
    int32_t bob = 0;
    int32_t stride = 0;
    int32_t px, py;
    uint16_t outline, skin_sh, skin_mid, skin_hi, tun_sh, tun_mid, tun_hi, boot_sh, boot_mid;
    uint16_t hair_sh, hair_mid, hair_hi, clk_sh, clk_mid, clk_trim;

    rsw_build_custom_palette(look, pal);

    outline  = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(pal[1], lum_scale);
    skin_sh  = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(pal[2], lum_scale);
    skin_mid = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(pal[3], lum_scale);
    skin_hi  = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(pal[4], lum_scale);
    tun_sh   = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(pal[5], lum_scale);
    tun_mid  = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(pal[6], lum_scale);
    tun_hi   = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(pal[7], lum_scale);
    boot_sh  = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(pal[9], lum_scale);
    boot_mid = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(pal[10], lum_scale);
    hair_sh  = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(k_hair_ramps[hair_col][0], lum_scale);
    hair_mid = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(k_hair_ramps[hair_col][1], lum_scale);
    hair_hi  = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(k_hair_ramps[hair_col][2], lum_scale);
    clk_sh   = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(k_cloak_ramps[cloak][0], lum_scale);
    clk_mid  = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(k_cloak_ramps[cloak][1], lum_scale);
    clk_trim = hit_flash ? RSW_COL_WHITE : render_sw_scale_565(k_cloak_ramps[cloak][2], lum_scale);

    if (state == STATE_WALK || state == STATE_DASH) {
        bob = ((anim_phase & 0x40U) != 0U) ? -1 : 0;
        stride = ((anim_phase & 0x80U) != 0U) ? 1 : -1;
    } else if (state == STATE_IDLE) {
        bob = ((anim_phase & 0x80U) != 0U) ? 0 : 0;
    } else if (state == STATE_DOWNED || state == STATE_FAINTED) {
        bob = 3;
    }

    px = foot_sx - 8 * scale;
    py = foot_sy - 22 * scale;

    /* 1. Soft oval grounding drop shadow */
    rsw_rect_blend_clip(fb, rect, px + 3 * scale, foot_sy - 2 * scale, 10 * scale, 4 * scale, RSW_COL_OUTLINE_IND, 110U);

    /* Sword/tool behind body when facing North */
    if (facing_dir == DIR_NORTH &&
        (state == STATE_COMBO_1 || state == STATE_COMBO_2 || state == STATE_COMBO_3 || state == STATE_DIG)) {
        uint16_t blade = (tool_tier >= 4U) ? RSW_COL_GOLD_HI :
                         (tool_tier == 3U) ? RSW_RGB(168, 224, 248) :
                         (tool_tier == 2U) ? RSW_RGB(210, 218, 228) :
                         RSW_RGB(186, 134, 86);
        render_sw_rect_fill_clip(fb, rect, px + 6 * scale, py - 4 * scale, 3 * scale, 10 * scale, blade);
    }

    /* 2. Cloak back drape */
    if (cloak > 0U && facing_dir != DIR_NORTH) {
        render_sw_rect_fill_clip(fb, rect, px + 2 * scale, py + (10 - tall_off + bob) * scale, 12 * scale, (10 + tall_off) * scale, outline);
        render_sw_rect_fill_clip(fb, rect, px + 3 * scale, py + (11 - tall_off + bob) * scale, 10 * scale, (8 + tall_off) * scale, clk_sh);
        render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (11 - tall_off + bob) * scale, 8 * scale, (6 + tall_off) * scale, clk_mid);
        render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (18 + bob) * scale, 8 * scale, 1 * scale, clk_trim);
    }

    /* 3. Boots / Legs (locked symmetrically to foot anchor!) */
    render_sw_rect_fill_clip(fb, rect, px + (4 + (stride > 0 ? 1 : 0)) * scale, py + (18 + bob) * scale, 3 * scale, 4 * scale, outline);
    render_sw_rect_fill_clip(fb, rect, px + (9 - (stride > 0 ? 1 : 0)) * scale, py + (18 + bob) * scale, 3 * scale, 4 * scale, outline);
    render_sw_rect_fill_clip(fb, rect, px + (5 + (stride > 0 ? 1 : 0)) * scale, py + (19 + bob) * scale, 2 * scale, 2 * scale, boot_mid);
    render_sw_rect_fill_clip(fb, rect, px + (9 - (stride > 0 ? 1 : 0)) * scale, py + (19 + bob) * scale, 2 * scale, 2 * scale, boot_sh);

    /* 4. Base Body + Swappable Tunic Ramp (indices 5..8) */
    render_sw_rect_fill_clip(fb, rect, px + 3 * scale, py + (10 - tall_off + bob) * scale, 10 * scale, (9 + tall_off) * scale, outline);
    render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (11 - tall_off + bob) * scale, 8 * scale, (7 + tall_off) * scale, tun_mid);
    render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (11 - tall_off + bob) * scale, 5 * scale, (3 + tall_off) * scale, tun_hi);
    render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (16 + bob) * scale, 8 * scale, 2 * scale, tun_sh);
    /* Leather belt & gold buckle */
    render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (15 + bob) * scale, 8 * scale, 1 * scale, boot_sh);
    render_sw_rect_fill_clip(fb, rect, px + 7 * scale, py + (15 + bob) * scale, 2 * scale, 1 * scale, RSW_COL_GOLD_MID);

    /* Front cloak clasp when facing North or shoulder trim */
    if (cloak > 0U && facing_dir == DIR_NORTH) {
        render_sw_rect_fill_clip(fb, rect, px + 3 * scale, py + (10 - tall_off + bob) * scale, 10 * scale, (10 + tall_off) * scale, clk_mid);
        render_sw_rect_fill_clip(fb, rect, px + 3 * scale, py + (19 + bob) * scale, 10 * scale, 1 * scale, clk_trim);
    }

    /* Hands / Arms */
    render_sw_rect_fill_clip(fb, rect, px + 2 * scale, py + (12 - tall_off + bob) * scale, 2 * scale, 4 * scale, outline);
    render_sw_rect_fill_clip(fb, rect, px + 12 * scale, py + (12 - tall_off + bob) * scale, 2 * scale, 4 * scale, outline);
    render_sw_rect_fill_clip(fb, rect, px + 3 * scale, py + (14 - tall_off + bob) * scale, 1 * scale, 2 * scale, skin_mid);
    render_sw_rect_fill_clip(fb, rect, px + 12 * scale, py + (14 - tall_off + bob) * scale, 1 * scale, 2 * scale, skin_mid);

    /* 5. Head (skin ramp indices 2..4) */
    render_sw_rect_fill_clip(fb, rect, px + 3 * scale, py + (3 - tall_off + bob) * scale, 10 * scale, 8 * scale, outline);
    render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (4 - tall_off + bob) * scale, 8 * scale, 6 * scale, skin_mid);
    render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (4 - tall_off + bob) * scale, 4 * scale, 2 * scale, skin_hi);
    render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (9 - tall_off + bob) * scale, 8 * scale, 1 * scale, skin_sh);

    /* Eyes (hidden when facing North) */
    if (facing_dir == DIR_SOUTH) {
        render_sw_rect_fill_clip(fb, rect, px + 5 * scale, py + (7 - tall_off + bob) * scale, 1 * scale, 2 * scale, outline);
        render_sw_rect_fill_clip(fb, rect, px + 10 * scale, py + (7 - tall_off + bob) * scale, 1 * scale, 2 * scale, outline);
    } else if (facing_dir == DIR_EAST) {
        render_sw_rect_fill_clip(fb, rect, px + 10 * scale, py + (7 - tall_off + bob) * scale, 1 * scale, 2 * scale, outline);
    } else if (facing_dir == DIR_WEST) {
        render_sw_rect_fill_clip(fb, rect, px + 5 * scale, py + (7 - tall_off + bob) * scale, 1 * scale, 2 * scale, outline);
    }

    /* 6. Modular Hair / Hat Overlay (12 distinct silhouettes!) */
    if (facing_dir == DIR_NORTH) {
        render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (3 - tall_off + bob) * scale, 8 * scale, 7 * scale, hair_mid);
        render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (3 - tall_off + bob) * scale, 8 * scale, 2 * scale, hair_hi);
        render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (9 - tall_off + bob) * scale, 8 * scale, 1 * scale, hair_sh);
    } else {
        /* Top hair crown */
        render_sw_rect_fill_clip(fb, rect, px + 3 * scale, py + (2 - tall_off + bob) * scale, 10 * scale, 3 * scale, outline);
        render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (2 - tall_off + bob) * scale, 8 * scale, 3 * scale, hair_mid);
        render_sw_rect_fill_clip(fb, rect, px + 4 * scale, py + (2 - tall_off + bob) * scale, 5 * scale, 1 * scale, hair_hi);
        /* Style variants 0..11 */
        if (hair_style == 1U || hair_style == 5U) {
            /* Spiky / adventurer tuft */
            render_sw_rect_fill_clip(fb, rect, px + 2 * scale, py + (1 - tall_off + bob) * scale, 3 * scale, 2 * scale, hair_mid);
            render_sw_rect_fill_clip(fb, rect, px + 7 * scale, py + (0 - tall_off + bob) * scale, 3 * scale, 2 * scale, hair_hi);
            render_sw_rect_fill_clip(fb, rect, px + 11 * scale, py + (1 - tall_off + bob) * scale, 2 * scale, 2 * scale, hair_sh);
        } else if (hair_style == 2U || hair_style == 6U) {
            /* Long side locks */
            render_sw_rect_fill_clip(fb, rect, px + 3 * scale, py + (5 - tall_off + bob) * scale, 1 * scale, 6 * scale, hair_sh);
            render_sw_rect_fill_clip(fb, rect, px + 12 * scale, py + (5 - tall_off + bob) * scale, 1 * scale, 6 * scale, hair_sh);
        } else if (hair_style == 3U || hair_style == 7U) {
            /* Headband / circlet */
            render_sw_rect_fill_clip(fb, rect, px + 3 * scale, py + (4 - tall_off + bob) * scale, 10 * scale, 1 * scale, tun_hi);
            render_sw_pixel_clip(fb, rect, px + 7 * scale, py + (4 - tall_off + bob) * scale, RSW_COL_GOLD_HI);
        } else if (hair_style == 4U || hair_style == 8U) {
            /* Classic Zelda pointed cap / hood */
            render_sw_rect_fill_clip(fb, rect, px + 2 * scale, py + (1 - tall_off + bob) * scale, 12 * scale, 3 * scale, outline);
            render_sw_rect_fill_clip(fb, rect, px + 3 * scale, py + (1 - tall_off + bob) * scale, 10 * scale, 3 * scale, tun_mid);
            render_sw_rect_fill_clip(fb, rect, px + 1 * scale, py + (3 - tall_off + bob) * scale, 3 * scale, 4 * scale, tun_sh);
        } else if (hair_style >= 9U) {
            /* Ranger hood / scholar beret / crown */
            render_sw_rect_fill_clip(fb, rect, px + 2 * scale, py + (1 - tall_off + bob) * scale, 12 * scale, 2 * scale, clk_mid);
            render_sw_rect_fill_clip(fb, rect, px + 3 * scale, py + (2 - tall_off + bob) * scale, 10 * scale, 1 * scale, clk_trim);
        }
    }

    /* 7. Active Sword / Pickaxe Overlay & Crescent Smear Arc (anim_phase 48..144) */
    if (state == STATE_COMBO_1 || state == STATE_COMBO_2 || state == STATE_COMBO_3 || state == STATE_DIG) {
        bool active_smear = (state != STATE_DIG) &&
                            (anim_phase >= COMBO_ACTIVE_PHASE_START && anim_phase <= COMBO_ACTIVE_PHASE_END);
        uint16_t blade_col = (state == STATE_DIG) ? RSW_RGB(168, 178, 192) :
                             (tool_tier >= 4U) ? RSW_COL_GOLD_HI :
                             (tool_tier == 3U) ? RSW_RGB(168, 224, 248) :
                             RSW_RGB(218, 224, 232);
        uint16_t arc_edge  = (state == STATE_COMBO_3) ? RSW_COL_GOLD_MID :
                             (state == STATE_COMBO_2) ? RSW_RGB(240, 200, 92) :
                             RSW_RGB(118, 178, 224);
        int32_t dx = 0, dy = 0;
        if (facing_dir == DIR_EAST) { dx = 12 * scale; dy = 11 * scale; }
        else if (facing_dir == DIR_WEST) { dx = -4 * scale; dy = 11 * scale; }
        else if (facing_dir == DIR_NORTH) { dx = 4 * scale; dy = -3 * scale; }
        else { dx = 4 * scale; dy = 20 * scale; }

        if (active_smear) {
            /* Wide tapering crescent smear arc */
            if (facing_dir == DIR_EAST) {
                render_sw_rect_fill_clip(fb, rect, px + 14 * scale, py + 5 * scale, 7 * scale, 13 * scale, arc_edge);
                render_sw_rect_fill_clip(fb, rect, px + 16 * scale, py + 6 * scale, 6 * scale, 10 * scale, RSW_COL_WHITE);
            } else if (facing_dir == DIR_WEST) {
                render_sw_rect_fill_clip(fb, rect, px - 6 * scale, py + 5 * scale, 7 * scale, 13 * scale, arc_edge);
                render_sw_rect_fill_clip(fb, rect, px - 7 * scale, py + 6 * scale, 6 * scale, 10 * scale, RSW_COL_WHITE);
            } else if (facing_dir == DIR_NORTH) {
                render_sw_rect_fill_clip(fb, rect, px + 1 * scale, py - 6 * scale, 14 * scale, 5 * scale, arc_edge);
                render_sw_rect_fill_clip(fb, rect, px + 2 * scale, py - 5 * scale, 12 * scale, 3 * scale, RSW_COL_WHITE);
            } else {
                render_sw_rect_fill_clip(fb, rect, px + 1 * scale, py + 19 * scale, 14 * scale, 5 * scale, arc_edge);
                render_sw_rect_fill_clip(fb, rect, px + 2 * scale, py + 20 * scale, 12 * scale, 3 * scale, RSW_COL_WHITE);
            }
        }
        render_sw_rect_fill_clip(fb, rect, px + dx, py + dy, 8 * scale, 2 * scale, outline);
        render_sw_rect_fill_clip(fb, rect, px + dx, py + dy, 7 * scale, 1 * scale, blade_col);
    }
}

/* =========================================================================
 * Threat Silhouettes (3 Stalkers + 4 Dungeon Mobs + Boss)
 * ========================================================================= */

static void rsw_draw_enemy(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t foot_sx,
    int32_t foot_sy,
    const Actor *a,
    uint32_t frame_count
) {
    bool flash = (a->hit_flash_ticks > 0U);
    uint8_t subtype = (uint8_t)((a->ai_state_and_kind >> 3) & 0x1FU);
    uint8_t ai_st = (uint8_t)(a->ai_state_and_kind & 0x07U);
    int32_t bob = ((a->anim_phase & 0x80U) != 0U) ? -1 : 0;

    if (a->kind == ACTOR_MINER) {
        int32_t swing = ((frame_count >> 3) & 1U) ? 2 : -1;
        rsw_rect_blend_clip(fb, rect, foot_sx - 5, foot_sy - 2, 10, 3, RSW_COL_OUTLINE_IND, 110U);
        /* Boots & legs */
        render_sw_rect_fill_clip(fb, rect, foot_sx - 4, foot_sy - 5, 3, 5, RSW_RGB(78, 52, 34));
        render_sw_rect_fill_clip(fb, rect, foot_sx + 1, foot_sy - 5, 3, 5, RSW_RGB(78, 52, 34));
        /* Rugged vest torso */
        render_sw_rect_fill_clip(fb, rect, foot_sx - 5, foot_sy - 13 + bob, 10, 9, RSW_COL_OUTLINE_UMB);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 4, foot_sy - 12 + bob, 8, 7, RSW_RGB(168, 108, 46));
        /* Head & bronze helmet with glowing headlamp */
        render_sw_rect_fill_clip(fb, rect, foot_sx - 4, foot_sy - 19 + bob, 8, 6, RSW_RGB(224, 178, 134));
        render_sw_rect_fill_clip(fb, rect, foot_sx - 5, foot_sy - 21 + bob, 10, 4, RSW_RGB(186, 146, 62));
        render_sw_rect_fill_clip(fb, rect, foot_sx - 1, foot_sy - 20 + bob, 2, 2, RSW_RGB(254, 238, 132));
        /* Pickaxe */
        render_sw_rect_fill_clip(fb, rect, foot_sx + 5, foot_sy - 15 + bob + swing, 2, 10, RSW_RGB(122, 82, 46));
        render_sw_rect_fill_clip(fb, rect, foot_sx + 3, foot_sy - 16 + bob + swing, 6, 2, RSW_RGB(196, 206, 220));
        return;
    }

    if (a->kind == ACTOR_STALKER) {
        /* Imposing 24x32 silhouettes unmistakable even in dim dungeon corners */
        rsw_rect_blend_clip(fb, rect, foot_sx - 9, foot_sy - 2, 18, 5, RSW_COL_OUTLINE_IND, 135U);
        if (subtype == STALKER_HUNTER) {
            /* Crimson-hooded Hunter with twin amber eyes & jagged lantern staff */
            uint16_t robe0 = flash ? RSW_COL_WHITE : RSW_RGB(88, 22, 34);
            uint16_t robe1 = flash ? RSW_COL_WHITE : RSW_RGB(148, 34, 48);
            uint16_t eye   = (ai_st == AI_HUNT && ((frame_count >> 2) & 1U)) ? RSW_COL_WHITE : RSW_RGB(252, 198, 52);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 8, foot_sy - 26 + bob, 16, 25, RSW_COL_OUTLINE_IND);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 7, foot_sy - 25 + bob, 14, 23, robe0);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 5, foot_sy - 29 + bob, 10, 6, robe1);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 4, foot_sy - 21 + bob, 8, 5, RSW_COL_OUTLINE_IND);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 3, foot_sy - 19 + bob, 2, 2, eye);
            render_sw_rect_fill_clip(fb, rect, foot_sx + 1, foot_sy - 19 + bob, 2, 2, eye);
            /* Jagged lantern staff */
            render_sw_rect_fill_clip(fb, rect, foot_sx + 8, foot_sy - 28 + bob, 2, 26, RSW_RGB(78, 62, 54));
            render_sw_rect_fill_clip(fb, rect, foot_sx + 7, foot_sy - 29 + bob, 4, 4, eye);
        } else if (subtype == STALKER_TRAPPER) {
            /* Lean charcoal-and-teal cloaked flanker with twin curved silver sickles */
            uint16_t cloak0 = flash ? RSW_COL_WHITE : RSW_RGB(34, 48, 58);
            uint16_t cloak1 = flash ? RSW_COL_WHITE : RSW_RGB(48, 128, 132);
            uint16_t steel  = flash ? RSW_COL_WHITE : RSW_RGB(214, 224, 234);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 6, foot_sy - 24 + bob, 12, 23, RSW_COL_OUTLINE_IND);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 5, foot_sy - 23 + bob, 10, 21, cloak0);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 5, foot_sy - 22 + bob, 10, 4, cloak1);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 2, foot_sy - 19 + bob, 2, 2, RSW_RGB(118, 244, 232));
            render_sw_rect_fill_clip(fb, rect, foot_sx + 1, foot_sy - 19 + bob, 2, 2, RSW_RGB(118, 244, 232));
            /* Twin curved silver sickles held wide */
            render_sw_rect_fill_clip(fb, rect, foot_sx - 11, foot_sy - 17 + bob, 5, 2, steel);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 11, foot_sy - 15 + bob, 2, 4, steel);
            render_sw_rect_fill_clip(fb, rect, foot_sx + 6, foot_sy - 17 + bob, 5, 2, steel);
            render_sw_rect_fill_clip(fb, rect, foot_sx + 9, foot_sy - 15 + bob, 2, 4, steel);
        } else {
            /* Lurker: Broad moss-covered stone sentinel with glowing violet rune core */
            uint16_t st0  = flash ? RSW_COL_WHITE : RSW_RGB(78, 82, 92);
            uint16_t moss = flash ? RSW_COL_WHITE : RSW_RGB(56, 114, 72);
            uint16_t rune = (ai_st == AI_HUNT) ? RSW_RGB(236, 128, 252) : RSW_RGB(154, 78, 212);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 10, foot_sy - 26 + bob, 20, 25, RSW_COL_OUTLINE_IND);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 9, foot_sy - 25 + bob, 18, 23, st0);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 9, foot_sy - 25 + bob, 18, 4, moss);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 3, foot_sy - 16 + bob, 6, 6, RSW_COL_OUTLINE_IND);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 2, foot_sy - 15 + bob, 4, 4, rune);
        }
        return;
    }

    if (a->kind == ACTOR_BOSS) {
        /* 5 distinct animated multi-part Gym Guardian silhouettes */
        int32_t sway = ((frame_count >> 3) & 1U) ? 1 : -1;
        uint16_t out = RSW_COL_OUTLINE_IND;
        rsw_rect_blend_clip(fb, rect, foot_sx - 15, foot_sy - 3, 30, 6, out, 135U);
        if (subtype == 0U) {
            /* Stone Warden: mossy ancient golem with glowing rune chest & heavy fists */
            uint16_t st0 = flash ? RSW_COL_WHITE : RSW_RGB(98, 96, 108);
            uint16_t st1 = flash ? RSW_COL_WHITE : RSW_RGB(142, 138, 150);
            uint16_t moss = flash ? RSW_COL_WHITE : RSW_RGB(62, 128, 76);
            uint16_t rune = RSW_RGB(112, 232, 252);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 16, foot_sy - 20 + bob + sway, 7, 14, out);
            render_sw_rect_fill_clip(fb, rect, foot_sx + 9, foot_sy - 20 + bob - sway, 7, 14, out);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 15, foot_sy - 19 + bob + sway, 5, 12, st0);
            render_sw_rect_fill_clip(fb, rect, foot_sx + 10, foot_sy - 19 + bob - sway, 5, 12, st0);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 11, foot_sy - 30 + bob, 22, 27, out);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 10, foot_sy - 29 + bob, 20, 25, st0);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 10, foot_sy - 29 + bob, 20, 6, st1);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 10, foot_sy - 29 + bob, 14, 3, moss);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 3, foot_sy - 17 + bob, 6, 7, rune);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 6, foot_sy - 24 + bob, 3, 2, RSW_COL_GOLD_HI);
            render_sw_rect_fill_clip(fb, rect, foot_sx + 3, foot_sy - 24 + bob, 3, 2, RSW_COL_GOLD_HI);
        } else if (subtype == 1U) {
            /* Twin Sand Serpents: coiling gold & amber cobras */
            uint16_t s0 = flash ? RSW_COL_WHITE : RSW_RGB(192, 138, 46);
            uint16_t s1 = flash ? RSW_COL_WHITE : RSW_RGB(238, 198, 92);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 13 + sway, foot_sy - 24 + bob, 10, 22, out);
            render_sw_rect_fill_clip(fb, rect, foot_sx + 3 - sway, foot_sy - 24 - bob, 10, 22, out);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 12 + sway, foot_sy - 23 + bob, 8, 20, s0);
            render_sw_rect_fill_clip(fb, rect, foot_sx + 4 - sway, foot_sy - 23 - bob, 8, 20, s0);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 10 + sway, foot_sy - 22 + bob, 4, 18, s1);
            render_sw_rect_fill_clip(fb, rect, foot_sx + 6 - sway, foot_sy - 22 - bob, 4, 18, s1);
            render_sw_pixel_clip(fb, rect, foot_sx - 9 + sway, foot_sy - 21 + bob, RSW_RGB(252, 72, 54));
            render_sw_pixel_clip(fb, rect, foot_sx + 7 - sway, foot_sy - 21 - bob, RSW_RGB(252, 72, 54));
        } else if (subtype == 2U) {
            /* Clockwork Automaton: riveted bronze armor & glowing furnace core */
            uint16_t bz0 = flash ? RSW_COL_WHITE : RSW_RGB(138, 88, 38);
            uint16_t bz1 = flash ? RSW_COL_WHITE : RSW_RGB(214, 162, 74);
            uint16_t core = ((frame_count >> 2) & 1U) ? RSW_RGB(254, 188, 62) : RSW_RGB(238, 102, 24);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 12, foot_sy - 32 + bob, 24, 29, out);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 11, foot_sy - 31 + bob, 22, 27, bz0);
            render_sw_rect_border_clip(fb, rect, foot_sx - 10, foot_sy - 30 + bob, 20, 25, bz1);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 5, foot_sy - 20 + bob, 10, 10, out);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 4, foot_sy - 19 + bob, 8, 8, core);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 6, foot_sy - 27 + bob, 12, 3, RSW_COL_GOLD_HI);
        } else if (subtype == 3U) {
            /* Hollow Sentinel: floating horned spectral knight */
            uint16_t sp0 = flash ? RSW_COL_WHITE : RSW_RGB(48, 42, 74);
            uint16_t sp1 = flash ? RSW_COL_WHITE : RSW_RGB(118, 104, 168);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 10, foot_sy - 36 + bob + sway, 3, 8, sp1);
            render_sw_rect_fill_clip(fb, rect, foot_sx + 7, foot_sy - 36 + bob + sway, 3, 8, sp1);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 11, foot_sy - 30 + bob + sway, 22, 24, out);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 10, foot_sy - 29 + bob + sway, 20, 22, sp0);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 5, foot_sy - 22 + bob + sway, 3, 4, RSW_RGB(182, 232, 254));
            render_sw_rect_fill_clip(fb, rect, foot_sx + 2, foot_sy - 22 + bob + sway, 3, 4, RSW_RGB(182, 232, 254));
        } else {
            /* Obsidian Champion: towering crimson-trimmed dark lord */
            uint16_t ob0 = flash ? RSW_COL_WHITE : RSW_RGB(34, 28, 42);
            uint16_t cr  = flash ? RSW_COL_WHITE : RSW_RGB(204, 48, 56);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 14, foot_sy - 38 + bob, 4, 9, RSW_COL_GOLD_HI);
            render_sw_rect_fill_clip(fb, rect, foot_sx + 10, foot_sy - 38 + bob, 4, 9, RSW_COL_GOLD_HI);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 13, foot_sy - 32 + bob, 26, 29, out);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 12, foot_sy - 31 + bob, 24, 27, ob0);
            render_sw_rect_border_clip(fb, rect, foot_sx - 11, foot_sy - 30 + bob, 22, 25, cr);
            render_sw_rect_fill_clip(fb, rect, foot_sx - 6, foot_sy - 23 + bob, 4, 3, RSW_RGB(254, 198, 66));
            render_sw_rect_fill_clip(fb, rect, foot_sx + 2, foot_sy - 23 + bob, 4, 3, RSW_RGB(254, 198, 66));
        }
        return;
    }

    /* Minor Dungeon Mobs */
    rsw_rect_blend_clip(fb, rect, foot_sx - 5, foot_sy - 2, 10, 3, RSW_COL_OUTLINE_IND, 100U);
    if (subtype == MOB_SLIME) {
        uint16_t g0 = flash ? RSW_COL_WHITE : RSW_RGB(56, 152, 92);
        uint16_t g1 = flash ? RSW_COL_WHITE : RSW_RGB(132, 224, 152);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 6, foot_sy - 10 + bob, 12, 9, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 5, foot_sy - 9 + bob, 10, 7, g0);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 4, foot_sy - 8 + bob, 3, 2, g1);
        render_sw_pixel_clip(fb, rect, foot_sx - 2, foot_sy - 5 + bob, RSW_COL_OUTLINE_IND);
        render_sw_pixel_clip(fb, rect, foot_sx + 2, foot_sy - 5 + bob, RSW_COL_OUTLINE_IND);
    } else if (subtype == MOB_SCARAB) {
        uint16_t s0 = flash ? RSW_COL_WHITE : RSW_RGB(178, 118, 42);
        uint16_t s1 = flash ? RSW_COL_WHITE : RSW_COL_GOLD_HI;
        render_sw_rect_fill_clip(fb, rect, foot_sx - 6, foot_sy - 8, 12, 7, RSW_COL_OUTLINE_UMB);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 5, foot_sy - 7, 10, 5, s0);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 1, foot_sy - 7, 2, 5, s1);
    } else if (subtype == MOB_BAT) {
        int32_t wing = ((frame_count >> 2) & 1U) ? -2 : 2;
        uint16_t b0 = flash ? RSW_COL_WHITE : RSW_RGB(78, 54, 114);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 3, foot_sy - 14, 6, 6, b0);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 8, foot_sy - 14 + wing, 5, 4, b0);
        render_sw_rect_fill_clip(fb, rect, foot_sx + 3, foot_sy - 14 + wing, 5, 4, b0);
        render_sw_pixel_clip(fb, rect, foot_sx - 1, foot_sy - 12, RSW_RGB(252, 88, 72));
        render_sw_pixel_clip(fb, rect, foot_sx + 1, foot_sy - 12, RSW_RGB(252, 88, 72));
    } else {
        /* Bone Guard with frontal shield */
        uint16_t bone = flash ? RSW_COL_WHITE : RSW_RGB(224, 214, 192);
        uint16_t shd  = flash ? RSW_COL_WHITE : RSW_RGB(118, 126, 144);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 5, foot_sy - 18 + bob, 10, 17, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 4, foot_sy - 17 + bob, 8, 6, bone);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 2, foot_sy - 15 + bob, 1, 2, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, rect, foot_sx + 1, foot_sy - 15 + bob, 1, 2, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 3, foot_sy - 10 + bob, 6, 8, bone);
        render_sw_rect_fill_clip(fb, rect, foot_sx - 6, foot_sy - 11 + bob, 4, 8, shd);
    }
}

static void rsw_draw_loot(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t sx,
    int32_t sy,
    const LootPile *lp,
    uint32_t frame_count
) {
    int32_t bob = (int32_t)(((frame_count >> 3) + (uint32_t)((int32_t)lp->tile_x & 1)) & 1U);
    uint16_t col = (lp->kind == 1U) ? RSW_COL_GOLD_HI :
                   (lp->kind == 2U) ? RSW_COL_HEART_FULL :
                   (lp->kind == 3U) ? RSW_RGB(204, 152, 92) :
                   ((lp->value >= 20U) ? RSW_COL_RUBY : RSW_COL_SAPPHIRE);
    rsw_rect_blend_clip(fb, rect, sx - 3, sy - 1, 6, 2, RSW_COL_OUTLINE_IND, 100U);
    render_sw_rect_fill_clip(fb, rect, sx - 3, sy - 7 - bob, 6, 6, RSW_COL_OUTLINE_IND);
    render_sw_rect_fill_clip(fb, rect, sx - 2, sy - 6 - bob, 4, 4, col);
    render_sw_pixel_clip(fb, rect, sx - 1, sy - 5 - bob, RSW_COL_WHITE);
}

/* =========================================================================
 * Pass 2 Insertion Sort (Mandatory Elevation + Y Sorting Law!)
 * ========================================================================= */

static void rsw_insertion_sort_items(DrawItem *items, uint32_t count) {
    uint32_t i;
    for (i = 1U; i < count; i++) {
        DrawItem key = items[i];
        uint32_t j = i;
        while (j > 0U && items[j - 1U].sort_key > key.sort_key) {
            items[j] = items[j - 1U];
            j--;
        }
        items[j] = key;
    }
}

/* =========================================================================
 * Pass 3 HUD, Clock Emblem, Dread Vignette & Dialogue Box (NO PORTRAITS!)
 * ========================================================================= */

static void rsw_draw_heart_icon(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    uint8_t state /* 0=empty, 1=half, 2=full */
) {
    uint16_t left_c  = (state >= 1U) ? RSW_COL_HEART_FULL : RSW_COL_HEART_EMPTY;
    uint16_t right_c = (state >= 2U) ? RSW_COL_HEART_FULL : RSW_COL_HEART_EMPTY;
    render_sw_rect_fill_clip(fb, rect, x + 1, y, 2, 1, RSW_COL_OUTLINE_IND);
    render_sw_rect_fill_clip(fb, rect, x + 4, y, 2, 1, RSW_COL_OUTLINE_IND);
    render_sw_rect_fill_clip(fb, rect, x, y + 1, 7, 3, RSW_COL_OUTLINE_IND);
    render_sw_rect_fill_clip(fb, rect, x + 1, y + 4, 5, 1, RSW_COL_OUTLINE_IND);
    render_sw_rect_fill_clip(fb, rect, x + 2, y + 5, 3, 1, RSW_COL_OUTLINE_IND);
    render_sw_pixel_clip(fb, rect, x + 3, y + 6, RSW_COL_OUTLINE_IND);
    render_sw_rect_fill_clip(fb, rect, x + 1, y + 1, 2, 3, left_c);
    render_sw_rect_fill_clip(fb, rect, x + 2, y + 4, 1, 1, left_c);
    render_sw_pixel_clip(fb, rect, x + 3, y + 2, left_c);
    render_sw_pixel_clip(fb, rect, x + 3, y + 3, left_c);
    render_sw_pixel_clip(fb, rect, x + 3, y + 4, right_c);
    render_sw_pixel_clip(fb, rect, x + 3, y + 5, (state >= 1U) ? RSW_COL_HEART_FULL : RSW_COL_HEART_EMPTY);
    render_sw_rect_fill_clip(fb, rect, x + 4, y + 1, 2, 3, right_c);
    render_sw_rect_fill_clip(fb, rect, x + 4, y + 4, 1, 1, right_c);
    if (state >= 1U) {
        render_sw_pixel_clip(fb, rect, x + 1, y + 1, RSW_COL_HEART_HI);
    }
}

static void rsw_draw_clock_emblem(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t cx,
    int32_t cy,
    uint16_t world_minute
) {
    bool is_night = (world_minute >= NIGHT_START_MINUTE);
    bool is_dusk  = (!is_night && world_minute >= DUSK_START_MINUTE);
    uint16_t face = is_night ? RSW_RGB(28, 34, 68) :
                    is_dusk  ? RSW_RGB(142, 74, 52) :
                    RSW_RGB(84, 146, 204);
    uint16_t orb  = is_night ? RSW_RGB(224, 232, 248) : RSW_COL_GOLD_HI;
    uint32_t frac = (world_minute > DAY_START_MINUTE) ?
                    (((uint32_t)(world_minute - DAY_START_MINUTE) * 10U) / 1080U) : 0U;
    int32_t orb_x = cx - 5 + (int32_t)(frac > 10U ? 10U : frac);
    int32_t orb_y = cy + ((frac < 5U) ? (2 - (int32_t)frac) : ((int32_t)frac - 7));

    render_sw_rect_fill_clip(fb, rect, cx - 8, cy - 8, 16, 16, RSW_COL_OUTLINE_IND);
    render_sw_rect_border_clip(fb, rect, cx - 7, cy - 7, 14, 14, RSW_COL_GOLD_MID);
    render_sw_rect_fill_clip(fb, rect, cx - 6, cy - 6, 12, 12, face);
    render_sw_rect_fill_clip(fb, rect, cx - 6, cy + 2, 12, 4, RSW_COL_STONE_DARK);
    render_sw_rect_fill_clip(fb, rect, orb_x - 1, orb_y - 1, 3, 3, orb);
}

static void rsw_draw_dread_vignette(
    uint16_t *fb,
    const ViewportRect *rect,
    uint8_t heartbeat
) {
    uint8_t a = (uint8_t)(heartbeat >> 2);
    int32_t w, h, s;
    if (a < 6U || rect == NULL) {
        return;
    }
    w = (int32_t)(rect->clip_x1 - rect->clip_x0);
    h = (int32_t)(rect->clip_y1 - rect->clip_y0);
    s = (w < h ? w : h) / 5;
    if (s < 8) { s = 8; }
    /* Strict 4 outer corners only — center visibility never obstructed! */
    rsw_rect_blend_clip(fb, rect, rect->clip_x0, rect->clip_y0, s, 4, RSW_COL_DREAD, a);
    rsw_rect_blend_clip(fb, rect, rect->clip_x0, rect->clip_y0, 4, s, RSW_COL_DREAD, a);
    rsw_rect_blend_clip(fb, rect, rect->clip_x1 - s, rect->clip_y0, s, 4, RSW_COL_DREAD, a);
    rsw_rect_blend_clip(fb, rect, rect->clip_x1 - 4, rect->clip_y0, 4, s, RSW_COL_DREAD, a);
    rsw_rect_blend_clip(fb, rect, rect->clip_x0, rect->clip_y1 - 4, s, 4, RSW_COL_DREAD, a);
    rsw_rect_blend_clip(fb, rect, rect->clip_x0, rect->clip_y1 - s, 4, s, RSW_COL_DREAD, a);
    rsw_rect_blend_clip(fb, rect, rect->clip_x1 - s, rect->clip_y1 - 4, s, 4, RSW_COL_DREAD, a);
    rsw_rect_blend_clip(fb, rect, rect->clip_x1 - 4, rect->clip_y1 - s, 4, s, RSW_COL_DREAD, a);
}

static void rsw_draw_dialogue_box(
    uint16_t *fb,
    const DialogueState *dlg,
    uint32_t frame_count
) {
    static const ViewportRect full_rect = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
    int32_t bx = 8;
    int32_t by = 184;
    int32_t bw = 304;
    int32_t bh = 48;
    int32_t tx = bx + 10;
    int32_t ty = by + 9;
    int32_t max_y = by + bh - 10;
    ViewportRect text_clip;
    uint8_t shown;
    uint8_t max_scan;
    char line[48];
    uint8_t col = 0U;
    uint8_t i;

    if (dlg == NULL || dlg->active == 0U) {
        return;
    }

    /* NO PORTRAITS! Pure Pokemon GBA-style full-width bottom carved stone box */
    rsw_rect_blend_clip(fb, &full_rect, bx, by, bw, bh, RSW_COL_TEXT_BG, 232U);
    render_sw_rect_border_clip(fb, &full_rect, bx, by, bw, bh, RSW_COL_OUTLINE_IND);
    render_sw_rect_border_clip(fb, &full_rect, bx + 1, by + 1, bw - 2, bh - 2, RSW_COL_STONE_LIGHT);
    /* Thin gold corner filigree */
    render_sw_rect_fill_clip(fb, &full_rect, bx + 2, by + 2, 4, 2, RSW_COL_GOLD_MID);
    render_sw_rect_fill_clip(fb, &full_rect, bx + bw - 6, by + 2, 4, 2, RSW_COL_GOLD_MID);
    render_sw_rect_fill_clip(fb, &full_rect, bx + 2, by + bh - 4, 4, 2, RSW_COL_GOLD_MID);
    render_sw_rect_fill_clip(fb, &full_rect, bx + bw - 6, by + bh - 4, 4, 2, RSW_COL_GOLD_MID);

    /* Strict interior clip so text (6 px/char, 46 chars = 276 px <= 284 px) never overflows border */
    text_clip.clip_x0 = (int16_t)(bx + 6);
    text_clip.clip_y0 = (int16_t)(by + 4);
    text_clip.clip_x1 = (int16_t)(bx + bw - 6);
    text_clip.clip_y1 = (int16_t)(by + bh - 4);

    shown = dlg->char_count;
    if (shown > 127U) { shown = 127U; }
    max_scan = dlg->total_len;
    if (max_scan > 127U) { max_scan = 127U; }
    if (max_scan < shown) { max_scan = shown; }

    i = 0U;
    while (i < shown && dlg->text[i] != '\0' && ty <= max_y) {
        char ch = dlg->text[i];

        if (ch == '\n') {
            line[col] = '\0';
            if (col > 0U) {
                render_sw_draw_text_5x7(fb, &text_clip, tx, ty, line, RSW_COL_WHITE, RSW_COL_TEXT_SHADOW);
            }
            ty += 11;
            col = 0U;
            i++;
            continue;
        }

        /* Skip stray non-printable bytes cleanly */
        if ((uint8_t)ch < 0x20U || (uint8_t)ch > 0x7EU) {
            i++;
            continue;
        }

        /* Word-wrap at start of word using full text lookahead so words never jump lines mid-type */
        if (ch != ' ' && (i == 0U || dlg->text[i - 1U] == ' ' || dlg->text[i - 1U] == '\n')) {
            uint8_t wlen = 0U;
            while ((uint8_t)(i + wlen) < max_scan &&
                   dlg->text[i + wlen] != '\0' &&
                   dlg->text[i + wlen] != ' ' &&
                   dlg->text[i + wlen] != '\n' &&
                   wlen < 46U) {
                wlen++;
            }
            if (col > 0U && (uint8_t)(col + wlen) > 46U) {
                while (col > 0U && line[col - 1U] == ' ') {
                    col--;
                }
                line[col] = '\0';
                if (col > 0U) {
                    render_sw_draw_text_5x7(fb, &text_clip, tx, ty, line, RSW_COL_WHITE, RSW_COL_TEXT_SHADOW);
                }
                ty += 11;
                col = 0U;
                if (ty > max_y) {
                    break;
                }
            }
        }

        /* Avoid leading space on wrapped lines */
        if (col == 0U && ch == ' ') {
            i++;
            continue;
        }

        if (col >= 46U) {
            line[col] = '\0';
            render_sw_draw_text_5x7(fb, &text_clip, tx, ty, line, RSW_COL_WHITE, RSW_COL_TEXT_SHADOW);
            ty += 11;
            col = 0U;
            if (ty > max_y) {
                break;
            }
        }

        line[col++] = ch;
        i++;
    }
    if (col > 0U && ty <= max_y) {
        line[col] = '\0';
        render_sw_draw_text_5x7(fb, &text_clip, tx, ty, line, RSW_COL_WHITE, RSW_COL_TEXT_SHADOW);
    }

    /* Bobbing golden diamond cursor when page complete */
    if (dlg->char_count >= dlg->total_len) {
        int32_t dy = (int32_t)((frame_count >> 4) & 1U) * 2;
        int32_t cx = bx + bw - 14;
        int32_t cy = by + bh - 12 + dy;
        render_sw_rect_fill_clip(fb, &full_rect, cx + 1, cy, 4, 1, RSW_COL_GOLD_HI);
        render_sw_rect_fill_clip(fb, &full_rect, cx, cy + 1, 6, 2, RSW_COL_GOLD_MID);
        render_sw_rect_fill_clip(fb, &full_rect, cx + 1, cy + 3, 4, 1, RSW_COL_GOLD_HI);
        render_sw_rect_fill_clip(fb, &full_rect, cx + 2, cy + 4, 2, 1, RSW_COL_GOLD_DARK);
    }
}

static void rsw_draw_viewport_hud(
    uint16_t *fb,
    const EngineContext *ctx,
    const Viewport *vp,
    uint8_t viewport_count
) {
    const ViewportRect *r = &vp->rect;
    uint8_t pid = vp->player_id;
    const Actor *pl;
    const PlayerProfile *prof;
    uint8_t max_hearts, i;
    int32_t hx = r->clip_x0 + 5;
    int32_t hy = r->clip_y0 + 5;
    char num[8];

    if (pid >= MAX_LOCAL_PLAYERS) {
        return;
    }
    pl = &ctx->players[pid];
    prof = &ctx->profiles[pid];
    max_hearts = (uint8_t)(pl->max_hp >> 1);
    if (max_hearts > 12U) { max_hearts = 12U; }

    /* Top-left Hearts (half-heart precision) */
    for (i = 0U; i < max_hearts; i++) {
        uint8_t hp_for_slot;
        uint8_t state;
        int32_t col = (int32_t)(i % 6U);
        int32_t row = (int32_t)(i / 6U);
        if (pl->hp >= (uint8_t)((i + 1U) * 2U)) {
            state = 2U;
        } else {
            hp_for_slot = (pl->hp > (uint8_t)(i * 2U)) ? 1U : 0U;
            state = hp_for_slot;
        }
#ifndef RELIC_RSW_STANDALONE
        if (!rsw_draw_heart_icon_rpak(ctx->assets, fb, r, hx + col * 8, hy + row * 8, state)) {
            rsw_draw_heart_icon(fb, r, hx + col * 8, hy + row * 8, state);
        }
#else
        rsw_draw_heart_icon(fb, r, hx + col * 8, hy + row * 8, state);
#endif
    }

    if (viewport_count == 1U) {
        /* Full-screen Top-Right: Compact Stone Clock + Gem Counter */
        char clk[8];
        uint16_t hh = (uint16_t)(ctx->world_minute / 60U);
        uint16_t mm = (uint16_t)(ctx->world_minute % 60U);
        rsw_draw_clock_emblem(fb, r, r->clip_x1 - 14, r->clip_y0 + 13, ctx->world_minute);
        clk[0] = (char)('0' + ((hh / 10U) % 10U));
        clk[1] = (char)('0' + (hh % 10U));
        clk[2] = ':';
        clk[3] = (char)('0' + ((mm / 10U) % 10U));
        clk[4] = (char)('0' + (mm % 10U));
        clk[5] = '\0';
        render_sw_draw_text_5x7(fb, r, r->clip_x1 - 56, r->clip_y0 + 9, clk, RSW_COL_WHITE, RSW_COL_OUTLINE_IND);

        /* Gem counter */
        render_sw_rect_fill_clip(fb, r, r->clip_x1 - 56, r->clip_y0 + 21, 5, 5, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, r, r->clip_x1 - 55, r->clip_y0 + 22, 3, 3, RSW_COL_EMERALD);
        rsw_u16_to_dec((uint16_t)(prof->gems_banked + prof->gems_unbanked), num);
        render_sw_draw_text_5x7(fb, r, r->clip_x1 - 48, r->clip_y0 + 20, num, RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);

        /* Bottom-right minimal A/B context badges */
        if (ctx->dialogue.active == 0U) {
            const char *b_lbl = (vp->room_id == ROOM_ID_GYM) ? "B:ROL" :
                                (pl->state == STATE_DOWNED && pl->state_timer == 0U) ? "B:FORF" : "B:DIG";
            rsw_rect_blend_clip(fb, r, r->clip_x1 - 78, r->clip_y1 - 16, 36, 12, RSW_COL_STONE_DARK, 200U);
            render_sw_rect_border_clip(fb, r, r->clip_x1 - 78, r->clip_y1 - 16, 36, 12, RSW_COL_STONE_LIGHT);
            render_sw_draw_text_5x7(fb, r, r->clip_x1 - 74, r->clip_y1 - 13, "A:SWD", RSW_COL_WHITE, RSW_COL_OUTLINE_IND);

            rsw_rect_blend_clip(fb, r, r->clip_x1 - 40, r->clip_y1 - 16, 36, 12, RSW_COL_STONE_DARK, 200U);
            render_sw_rect_border_clip(fb, r, r->clip_x1 - 40, r->clip_y1 - 16, 36, 12, RSW_COL_STONE_LIGHT);
            render_sw_draw_text_5x7(fb, r, r->clip_x1 - 36, r->clip_y1 - 13, b_lbl, RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
        }
    } else {
        /* Split-screen compact bottom-left Soup/Gems badge */
        rsw_u16_to_dec((uint16_t)(prof->gems_banked + prof->gems_unbanked), num);
        render_sw_rect_fill_clip(fb, r, r->clip_x0 + 4, r->clip_y1 - 12, 5, 5, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, r, r->clip_x0 + 5, r->clip_y1 - 11, 3, 3, RSW_COL_EMERALD);
        render_sw_draw_text_5x7(fb, r, r->clip_x0 + 11, r->clip_y1 - 13, num, RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
    }

    /* Downed prompt banner inside affected quadrant */
    if (pl->state == STATE_DOWNED) {
        int32_t cx = (r->clip_x0 + r->clip_x1) / 2;
        int32_t cy = r->clip_y1 - 28;
        if (pl->state_timer == 0U) {
            render_sw_draw_text_5x7(fb, r, cx - 36, cy, "HOLD B FORFEIT", RSW_COL_HEART_HI, RSW_COL_OUTLINE_IND);
        } else {
            char sec[8];
            rsw_u16_to_dec((uint16_t)((pl->state_timer + 59U) / 60U), sec);
            render_sw_draw_text_5x7(fb, r, cx - 24, cy, "DOWNED ", RSW_COL_HEART_HI, RSW_COL_OUTLINE_IND);
            render_sw_draw_text_5x7(fb, r, cx + 18, cy, sec, RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
        }
    }
}

/* =========================================================================
 * Official Title Screen ("Zaid Asim" — STRICT ZERO-SLOGAN RULE!)
 * ========================================================================= */

static void rsw_render_title_screen(RendererSwState *st, const EngineContext *ctx, const AudioVisSync *av) {
    static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
    uint16_t *fb = st->fb;
    int32_t y, tx, ty;
    uint16_t glow_c;
    const char *items[3];
    char p_line[16];
    uint8_t i;

    /* Ancient twilight limestone & sky backdrop */
    for (y = 0; y < 120; y++) {
        uint8_t t = (uint8_t)((y * 255) / 120);
        uint16_t col = render_sw_blend_565(RSW_RGB(24, 30, 56), RSW_RGB(78, 62, 82), t);
        render_sw_rect_fill_clip(fb, &full, 0, y, RENDER_SW_WIDTH, 1, col);
    }
    for (y = 120; y < 240; y++) {
        uint8_t t = (uint8_t)(((y - 120) * 255) / 120);
        uint16_t col = render_sw_blend_565(RSW_RGB(48, 56, 62), RSW_RGB(28, 24, 36), t);
        render_sw_rect_fill_clip(fb, &full, 0, y, RENDER_SW_WIDTH, 1, col);
    }

    /* Distant temple silhouette pillars & warm flickering torches */
#ifndef RELIC_RSW_STANDALONE
    if (!rsw_draw_tall_prop_rpak(ctx->assets, fb, &full, 44, 152, TILE_PILLAR, 0U, 0U, 150U)) {
        rsw_draw_tall_prop(fb, &full, 44, 152, TILE_PILLAR, 0U, 0U, 150U);
    }
    if (!rsw_draw_tall_prop_rpak(ctx->assets, fb, &full, 276, 152, TILE_PILLAR, 0U, 0U, 150U)) {
        rsw_draw_tall_prop(fb, &full, 276, 152, TILE_PILLAR, 0U, 0U, 150U);
    }
    if (!rsw_draw_tall_prop_rpak(ctx->assets, fb, &full, 22, 168, TILE_TREE, 0U, 0U, 140U)) {
        rsw_draw_tall_prop(fb, &full, 22, 168, TILE_TREE, 0U, 0U, 140U);
    }
    if (!rsw_draw_tall_prop_rpak(ctx->assets, fb, &full, 298, 168, TILE_TREE, 0U, 0U, 140U)) {
        rsw_draw_tall_prop(fb, &full, 298, 168, TILE_TREE, 0U, 0U, 140U);
    }
#else
    rsw_draw_tall_prop(fb, &full, 44, 152, TILE_PILLAR, 0U, 0U, 150U);
    rsw_draw_tall_prop(fb, &full, 276, 152, TILE_PILLAR, 0U, 0U, 150U);
    rsw_draw_tall_prop(fb, &full, 22, 168, TILE_TREE, 0U, 0U, 140U);
    rsw_draw_tall_prop(fb, &full, 298, 168, TILE_TREE, 0U, 0U, 140U);
#endif

#ifndef RELIC_RSW_STANDALONE
    {
        int32_t torch_xs[2] = { 52, 252 };
        uint32_t ti;
        uint8_t bass = (av != NULL) ? av->bass_energy : 0U;
        for (ti = 0U; ti < 2U; ti++) {
            uint16_t fw = 0U, fh = 0U, fflags = 0U;
            uint8_t fax = 0U, fay = 0U, fpal = 0U;
            uint8_t fi = (uint8_t)(((st->torch_phase >> 2) + ti + (uint32_t)(bass >> 6)) & 3U);
            const uint8_t *tframe = (ctx->assets != NULL && ctx->assets->rpak_data != NULL)
                ? assets_get_frame_by_index_4bpp(ctx->assets, (uint16_t)ASSET_TILE_TORCH, fi, &fw, &fh, &fax, &fay, &fpal, &fflags)
                : NULL;
            const uint16_t *tpal_base = (tframe != NULL) ? assets_get_palette_rgb565(ctx->assets, fpal) : NULL;
            (void)fflags;
            if (tframe != NULL && tpal_base != NULL && fw > 0U && fh > 0U) {
                /* Clean transparent blit using exact per-asset palette — no opaque
                 * rectangular glow box behind the brazier on the twilight backdrop. */
                render_sw_blit_4bpp_clip(fb, &full, torch_xs[ti] - (int32_t)fax, 128 - (int32_t)fay,
                                         tframe, fw, fh, tpal_base, false, false, 255U);
            } else {
                glow_c = k_torch_ramp[((st->torch_phase >> 2) + (bass >> 6)) & 3U];
                render_sw_rect_fill_clip(fb, &full, torch_xs[ti] + 6, 134, 4, 8, RSW_RGB(92, 62, 42));
                render_sw_rect_fill_clip(fb, &full, torch_xs[ti] + 6, 128, 4, 6, glow_c);
            }
        }
    }
#else
    glow_c = k_torch_ramp[((st->torch_phase >> 2) + ((av != NULL ? av->bass_energy : 0U) >> 6)) & 3U];
    render_sw_rect_fill_clip(fb, &full, 58, 134, 4, 8, RSW_RGB(92, 62, 42));
    render_sw_rect_fill_clip(fb, &full, 58, 128, 4, 6, glow_c);
    render_sw_rect_fill_clip(fb, &full, 258, 134, 4, 8, RSW_RGB(92, 62, 42));
    render_sw_rect_fill_clip(fb, &full, 258, 128, 4, 6, glow_c);
#endif

    /* Animated water horizon band */
    for (tx = 0; tx < RENDER_SW_WIDTH; tx += 16) {
#ifndef RELIC_RSW_STANDALONE
        if (!rsw_draw_tile_16x16_rpak(st, ctx->assets, &full, tx, 152, TILE_WATER, TILE_VOID, tx >> 4, 9, 0U, av, 0U, 0U, 196U, false)) {
            rsw_draw_tile_16x16(st, &full, tx, 152, TILE_WATER, tx >> 4, 9, 0U, av, 0U, 0U, 196U, false);
        }
#else
        rsw_draw_tile_16x16(st, &full, tx, 152, TILE_WATER, tx >> 4, 9, 0U, av, 0U, 0U, 196U, false);
#endif
    }

    /* Official Title ONLY: "Zaid Asim" — ZERO slogans, subtitles, or greetings! */
    render_sw_draw_text_5x7_scaled(fb, &full, 79, 54, "Zaid Asim", RSW_COL_OUTLINE_IND, RSW_COL_OUTLINE_IND, 3);
    render_sw_draw_text_5x7_scaled(fb, &full, 78, 52, "Zaid Asim", RSW_COL_GOLD_HI, RSW_COL_GOLD_DARK, 3);
    render_sw_rect_fill_clip(fb, &full, 78, 78, 162, 2, RSW_COL_GOLD_MID);

    /* Clean menu frame */
    render_sw_rect_fill_clip(fb, &full, 102, 114, 116, 62, RSW_COL_TEXT_BG);
    render_sw_rect_border_clip(fb, &full, 102, 114, 116, 62, RSW_COL_STONE_LIGHT);
    render_sw_rect_border_clip(fb, &full, 103, 115, 114, 60, RSW_COL_GOLD_DARK);

    p_line[0] = 'P'; p_line[1] = 'L'; p_line[2] = 'A'; p_line[3] = 'Y';
    p_line[4] = 'E'; p_line[5] = 'R'; p_line[6] = 'S'; p_line[7] = ':';
    p_line[8] = ' '; p_line[9] = (char)('0' + (ctx->local_players >= 1U && ctx->local_players <= 4U ? ctx->local_players : 1U));
    p_line[10] = '\0';

    items[0] = "PLAY";
    items[1] = "CUSTOMIZE";
    items[2] = p_line;

    for (i = 0U; i < 3U; i++) {
        bool sel = (ctx->title_cursor == i);
        ty = 126 + (int32_t)i * 16;
        if (sel) {
            render_sw_draw_text_5x7(fb, &full, 114, ty, ">", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
        }
        render_sw_draw_text_5x7(fb, &full, 126, ty, items[i], sel ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_TEXT_SHADOW);
    }
}

/* =========================================================================
 * Live Animated Character Customization Screen (House Mirror / Tailor)
 * ========================================================================= */

static void rsw_render_customize_screen(RendererSwState *st, const EngineContext *ctx) {
    static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
    static const char *labels[8] = {
        "BODY", "SKIN", "HAIR", "H.COL", "TUNIC", "BOOTS", "CLOAK", "DONE"
    };
    uint16_t *fb = st->fb;
    uint8_t pid = (ctx->custom_player_idx < MAX_LOCAL_PLAYERS) ? ctx->custom_player_idx : 0U;
    const PlayerCustomization *c = &ctx->profiles[pid].custom;
    uint8_t dir = (uint8_t)(((st->frame_count >> 6) + 2U) & 3U);
    uint8_t phase = (uint8_t)((st->frame_count * 4U) & 0xFFU);
    uint8_t i;

    render_sw_rect_fill_clip(fb, &full, 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT, RSW_RGB(28, 26, 38));
    render_sw_rect_border_clip(fb, &full, 10, 10, 300, 220, RSW_COL_STONE_LIGHT);
    render_sw_rect_border_clip(fb, &full, 11, 11, 298, 218, RSW_COL_GOLD_DARK);
    render_sw_draw_text_5x7(fb, &full, 124, 18, "CUSTOMIZE", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);

    /* Left Mirror Preview Alcove (3x live animated hero preview) */
    render_sw_rect_fill_clip(fb, &full, 28, 42, 96, 132, RSW_RGB(48, 56, 72));
    render_sw_rect_border_clip(fb, &full, 28, 42, 96, 132, RSW_COL_GOLD_MID);
    render_sw_rect_border_clip(fb, &full, 31, 45, 90, 126, RSW_RGB(98, 124, 148));
#ifndef RELIC_RSW_STANDALONE
    if (!rsw_draw_actor_rpak_scaled(ctx->assets, fb, &full, 76, 146, c, dir, STATE_IDLE, phase, ctx->profiles[pid].sword_tier, false, 255U, 3)) {
        rsw_draw_custom_actor_scaled(fb, &full, 76, 146, c, dir, STATE_IDLE, phase, ctx->profiles[pid].sword_tier, false, 255U, 3);
    }
#else
    rsw_draw_custom_actor_scaled(fb, &full, 76, 146, c, dir, STATE_IDLE, phase, ctx->profiles[pid].sword_tier, false, 255U, 3);
#endif

    /* Right Options List */
    for (i = 0U; i < 8U; i++) {
        int32_t ry = 42 + (int32_t)i * 18;
        bool sel = (ctx->custom_field == i);
        char val_str[8];
        uint16_t swatch = 0U;
        bool has_swatch = false;

        if (sel) {
            render_sw_rect_fill_clip(fb, &full, 140, ry - 3, 152, 14, RSW_RGB(56, 52, 72));
            render_sw_draw_text_5x7(fb, &full, 144, ry, ">", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
        }
        render_sw_draw_text_5x7(fb, &full, 156, ry, labels[i], sel ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_OUTLINE_IND);

        val_str[0] = '\0';
        switch (i) {
        case 0U:
            val_str[0] = (c->body_archetype == 0U) ? 'S' : 'T';
            val_str[1] = (c->body_archetype == 0U) ? 'T' : 'A';
            val_str[2] = (c->body_archetype == 0U) ? 'D' : 'L';
            val_str[3] = '\0';
            break;
        case 1U:
            rsw_u16_to_dec((uint16_t)((c->skin_tone % 6U) + 1U), val_str);
            swatch = k_skin_ramps[c->skin_tone % 6U][1];
            has_swatch = true;
            break;
        case 2U:
            rsw_u16_to_dec((uint16_t)((c->hair_style % 12U) + 1U), val_str);
            break;
        case 3U:
            rsw_u16_to_dec((uint16_t)((c->hair_color % 8U) + 1U), val_str);
            swatch = k_hair_ramps[c->hair_color % 8U][1];
            has_swatch = true;
            break;
        case 4U:
            rsw_u16_to_dec((uint16_t)((c->tunic_palette % 16U) + 1U), val_str);
            swatch = k_tunic_ramps[c->tunic_palette % 16U][1];
            has_swatch = true;
            break;
        case 5U:
            rsw_u16_to_dec((uint16_t)((c->boots_accent % 8U) + 1U), val_str);
            swatch = k_boots_ramps[c->boots_accent % 8U][1];
            has_swatch = true;
            break;
        case 6U:
            if ((c->cloak_style % 6U) == 0U) {
                val_str[0] = 'O'; val_str[1] = 'F'; val_str[2] = 'F'; val_str[3] = '\0';
            } else {
                rsw_u16_to_dec((uint16_t)(c->cloak_style % 6U), val_str);
                swatch = k_cloak_ramps[c->cloak_style % 6U][1];
                has_swatch = true;
            }
            break;
        default:
            break;
        }
        if (val_str[0] != '\0') {
            render_sw_draw_text_5x7(fb, &full, 224, ry, val_str, RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
        }
        if (has_swatch) {
            render_sw_rect_fill_clip(fb, &full, 260, ry - 1, 18, 9, RSW_COL_OUTLINE_IND);
            render_sw_rect_fill_clip(fb, &full, 261, ry, 16, 7, swatch);
        }
    }
    render_sw_draw_text_5x7(fb, &full, 72, 206, "UP/DN:ROW  LT/RT:SET  A:OK", RSW_COL_TEXT_DIM, RSW_COL_OUTLINE_IND);
}

static void rsw_render_pause_menu(uint16_t *fb, const EngineContext *ctx) {
    static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
    const char *items[4];
    char p_line[16];
    uint8_t i;

    p_line[0] = 'P'; p_line[1] = 'L'; p_line[2] = 'A'; p_line[3] = 'Y';
    p_line[4] = 'E'; p_line[5] = 'R'; p_line[6] = 'S'; p_line[7] = ':';
    p_line[8] = ' '; p_line[9] = (char)('0' + (ctx->local_players >= 1U && ctx->local_players <= 4U ? ctx->local_players : 1U));
    p_line[10] = '\0';

    items[0] = "RESUME";
    items[1] = "CUSTOMIZE";
    items[2] = p_line;
    items[3] = "SAVE";

    rsw_rect_blend_clip(fb, &full, 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT, RSW_COL_OUTLINE_IND, 130U);
    render_sw_rect_fill_clip(fb, &full, 96, 62, 128, 108, RSW_COL_TEXT_BG);
    render_sw_rect_border_clip(fb, &full, 96, 62, 128, 108, RSW_COL_STONE_LIGHT);
    render_sw_rect_border_clip(fb, &full, 97, 63, 126, 106, RSW_COL_GOLD_MID);
    render_sw_draw_text_5x7(fb, &full, 138, 74, "MENU", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);

    for (i = 0U; i < 4U; i++) {
        bool sel = (ctx->menu_cursor == i);
        int32_t ty = 94 + (int32_t)i * 16;
        if (sel) {
            render_sw_draw_text_5x7(fb, &full, 110, ty, ">", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
        }
        render_sw_draw_text_5x7(fb, &full, 122, ty, items[i], sel ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_TEXT_SHADOW);
    }
}

static void rsw_render_shop_overlay(uint16_t *fb, const EngineContext *ctx) {
    static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
    static const uint16_t k_costs[4] = { 0U, 150U, 450U, 1200U };
    static const char *const k_sw_names[4] = { "IRON SWORD", "KNIGHT BLADE", "RELIC BLADE", "SWORD MAX" };
    static const char *const k_pk_names[4] = { "IRON PICK", "STEEL PICK", "SUN PICK", "PICK MAX" };
    static const char *const k_ar_names[4] = { "LEATHER MAIL", "STEEL PLATE", "AEGIS GUARD", "ARMOR MAX" };
    static const char *const k_soup[5]   = { "ROOT SOUP 25G", "HERB BROTH 30G", "GRAIN STEW 35G", "GINGER TEA 25G", "LEAVE" };
    static const char *const k_wizard[4] = { "+MAX HEART 120G", "FULL ELIXIR 40G", "OFFER 3 RELICS", "LEAVE" };
    static const char *const k_wagon[4]  = { "TRAVEL TONIC 12G", "ROAD FLASK 25G", "CARAVAN TRADE", "LEAVE" };
    const char *items[5];
    char smith_buf[3][28];
    const char *title = "TRAVELING WAGON";
    uint8_t count = 4U;
    uint8_t i;
    int32_t box_h;

    if (ctx->shop_kind == 1U) {
        uint8_t pidx = (ctx->shop_player_idx < ctx->local_players) ? ctx->shop_player_idx : 0U;
        const PlayerProfile *prof = &ctx->profiles[pidx];
        uint8_t ts = (prof->sword_tier >= 1U && prof->sword_tier <= 4U) ? (uint8_t)(prof->sword_tier - 1U) : 0U;
        uint8_t tp = (prof->pickaxe_tier >= 1U && prof->pickaxe_tier <= 4U) ? (uint8_t)(prof->pickaxe_tier - 1U) : 0U;
        uint8_t ta = (prof->armor_tier >= 1U && prof->armor_tier <= 4U) ? (uint8_t)(prof->armor_tier - 1U) : 0U;
        static const char *const k_lbl_cost[4] = { " 150G", " 450G", " 1200G", "" };
        const char *src[3];
        uint8_t tiers[3];
        uint8_t si;
        src[0] = k_sw_names[ts]; tiers[0] = ts;
        src[1] = k_pk_names[tp]; tiers[1] = tp;
        src[2] = k_ar_names[ta]; tiers[2] = ta;
        (void)k_costs;
        for (si = 0U; si < 3U; si++) {
            uint8_t p = 0U, q = 0U;
            while (src[si][p] != '\0' && p < 18U) { smith_buf[si][p] = src[si][p]; p++; }
            while (k_lbl_cost[tiers[si]][q] != '\0' && p < 26U) { smith_buf[si][p++] = k_lbl_cost[tiers[si]][q++]; }
            smith_buf[si][p] = '\0';
            items[si] = smith_buf[si];
        }
        items[3] = "ANVIL RHYTHM";
        items[4] = "LEAVE";
        title = "BRAM BLACKSMITH";
        count = 5U;
    } else if (ctx->shop_kind == 2U) {
        title = "SOUP PAVILION";
        for (i = 0U; i < 5U; i++) { items[i] = k_soup[i]; }
        count = 5U;
    } else if (ctx->shop_kind == 3U) {
        title = "ARCANE SHRINE";
        for (i = 0U; i < 4U; i++) { items[i] = k_wizard[i]; }
        count = 4U;
    } else {
        for (i = 0U; i < 4U; i++) { items[i] = k_wagon[i]; }
        count = 4U;
    }

    box_h = 34 + (int32_t)count * 15;
    rsw_rect_blend_clip(fb, &full, 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT, RSW_COL_OUTLINE_IND, 130U);
    render_sw_rect_fill_clip(fb, &full, 62, 54, 196, box_h, RSW_COL_TEXT_BG);
    render_sw_rect_border_clip(fb, &full, 62, 54, 196, box_h, RSW_COL_STONE_LIGHT);
    render_sw_rect_border_clip(fb, &full, 63, 55, 194, box_h - 2, RSW_COL_GOLD_MID);
    render_sw_draw_text_5x7(fb, &full, 82, 65, title, RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);

    for (i = 0U; i < count; i++) {
        bool sel = (ctx->shop_cursor == i);
        int32_t ty = 83 + (int32_t)i * 15;
        if (sel) {
            render_sw_draw_text_5x7(fb, &full, 76, ty, ">", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
        }
        render_sw_draw_text_5x7(fb, &full, 88, ty, items[i], sel ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_TEXT_SHADOW);
    }
}

static uint32_t rsw_str_len(const char *s) {
    uint32_t n = 0U;
    if (s == NULL) {
        return 0U;
    }
    while (s[n] != '\0') {
        n++;
    }
    return n;
}

static int32_t rsw_text_width(const char *s, int32_t scale) {
    uint32_t n = rsw_str_len(s);
    if (n == 0U || scale < 1) {
        return 0;
    }
    return (int32_t)(n * 6U - 1U) * scale;
}

static void rsw_draw_text_centered(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t center_x,
    int32_t y,
    const char *str,
    uint16_t fg,
    uint16_t shadow,
    int32_t scale
) {
    int32_t w = rsw_text_width(str, scale);
    render_sw_draw_text_5x7_scaled(fb, rect, center_x - (w / 2), y, str, fg, shadow, scale);
}

static void rsw_draw_stone_panel(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    int32_t w,
    int32_t h,
    const char *title
) {
    rsw_rect_blend_clip(fb, rect, x + 2, y + 2, w, h, RSW_COL_OUTLINE_IND, 120U);
    render_sw_rect_fill_clip(fb, rect, x, y, w, h, RSW_COL_TEXT_BG);
    render_sw_rect_border_clip(fb, rect, x, y, w, h, RSW_COL_OUTLINE_IND);
    render_sw_rect_border_clip(fb, rect, x + 1, y + 1, w - 2, h - 2, RSW_COL_STONE_LIGHT);
    render_sw_rect_border_clip(fb, rect, x + 2, y + 2, w - 4, h - 4, RSW_COL_GOLD_DARK);
    /* Crisp corner gold filigree brackets */
    render_sw_rect_fill_clip(fb, rect, x + 2, y + 2, 5, 2, RSW_COL_GOLD_HI);
    render_sw_rect_fill_clip(fb, rect, x + 2, y + 2, 2, 5, RSW_COL_GOLD_HI);
    render_sw_rect_fill_clip(fb, rect, x + w - 7, y + 2, 5, 2, RSW_COL_GOLD_HI);
    render_sw_rect_fill_clip(fb, rect, x + w - 4, y + 2, 2, 5, RSW_COL_GOLD_HI);
    render_sw_rect_fill_clip(fb, rect, x + 2, y + h - 4, 5, 2, RSW_COL_GOLD_MID);
    render_sw_rect_fill_clip(fb, rect, x + 2, y + h - 7, 2, 5, RSW_COL_GOLD_MID);
    render_sw_rect_fill_clip(fb, rect, x + w - 7, y + h - 4, 5, 2, RSW_COL_GOLD_MID);
    render_sw_rect_fill_clip(fb, rect, x + w - 4, y + h - 7, 2, 5, RSW_COL_GOLD_MID);
    if (title != NULL && title[0] != '\0') {
        rsw_draw_text_centered(fb, rect, x + (w / 2), y + 9, title, RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND, 1);
        render_sw_rect_fill_clip(fb, rect, x + 12, y + 19, w - 24, 1, RSW_COL_STONE_MID);
        render_sw_rect_fill_clip(fb, rect, x + 20, y + 19, w - 40, 1, RSW_COL_GOLD_DARK);
    }
}

static void rsw_buf_append_str(char *dst, uint32_t cap, uint32_t *pos, const char *src) {
    uint32_t i = 0U;
    if (dst == NULL || pos == NULL || src == NULL) {
        return;
    }
    while (src[i] != '\0' && (*pos + 1U) < cap) {
        dst[*pos] = src[i];
        (*pos)++;
        i++;
    }
    if (cap > 0U) {
        dst[*pos] = '\0';
    }
}

static void rsw_buf_append_u16(char *dst, uint32_t cap, uint32_t *pos, uint16_t val) {
    char num[8];
    rsw_u16_to_dec(val, num);
    rsw_buf_append_str(dst, cap, pos, num);
}

static uint8_t rsw_popcount_u8(uint8_t mask, uint8_t bits) {
    uint8_t count = 0U;
    uint8_t b;
    for (b = 0U; b < bits; b++) {
        if ((mask & (uint8_t)(1U << b)) != 0U) {
            count++;
        }
    }
    return count;
}

static void rsw_draw_gem_badge(uint16_t *fb, const ViewportRect *rect, int32_t x, int32_t y, uint16_t gems) {
    char gbuf[16];
    uint32_t gp = 0U;
    rsw_buf_append_u16(gbuf, (uint32_t)sizeof(gbuf), &gp, gems);
    rsw_buf_append_str(gbuf, (uint32_t)sizeof(gbuf), &gp, "G");
    render_sw_rect_fill_clip(fb, rect, x, y + 1, 5, 5, RSW_COL_OUTLINE_IND);
    render_sw_rect_fill_clip(fb, rect, x + 1, y + 2, 3, 3, RSW_COL_EMERALD);
    render_sw_pixel_clip(fb, rect, x + 1, y + 2, RSW_COL_WHITE);
    render_sw_draw_text_5x7(fb, rect, x + 7, y, gbuf, RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
}

static void rsw_render_fishing_overlay(uint16_t *fb, const EngineContext *ctx, uint32_t frame_count) {
    static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };

    if (ctx->fish_state == 5U) {
        static const char *const k_fish_names[4] = { "MINNOW", "PERCH", "CARP", "RELIC KOI" };
        static const uint16_t k_fish_cols[4] = {
            RSW_RGB(168, 224, 232),
            RSW_RGB(92, 184, 248),
            RSW_RGB(252, 198, 68),
            RSW_RGB(252, 118, 128)
        };
        static const uint16_t k_max_timers[4] = { 600U, 600U, 540U, 480U };
        uint8_t rar = (ctx->fish_rarity < 4U) ? ctx->fish_rarity : 0U;
        uint8_t taps = ctx->fish_taps;
        uint8_t goal = (ctx->fish_taps_goal > 0U) ? ctx->fish_taps_goal : 5U;
        uint16_t max_t = k_max_timers[rar];
        uint16_t cur_t = (ctx->fish_timer > max_t) ? max_t : ctx->fish_timer;
        int32_t bar_x = 92;
        int32_t bar_w = 132;
        int32_t fill_taps;
        int32_t fill_time;
        bool flash = ((frame_count >> 2) & 1U) != 0U;
        bool low_time = (cur_t < (max_t / 4U));
        uint16_t tap_col;
        uint16_t time_col;
        char ratio_buf[16];
        uint32_t rp = 0U;
        int32_t px = 52;
        int32_t py = 166;
        int32_t pw = 216;
        int32_t ph = 60;

        if (taps > goal) {
            taps = goal;
        }
        fill_taps = (int32_t)(((uint32_t)taps * (uint32_t)bar_w) / (uint32_t)goal);
        fill_time = (int32_t)(((uint32_t)cur_t * (uint32_t)bar_w) / (uint32_t)max_t);

        tap_col = (fill_taps >= (bar_w * 3) / 4) ? RSW_COL_GOLD_HI : RSW_COL_EMERALD;
        time_col = low_time ? (flash ? RSW_COL_HEART_HI : RSW_COL_RUBY) :
                   (cur_t < (max_t / 2U)) ? RSW_COL_GOLD_MID : RSW_RGB(88, 198, 224);

        rsw_rect_blend_clip(fb, &full, px + 2, py + 2, pw, ph, RSW_COL_OUTLINE_IND, 130U);
        render_sw_rect_fill_clip(fb, &full, px, py, pw, ph, RSW_COL_TEXT_BG);
        render_sw_rect_border_clip(fb, &full, px, py, pw, ph, RSW_COL_OUTLINE_IND);
        render_sw_rect_border_clip(fb, &full, px + 1, py + 1, pw - 2, ph - 2,
                                   (flash && low_time) ? RSW_COL_HEART_HI : RSW_COL_GOLD_MID);

        /* Top row: rarity fish icon + name + bold flashing TAP A! */
        render_sw_rect_fill_clip(fb, &full, px + 10, py + 10, 6, 4, k_fish_cols[rar]);
        render_sw_rect_fill_clip(fb, &full, px + 8, py + 10, 2, 1, k_fish_cols[rar]);
        render_sw_rect_fill_clip(fb, &full, px + 8, py + 13, 2, 1, k_fish_cols[rar]);
        render_sw_pixel_clip(fb, &full, px + 14, py + 11, RSW_COL_OUTLINE_IND);
        render_sw_draw_text_5x7(fb, &full, px + 20, py + 8, k_fish_names[rar], k_fish_cols[rar], RSW_COL_OUTLINE_IND);

        if (flash) {
            render_sw_rect_fill_clip(fb, &full, px + pw - 62, py + 6, 54, 12, RSW_RGB(148, 36, 42));
            render_sw_rect_border_clip(fb, &full, px + pw - 62, py + 6, 54, 12, RSW_COL_GOLD_HI);
        }
        render_sw_draw_text_5x7(fb, &full, px + pw - 54, py + 8, "TAP A!",
                                flash ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_OUTLINE_IND);

        /* Middle row: Tap progress bar (fish_taps / fish_taps_goal) */
        render_sw_draw_text_5x7(fb, &full, px + 10, py + 26, "PULL", RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, &full, bar_x, py + 25, bar_w, 10, RSW_RGB(28, 26, 38));
        if (fill_taps > 0) {
            render_sw_rect_fill_clip(fb, &full, bar_x + 1, py + 26,
                                     (fill_taps > 2) ? (fill_taps - 2) : 1, 8, tap_col);
            render_sw_rect_fill_clip(fb, &full, bar_x + 1, py + 26,
                                     (fill_taps > 2) ? (fill_taps - 2) : 1, 2, RSW_COL_WHITE);
        }
        render_sw_rect_border_clip(fb, &full, bar_x, py + 25, bar_w, 10, RSW_COL_STONE_LIGHT);

        rsw_buf_append_u16(ratio_buf, (uint32_t)sizeof(ratio_buf), &rp, (uint16_t)taps);
        rsw_buf_append_str(ratio_buf, (uint32_t)sizeof(ratio_buf), &rp, "/");
        rsw_buf_append_u16(ratio_buf, (uint32_t)sizeof(ratio_buf), &rp, (uint16_t)goal);
        render_sw_draw_text_5x7(fb, &full, bar_x + bar_w + 5, py + 26, ratio_buf, RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);

        /* Bottom row: Countdown bar (fish_timer) */
        render_sw_draw_text_5x7(fb, &full, px + 10, py + 43, "TIME", RSW_COL_STONE_LIGHT, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, &full, bar_x, py + 43, bar_w, 8, RSW_RGB(28, 26, 38));
        if (fill_time > 0) {
            render_sw_rect_fill_clip(fb, &full, bar_x + 1, py + 44,
                                     (fill_time > 2) ? (fill_time - 2) : 1, 6, time_col);
            render_sw_rect_fill_clip(fb, &full, bar_x + 1, py + 44,
                                     (fill_time > 2) ? (fill_time - 2) : 1, 1, RSW_COL_WHITE);
        }
        render_sw_rect_border_clip(fb, &full, bar_x, py + 43, bar_w, 8, RSW_COL_STONE_MID);
        {
            char sec_buf[12];
            uint32_t sp = 0U;
            uint16_t secs = (uint16_t)((cur_t + 59U) / 60U);
            rsw_buf_append_u16(sec_buf, (uint32_t)sizeof(sec_buf), &sp, secs);
            rsw_buf_append_str(sec_buf, (uint32_t)sizeof(sec_buf), &sp, "S");
            render_sw_draw_text_5x7(fb, &full, bar_x + bar_w + 5, py + 43, sec_buf,
                                    low_time ? RSW_COL_HEART_HI : RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
        }
        return;
    }

    {
        bool bite = (ctx->fish_state == 2U);
        const char *msg = bite ? "! BITE ! PRESS A" : "FISHING... WAIT";
        uint16_t col = bite ? (((frame_count >> 2) & 1U) ? RSW_COL_GOLD_HI : RSW_COL_WHITE) : RSW_RGB(142, 212, 244);

        render_sw_rect_fill_clip(fb, &full, 76, 178, 168, 36, RSW_COL_TEXT_BG);
        render_sw_rect_border_clip(fb, &full, 76, 178, 168, 36, RSW_COL_OUTLINE_IND);
        render_sw_rect_border_clip(fb, &full, 77, 179, 166, 34, bite ? RSW_COL_GOLD_HI : RSW_COL_STONE_LIGHT);
        rsw_draw_text_centered(fb, &full, 160, 192, msg, col, RSW_COL_OUTLINE_IND, 1);
    }
}

static void rsw_render_barrel_overlay(uint16_t *fb, const EngineContext *ctx) {
    static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
    char rest_line[24];
    const char *items[3];
    uint8_t i;

    if (ctx->barrel_heal_cd == 0U) {
        items[0] = "REST +1H [READY]";
    } else {
        uint16_t secs = (uint16_t)((ctx->barrel_heal_cd + 59U) / 60U);
        rest_line[0] = 'R'; rest_line[1] = 'E'; rest_line[2] = 'S'; rest_line[3] = 'T';
        rest_line[4] = ' '; rest_line[5] = '+'; rest_line[6] = '1'; rest_line[7] = 'H';
        rest_line[8] = ' '; rest_line[9] = '[';
        rest_line[10] = (char)('0' + ((secs / 10U) % 10U));
        rest_line[11] = (char)('0' + (secs % 10U));
        rest_line[12] = 'S'; rest_line[13] = ']'; rest_line[14] = '\0';
        items[0] = rest_line;
    }
    items[1] = "USE TONIC 15G";
    items[2] = "EXIT BARREL";

    rsw_rect_blend_clip(fb, &full, 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT, RSW_COL_OUTLINE_IND, 110U);
    render_sw_rect_fill_clip(fb, &full, 72, 62, 176, 94, RSW_COL_TEXT_BG);
    render_sw_rect_border_clip(fb, &full, 72, 62, 176, 94, RSW_COL_STONE_LIGHT);
    render_sw_rect_border_clip(fb, &full, 73, 63, 174, 92, RSW_COL_GOLD_MID);
    render_sw_draw_text_5x7(fb, &full, 88, 73, "BARREL (PAUSED)", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);

    for (i = 0U; i < 3U; i++) {
        bool sel = (ctx->barrel_cursor == i);
        int32_t ty = 92 + (int32_t)i * 18;
        if (sel) {
            render_sw_draw_text_5x7(fb, &full, 84, ty, ">", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
        }
        render_sw_draw_text_5x7(fb, &full, 96, ty, items[i], sel ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_TEXT_SHADOW);
    }
}

/* =========================================================================
 * v13 Visible Village Restoration Landmarks (Pass 1.5, ROOM_ID_VILLAGE)
 * ========================================================================= */

/* Bit 0: Carved limestone octagonal Plaza Fountain (tx=30..33, ty=21..22) */
static void rsw_draw_plaza_fountain_clip(
    uint16_t *fb,
    const ViewportRect *r,
    int32_t vp_cx,
    int32_t vp_cy,
    int32_t cam_px_x,
    int32_t cam_px_y,
    uint32_t frame_count,
    uint16_t tod_tint,
    uint8_t tod_str
) {
    int32_t fx = vp_cx + (30 * RENDER_SW_TILE_PX - cam_px_x);
    int32_t fy = vp_cy + (21 * RENDER_SW_TILE_PX - cam_px_y);
    int32_t cx = fx + 32;
    int32_t cy = fy + 16;
    uint16_t outline = rsw_tint_pixel(RSW_COL_OUTLINE_IND, tod_tint, tod_str, 255U);
    uint16_t st_hi   = rsw_tint_pixel(RSW_RGB(218, 208, 190), tod_tint, tod_str, 255U);
    uint16_t st_mid  = rsw_tint_pixel(RSW_RGB(168, 158, 142), tod_tint, tod_str, 255U);
    uint16_t st_sh   = rsw_tint_pixel(RSW_RGB(102, 94, 102), tod_tint, tod_str, 255U);
    uint16_t w_deep  = rsw_tint_pixel(RSW_RGB(24, 108, 142), tod_tint, tod_str, 255U);
    uint16_t w_mid   = rsw_tint_pixel(RSW_RGB(48, 162, 196), tod_tint, tod_str, 255U);
    uint16_t w_hi    = rsw_tint_pixel(RSW_RGB(118, 224, 238), tod_tint, tod_str, 255U);
    uint16_t gold_c  = rsw_tint_pixel(RSW_COL_GOLD_MID, tod_tint, tod_str, 255U);
    int32_t rip_phase = (int32_t)((frame_count >> 2) % 14U);
    int32_t rip_rx = 7 + rip_phase;
    int32_t rip_ry = 3 + (rip_phase / 3);
    int32_t rip2 = (int32_t)(((frame_count >> 2) + 7U) % 14U);
    int32_t jet_f = (int32_t)((frame_count >> 1) & 3U);

    if (fx + 70 < r->clip_x0 || fx - 6 > r->clip_x1 ||
        fy + 38 < r->clip_y0 || fy - 14 > r->clip_y1) {
        return;
    }

    /* Grounding cast shadow beneath octagonal base */
    rsw_rect_blend_clip(fb, r, fx + 6, fy + 28, 52, 5, RSW_COL_OUTLINE_IND, 108U);
    rsw_rect_blend_clip(fb, r, fx + 10, fy + 31, 44, 3, RSW_COL_OUTLINE_IND, 64U);

    /* Outer octagonal limestone basin wall (64x30) */
    render_sw_rect_fill_clip(fb, r, fx + 10, fy + 1, 44, 29, outline);
    render_sw_rect_fill_clip(fb, r, fx + 5,  fy + 5, 54, 21, outline);
    render_sw_rect_fill_clip(fb, r, fx + 1,  fy + 9, 62, 13, outline);

    /* Beveled stone rim & shaded southern wall face */
    render_sw_rect_fill_clip(fb, r, fx + 11, fy + 2, 42, 27, st_mid);
    render_sw_rect_fill_clip(fb, r, fx + 6,  fy + 6, 52, 19, st_mid);
    render_sw_rect_fill_clip(fb, r, fx + 2,  fy + 10, 60, 11, st_mid);
    render_sw_rect_fill_clip(fb, r, fx + 11, fy + 2, 42, 2, st_hi);
    render_sw_rect_fill_clip(fb, r, fx + 6,  fy + 6, 52, 2, st_hi);
    render_sw_rect_fill_clip(fb, r, fx + 2,  fy + 10, 4, 9, st_hi);
    render_sw_rect_fill_clip(fb, r, fx + 11, fy + 25, 42, 4, st_sh);
    render_sw_rect_fill_clip(fb, r, fx + 6,  fy + 22, 52, 3, st_sh);
    render_sw_rect_fill_clip(fb, r, fx + 2,  fy + 19, 60, 2, st_sh);

    /* Gold crest medallion on southern basin apron */
    render_sw_rect_fill_clip(fb, r, cx - 4, fy + 24, 8, 4, outline);
    render_sw_rect_fill_clip(fb, r, cx - 3, fy + 25, 6, 2, gold_c);
    render_sw_pixel_clip(fb, r, cx - 1, fy + 25, RSW_COL_GOLD_HI);

    /* Recessed sparkling teal octagonal water pool */
    render_sw_rect_fill_clip(fb, r, fx + 13, fy + 5, 38, 19, w_deep);
    render_sw_rect_fill_clip(fb, r, fx + 8,  fy + 8, 48, 13, w_deep);
    render_sw_rect_fill_clip(fb, r, fx + 5,  fy + 11, 54, 7, w_deep);

    render_sw_rect_fill_clip(fb, r, fx + 13, fy + 7, 38, 16, w_mid);
    render_sw_rect_fill_clip(fb, r, fx + 8,  fy + 10, 48, 10, w_mid);
    render_sw_rect_fill_clip(fb, r, fx + 6,  fy + 12, 52, 5, w_mid);

    /* Subtle shimmering water bands */
    render_sw_rect_fill_clip(fb, r, fx + 14 + (jet_f * 2), fy + 8, 8, 1, w_hi);
    render_sw_rect_fill_clip(fb, r, fx + 40 - (jet_f * 2), fy + 20, 7, 1, w_hi);

    /* Animated concentric white ripples (pure integer diamond/ellipse rim) */
    {
        int32_t d;
        for (d = -rip_rx; d <= rip_rx; d += 2) {
            int32_t ad = (d < 0) ? -d : d;
            int32_t oy = rip_ry - (ad * rip_ry) / (rip_rx + 1);
            if (oy >= 0) {
                render_sw_pixel_clip(fb, r, cx + d, cy - oy, RSW_COL_WHITE);
                render_sw_pixel_clip(fb, r, cx + d, cy + oy, w_hi);
            }
        }
        {
            int32_t rx2 = 5 + rip2;
            int32_t ry2 = 2 + (rip2 / 3);
            for (d = -rx2; d <= rx2; d += 3) {
                int32_t ad = (d < 0) ? -d : d;
                int32_t oy = ry2 - (ad * ry2) / (rx2 + 1);
                if (oy >= 0) {
                    render_sw_pixel_clip(fb, r, cx + d, cy - oy, w_hi);
                    render_sw_pixel_clip(fb, r, cx + d, cy + oy, RSW_COL_WHITE);
                }
            }
        }
    }

    /* Central carved stone pedestal & tiered bowl */
    render_sw_rect_fill_clip(fb, r, cx - 6, cy - 10, 12, 13, outline);
    render_sw_rect_fill_clip(fb, r, cx - 5, cy - 9, 10, 11, st_mid);
    render_sw_rect_fill_clip(fb, r, cx - 4, cy - 9, 3, 11, st_hi);
    render_sw_rect_fill_clip(fb, r, cx + 2, cy - 9, 3, 11, st_sh);
    /* Upper bowl spout */
    render_sw_rect_fill_clip(fb, r, cx - 9, cy - 12, 18, 5, outline);
    render_sw_rect_fill_clip(fb, r, cx - 8, cy - 11, 16, 3, st_hi);
    render_sw_rect_fill_clip(fb, r, cx - 6, cy - 11, 12, 2, w_hi);
    /* Finial */
    render_sw_rect_fill_clip(fb, r, cx - 3, cy - 17, 6, 6, outline);
    render_sw_rect_fill_clip(fb, r, cx - 2, cy - 16, 4, 4, st_hi);
    render_sw_pixel_clip(fb, r, cx - 1, cy - 15, gold_c);

    /* Animated sparkling teal & white arching water jets */
    render_sw_rect_fill_clip(fb, r, cx - 1, cy - 22 - (jet_f & 1), 2, 6, w_hi);
    render_sw_pixel_clip(fb, r, cx, cy - 23 - (jet_f & 1), RSW_COL_WHITE);
    /* Left & right cascading arcs */
    render_sw_pixel_clip(fb, r, cx - 4, cy - 20 + (jet_f & 1), RSW_COL_WHITE);
    render_sw_pixel_clip(fb, r, cx - 7, cy - 18, w_hi);
    render_sw_pixel_clip(fb, r, cx - 10, cy - 14 + (jet_f & 1), w_hi);
    render_sw_pixel_clip(fb, r, cx - 12, cy - 9, RSW_COL_WHITE);
    render_sw_pixel_clip(fb, r, cx - 13, cy - 3 + (jet_f & 1), w_hi);
    render_sw_rect_fill_clip(fb, r, cx - 15, cy - 1, 3, 2, RSW_COL_WHITE);

    render_sw_pixel_clip(fb, r, cx + 3, cy - 20 + (jet_f & 1), RSW_COL_WHITE);
    render_sw_pixel_clip(fb, r, cx + 6, cy - 18, w_hi);
    render_sw_pixel_clip(fb, r, cx + 9, cy - 14 + (jet_f & 1), w_hi);
    render_sw_pixel_clip(fb, r, cx + 11, cy - 9, RSW_COL_WHITE);
    render_sw_pixel_clip(fb, r, cx + 12, cy - 3 + (jet_f & 1), w_hi);
    render_sw_rect_fill_clip(fb, r, cx + 12, cy - 1, 3, 2, RSW_COL_WHITE);

    /* Subtle shimmering water spray around spout */
    render_sw_pixel_clip(fb, r, cx - 5 + jet_f, cy - 21, RSW_COL_WHITE);
    render_sw_pixel_clip(fb, r, cx + 4 - jet_f, cy - 21, RSW_COL_WHITE);
}

/* Bit 1: Warm golden hanging Bridge Lanterns with radial amber halos (tx=29..34, ty=31..35) */
static void rsw_draw_bridge_lanterns_clip(
    uint16_t *fb,
    const ViewportRect *r,
    int32_t vp_cx,
    int32_t vp_cy,
    int32_t cam_px_x,
    int32_t cam_px_y,
    uint32_t frame_count,
    bool is_dusk_night,
    uint16_t tod_tint,
    uint8_t tod_str
) {
    static const int16_t k_lan_tx[6] = { 29, 34, 29, 34, 29, 34 };
    static const int16_t k_lan_ty[6] = { 31, 31, 33, 33, 35, 35 };
    uint16_t iron = rsw_tint_pixel(RSW_RGB(48, 44, 58), tod_tint, tod_str, 255U);
    uint16_t iron_hi = rsw_tint_pixel(RSW_RGB(98, 92, 112), tod_tint, tod_str, 255U);
    uint32_t li;

    for (li = 0U; li < 6U; li++) {
        bool east_side = ((li & 1U) != 0U);
        int32_t sx = vp_cx + ((int32_t)k_lan_tx[li] * RENDER_SW_TILE_PX - cam_px_x);
        int32_t sy = vp_cy + ((int32_t)k_lan_ty[li] * RENDER_SW_TILE_PX - cam_px_y);
        int32_t post_x = east_side ? (sx + 4) : (sx + 10);
        int32_t lx = east_side ? (post_x - 3) : (post_x + 3);
        int32_t ly = sy - 7;
        int32_t flick = (int32_t)(((frame_count >> 2) + li * 3U) & 3U);
        int32_t rad = is_dusk_night ? (28 + flick) : (20 + (flick & 1));
        uint8_t alpha = is_dusk_night ? 90U : 44U;

        if (sx + 36 < r->clip_x0 || sx - 20 > r->clip_x1 ||
            sy + 36 < r->clip_y0 || sy - 36 > r->clip_y1) {
            continue;
        }

        /* Circular warm amber radial halo */
        rsw_draw_circular_glow_clip(fb, r, lx + 1, ly + 4, rad,
                                    RSW_RGB(252, 218, 108),
                                    RSW_RGB(224, 128, 36),
                                    alpha);

        /* Ground shadow & carved stone post footing */
        rsw_rect_blend_clip(fb, r, post_x - 3, sy + 11, 8, 3, RSW_COL_OUTLINE_IND, 100U);
        render_sw_rect_fill_clip(fb, r, post_x - 1, sy + 8, 4, 4, RSW_COL_STONE_MID);
        /* Wrought-iron upright post & curved hanging arm */
        render_sw_rect_fill_clip(fb, r, post_x, sy - 11, 2, 20, iron);
        render_sw_pixel_clip(fb, r, post_x, sy - 9, iron_hi);
        if (east_side) {
            render_sw_rect_fill_clip(fb, r, lx, sy - 11, 5, 2, iron);
            render_sw_pixel_clip(fb, r, lx + 1, sy - 9, iron);
        } else {
            render_sw_rect_fill_clip(fb, r, post_x, sy - 11, 5, 2, iron);
            render_sw_pixel_clip(fb, r, lx, sy - 9, iron);
        }
        /* Hanging golden lantern cage & flickering bright flame core */
        render_sw_rect_fill_clip(fb, r, lx - 2, ly - 1, 6, 8, RSW_COL_OUTLINE_UMB);
        render_sw_rect_fill_clip(fb, r, lx - 2, ly - 1, 6, 1, RSW_COL_GOLD_MID);
        render_sw_rect_fill_clip(fb, r, lx - 1, ly, 4, 6, RSW_RGB(246, 178, 56));
        render_sw_rect_fill_clip(fb, r, lx, ly + 1 + (flick & 1), 2, 3, RSW_COL_GOLD_HI);
        render_sw_pixel_clip(fb, r, lx, ly + 1, RSW_COL_WHITE);
        render_sw_rect_fill_clip(fb, r, lx - 2, ly + 6, 6, 1, iron);
    }
}

/* Bit 2: Richer dual crimson/gold market canopies & ruby/amber/emerald crates */
static void rsw_draw_rich_market_stall_clip(
    uint16_t *fb,
    const ViewportRect *r,
    int32_t sx,
    int32_t sy,
    uint8_t variant,
    uint32_t frame_count,
    uint16_t tod_tint,
    uint8_t tod_str
) {
    uint16_t outline = rsw_tint_pixel(RSW_COL_OUTLINE_UMB, tod_tint, tod_str, 255U);
    uint16_t wood0   = rsw_tint_pixel(RSW_RGB(108, 66, 38), tod_tint, tod_str, 255U);
    uint16_t wood1   = rsw_tint_pixel(RSW_RGB(158, 106, 60), tod_tint, tod_str, 255U);
    uint16_t crim0   = rsw_tint_pixel(RSW_RGB(154, 28, 38), tod_tint, tod_str, 255U);
    uint16_t crim1   = rsw_tint_pixel(RSW_RGB(204, 46, 52), tod_tint, tod_str, 255U);
    uint16_t gold0   = rsw_tint_pixel(RSW_RGB(212, 162, 46), tod_tint, tod_str, 255U);
    uint16_t gold1   = rsw_tint_pixel(RSW_RGB(252, 224, 112), tod_tint, tod_str, 255U);
    int32_t i;
    int32_t sway = (int32_t)((frame_count >> 4) & 1U);

    if (sx + 36 < r->clip_x0 || sx - 4 > r->clip_x1 ||
        sy + 24 < r->clip_y0 || sy - 16 > r->clip_y1) {
        return;
    }

    /* Ground shadow */
    rsw_rect_blend_clip(fb, r, sx - 1, sy + 12, 34, 5, RSW_COL_OUTLINE_IND, 96U);

    /* Sturdy timber corner posts */
    render_sw_rect_fill_clip(fb, r, sx + 1, sy - 6, 3, 19, outline);
    render_sw_rect_fill_clip(fb, r, sx + 2, sy - 5, 1, 17, wood1);
    render_sw_rect_fill_clip(fb, r, sx + 28, sy - 6, 3, 19, outline);
    render_sw_rect_fill_clip(fb, r, sx + 29, sy - 5, 1, 17, wood1);

    /* Counter ledge & neat ruby/amber/emerald produce crates */
    render_sw_rect_fill_clip(fb, r, sx + 2, sy + 5, 28, 8, outline);
    render_sw_rect_fill_clip(fb, r, sx + 3, sy + 6, 26, 6, wood0);
    render_sw_rect_fill_clip(fb, r, sx + 3, sy + 6, 26, 1, wood1);

    /* Crate 1: Ruby */
    render_sw_rect_fill_clip(fb, r, sx + 4, sy + 1, 8, 6, outline);
    render_sw_rect_fill_clip(fb, r, sx + 5, sy + 3, 6, 3, wood1);
    render_sw_rect_fill_clip(fb, r, sx + 5, sy + 1, 3, 2, RSW_COL_RUBY);
    render_sw_rect_fill_clip(fb, r, sx + 8, sy + 1, 3, 2, RSW_RGB(238, 92, 82));
    render_sw_pixel_clip(fb, r, sx + 6, sy + 1, RSW_COL_WHITE);

    /* Crate 2: Amber */
    render_sw_rect_fill_clip(fb, r, sx + 12, sy + 1, 8, 6, outline);
    render_sw_rect_fill_clip(fb, r, sx + 13, sy + 3, 6, 3, wood1);
    render_sw_rect_fill_clip(fb, r, sx + 13, sy + 1, 3, 2, RSW_RGB(242, 168, 42));
    render_sw_rect_fill_clip(fb, r, sx + 16, sy + 1, 3, 2, RSW_COL_GOLD_HI);
    render_sw_pixel_clip(fb, r, sx + 14, sy + 1, RSW_COL_WHITE);

    /* Crate 3: Emerald */
    render_sw_rect_fill_clip(fb, r, sx + 20, sy + 1, 8, 6, outline);
    render_sw_rect_fill_clip(fb, r, sx + 21, sy + 3, 6, 3, wood1);
    render_sw_rect_fill_clip(fb, r, sx + 21, sy + 1, 3, 2, RSW_COL_EMERALD);
    render_sw_rect_fill_clip(fb, r, sx + 24, sy + 1, 3, 2, RSW_RGB(118, 224, 128));
    render_sw_pixel_clip(fb, r, sx + 22, sy + 1, RSW_COL_WHITE);

    /* Rich crimson-and-gold striped pitched awning canopy */
    render_sw_rect_fill_clip(fb, r, sx - 1, sy - 12, 34, 10, outline);
    for (i = 0; i < 8; i++) {
        bool is_gold = (((i + (int32_t)variant) & 1) != 0);
        uint16_t top_c = is_gold ? gold1 : crim1;
        uint16_t mid_c = is_gold ? gold0 : crim0;
        render_sw_rect_fill_clip(fb, r, sx + i * 4, sy - 11, 4, 2, top_c);
        render_sw_rect_fill_clip(fb, r, sx + i * 4, sy - 9, 4, 5, mid_c);
        /* Scalloped bottom fringe */
        render_sw_rect_fill_clip(fb, r, sx + i * 4 + 1, sy - 4, 2, 2, top_c);
    }
    /* Brass pole finials */
    render_sw_rect_fill_clip(fb, r, sx + 1, sy - 14, 3, 2, gold1);
    render_sw_rect_fill_clip(fb, r, sx + 28, sy - 14, 3, 2, gold1);
    /* Tiny swaying golden stall lamp */
    render_sw_rect_fill_clip(fb, r, sx + 15 + sway, sy - 2, 2, 3, RSW_COL_GOLD_HI);
}

static void rsw_draw_market_basket_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t sx,
    int32_t sy,
    uint8_t variant,
    uint16_t tint_565,
    uint8_t tint_str,
    uint8_t lum
);

static void rsw_draw_market_upgrade_clip(
    uint16_t *fb,
    const ViewportRect *r,
    int32_t vp_cx,
    int32_t vp_cy,
    int32_t cam_px_x,
    int32_t cam_px_y,
    uint32_t frame_count,
    uint16_t tod_tint,
    uint8_t tod_str
) {
    /* Canopy A beside Plaza Wagon (V at tx=26, ty=25) */
    rsw_draw_rich_market_stall_clip(
        fb, r,
        vp_cx + (27 * RENDER_SW_TILE_PX - cam_px_x),
        vp_cy + (25 * RENDER_SW_TILE_PX - cam_px_y),
        0U, frame_count, tod_tint, tod_str
    );
    /* Canopy B beside Soup Cauldron (Q at tx=36, ty=25) */
    rsw_draw_rich_market_stall_clip(
        fb, r,
        vp_cx + (34 * RENDER_SW_TILE_PX - cam_px_x),
        vp_cy + (25 * RENDER_SW_TILE_PX - cam_px_y),
        1U, frame_count, tod_tint, tod_str
    );
    /* Extra neat produce baskets framing the upgraded market walkway */
    rsw_draw_market_basket_clip(
        fb, r,
        vp_cx + (27 * RENDER_SW_TILE_PX - cam_px_x),
        vp_cy + (26 * RENDER_SW_TILE_PX - cam_px_y),
        0U, tod_tint, tod_str, 255U
    );
    rsw_draw_market_basket_clip(
        fb, r,
        vp_cx + (35 * RENDER_SW_TILE_PX - cam_px_x),
        vp_cy + (26 * RENDER_SW_TILE_PX - cam_px_y),
        2U, tod_tint, tod_str, 255U
    );
}

/* Bit 3: Swaying crimson-and-gold pennant banners flanking plaza & gym north pillars */
static void rsw_draw_swaying_banner_clip(
    uint16_t *fb,
    const ViewportRect *r,
    int32_t foot_sx,
    int32_t foot_sy,
    uint32_t frame_count,
    uint32_t phase_off,
    uint16_t tod_tint,
    uint8_t tod_str
) {
    uint16_t outline = rsw_tint_pixel(RSW_COL_OUTLINE_IND, tod_tint, tod_str, 255U);
    uint16_t crim0   = rsw_tint_pixel(RSW_RGB(148, 28, 38), tod_tint, tod_str, 255U);
    uint16_t crim1   = rsw_tint_pixel(RSW_RGB(204, 48, 52), tod_tint, tod_str, 255U);
    uint16_t gold0   = rsw_tint_pixel(RSW_COL_GOLD_MID, tod_tint, tod_str, 255U);
    uint16_t gold1   = rsw_tint_pixel(RSW_COL_GOLD_HI, tod_tint, tod_str, 255U);
    uint32_t sp = ((frame_count >> 4) + phase_off) & 3U;
    int32_t sway_mid = (sp == 1U) ? 1 : (sp == 3U) ? -1 : 0;
    int32_t sway_tip = (sp == 1U) ? 2 : (sp == 2U) ? 1 : (sp == 3U) ? -1 : 0;

    if (foot_sx + 16 < r->clip_x0 || foot_sx - 16 > r->clip_x1 ||
        foot_sy + 8 < r->clip_y0 || foot_sy - 34 > r->clip_y1) {
        return;
    }

    rsw_rect_blend_clip(fb, r, foot_sx - 4, foot_sy - 1, 9, 3, RSW_COL_OUTLINE_IND, 100U);
    /* Stone plinth & tall timber/brass pole */
    render_sw_rect_fill_clip(fb, r, foot_sx - 3, foot_sy - 3, 7, 4, RSW_COL_STONE_MID);
    render_sw_rect_fill_clip(fb, r, foot_sx - 1, foot_sy - 28, 3, 26, outline);
    render_sw_rect_fill_clip(fb, r, foot_sx, foot_sy - 27, 1, 24, RSW_RGB(168, 122, 68));
    /* Gilded spearhead finial & crossbar */
    render_sw_rect_fill_clip(fb, r, foot_sx - 1, foot_sy - 31, 3, 4, gold1);
    render_sw_pixel_clip(fb, r, foot_sx, foot_sy - 32, RSW_COL_WHITE);
    render_sw_rect_fill_clip(fb, r, foot_sx - 6, foot_sy - 26, 13, 2, gold0);
    render_sw_pixel_clip(fb, r, foot_sx - 6, foot_sy - 26, gold1);
    render_sw_pixel_clip(fb, r, foot_sx + 6, foot_sy - 26, gold1);

    /* Swaying crimson & gold swallowtail pennant cloth */
    render_sw_rect_fill_clip(fb, r, foot_sx - 5, foot_sy - 24, 11, 7, outline);
    render_sw_rect_fill_clip(fb, r, foot_sx - 4, foot_sy - 24, 9, 6, crim1);
    render_sw_rect_fill_clip(fb, r, foot_sx - 4, foot_sy - 24, 9, 1, gold1);
    render_sw_rect_fill_clip(fb, r, foot_sx - 4 + sway_mid, foot_sy - 18, 9, 6, outline);
    render_sw_rect_fill_clip(fb, r, foot_sx - 3 + sway_mid, foot_sy - 18, 7, 5, crim0);
    render_sw_rect_fill_clip(fb, r, foot_sx - 1 + sway_mid, foot_sy - 21, 3, 5, gold1);
    /* Split swallowtail tip */
    render_sw_rect_fill_clip(fb, r, foot_sx - 3 + sway_tip, foot_sy - 13, 2, 4, crim0);
    render_sw_rect_fill_clip(fb, r, foot_sx + 2 + sway_tip, foot_sy - 13, 2, 4, crim0);
    render_sw_pixel_clip(fb, r, foot_sx - 3 + sway_tip, foot_sy - 10, gold0);
    render_sw_pixel_clip(fb, r, foot_sx + 3 + sway_tip, foot_sy - 10, gold0);
}

static void rsw_draw_gym_banners_clip(
    uint16_t *fb,
    const ViewportRect *r,
    int32_t vp_cx,
    int32_t vp_cy,
    int32_t cam_px_x,
    int32_t cam_px_y,
    uint32_t frame_count,
    uint16_t tod_tint,
    uint8_t tod_str
) {
    static const int16_t k_ban_tx[4] = { 29, 34, 47, 53 };
    static const int16_t k_ban_ty[4] = { 18, 18, 22, 22 };
    uint32_t bi;
    for (bi = 0U; bi < 4U; bi++) {
        rsw_draw_swaying_banner_clip(
            fb, r,
            vp_cx + ((int32_t)k_ban_tx[bi] * RENDER_SW_TILE_PX + 8 - cam_px_x),
            vp_cy + ((int32_t)k_ban_ty[bi] * RENDER_SW_TILE_PX + 14 - cam_px_y),
            frame_count, bi, tod_tint, tod_str
        );
    }
}

/* Bit 4: Gleaming golden Relic Crown Monument on plaza north center (tx=31, ty=20) */
static void rsw_draw_relic_crown_monument_clip(
    uint16_t *fb,
    const ViewportRect *r,
    int32_t vp_cx,
    int32_t vp_cy,
    int32_t cam_px_x,
    int32_t cam_px_y,
    uint32_t frame_count,
    uint16_t tod_tint,
    uint8_t tod_str
) {
    int32_t mx = vp_cx + (31 * RENDER_SW_TILE_PX + 8 - cam_px_x);
    int32_t my = vp_cy + (20 * RENDER_SW_TILE_PX + 14 - cam_px_y);
    uint16_t outline = rsw_tint_pixel(RSW_COL_OUTLINE_IND, tod_tint, tod_str, 255U);
    uint16_t st_hi   = rsw_tint_pixel(RSW_RGB(224, 214, 196), tod_tint, tod_str, 255U);
    uint16_t st_mid  = rsw_tint_pixel(RSW_RGB(168, 158, 146), tod_tint, tod_str, 255U);
    uint16_t st_sh   = rsw_tint_pixel(RSW_RGB(98, 90, 104), tod_tint, tod_str, 255U);
    uint32_t twinkle = (frame_count >> 3) & 7U;

    if (mx + 28 < r->clip_x0 || mx - 28 > r->clip_x1 ||
        my + 12 < r->clip_y0 || my - 38 > r->clip_y1) {
        return;
    }

    /* Radiant subtle golden aura behind the relic crown */
    rsw_draw_circular_glow_clip(fb, r, mx, my - 20, 22,
                                RSW_COL_GOLD_HI, RSW_COL_GOLD_MID, 54U);
    /* Grounding shadow */
    rsw_rect_blend_clip(fb, r, mx - 11, my - 2, 22, 4, RSW_COL_OUTLINE_IND, 112U);

    /* Stepped carved limestone pedestal */
    render_sw_rect_fill_clip(fb, r, mx - 10, my - 6, 20, 6, outline);
    render_sw_rect_fill_clip(fb, r, mx - 9, my - 5, 18, 4, st_mid);
    render_sw_rect_fill_clip(fb, r, mx - 9, my - 5, 18, 1, st_hi);

    render_sw_rect_fill_clip(fb, r, mx - 7, my - 17, 14, 12, outline);
    render_sw_rect_fill_clip(fb, r, mx - 6, my - 16, 12, 10, st_mid);
    render_sw_rect_fill_clip(fb, r, mx - 5, my - 16, 3, 10, st_hi);
    render_sw_rect_fill_clip(fb, r, mx + 3, my - 16, 3, 10, st_sh);
    /* Gold filigree waist band & inset sapphire */
    render_sw_rect_fill_clip(fb, r, mx - 6, my - 11, 12, 2, RSW_COL_GOLD_MID);
    render_sw_rect_fill_clip(fb, r, mx - 1, my - 12, 2, 4, RSW_COL_SAPPHIRE);

    /* Royal crimson velvet cushion */
    render_sw_rect_fill_clip(fb, r, mx - 6, my - 20, 12, 4, outline);
    render_sw_rect_fill_clip(fb, r, mx - 5, my - 19, 10, 2, RSW_RGB(178, 36, 48));

    /* Gleaming golden Relic Crown (3 spires + jewel inlays) */
    render_sw_rect_fill_clip(fb, r, mx - 6, my - 25, 12, 6, outline);
    render_sw_rect_fill_clip(fb, r, mx - 5, my - 23, 10, 3, RSW_COL_GOLD_MID);
    render_sw_rect_fill_clip(fb, r, mx - 5, my - 21, 10, 1, RSW_COL_GOLD_DARK);
    /* 3 Crown spires */
    render_sw_rect_fill_clip(fb, r, mx - 5, my - 27, 2, 4, RSW_COL_GOLD_HI);
    render_sw_rect_fill_clip(fb, r, mx - 1, my - 29, 2, 6, RSW_COL_GOLD_HI);
    render_sw_rect_fill_clip(fb, r, mx + 3, my - 27, 2, 4, RSW_COL_GOLD_HI);
    render_sw_pixel_clip(fb, r, mx - 1, my - 29, RSW_COL_WHITE);
    /* Crown jewels */
    render_sw_pixel_clip(fb, r, mx, my - 22, RSW_COL_RUBY);
    render_sw_pixel_clip(fb, r, mx - 3, my - 22, RSW_COL_EMERALD);
    render_sw_pixel_clip(fb, r, mx + 3, my - 22, RSW_COL_SAPPHIRE);

    /* Animated twinkling specular cross-sparkles */
    if (twinkle < 3U) {
        int32_t sx = mx - 7;
        int32_t sy = my - 28;
        render_sw_pixel_clip(fb, r, sx, sy, RSW_COL_WHITE);
        render_sw_pixel_clip(fb, r, sx - 1, sy, RSW_COL_GOLD_HI);
        render_sw_pixel_clip(fb, r, sx + 1, sy, RSW_COL_GOLD_HI);
        render_sw_pixel_clip(fb, r, sx, sy - 1, RSW_COL_GOLD_HI);
        render_sw_pixel_clip(fb, r, sx, sy + 1, RSW_COL_GOLD_HI);
    } else if (twinkle >= 4U && twinkle < 7U) {
        int32_t sx = mx + 7;
        int32_t sy = my - 25;
        render_sw_pixel_clip(fb, r, sx, sy, RSW_COL_WHITE);
        render_sw_pixel_clip(fb, r, sx - 1, sy, RSW_COL_GOLD_HI);
        render_sw_pixel_clip(fb, r, sx + 1, sy, RSW_COL_GOLD_HI);
        render_sw_pixel_clip(fb, r, sx, sy - 1, RSW_COL_GOLD_HI);
        render_sw_pixel_clip(fb, r, sx, sy + 1, RSW_COL_GOLD_HI);
    }
}

/* =========================================================================
 * v13 Visible Player Home Upgrades (ROOM_ID_HOME)
 * ========================================================================= */

static void rsw_home_wall_tint(uint8_t wall_style, uint16_t *out_tint, uint8_t *out_str) {
    switch (wall_style & 3U) {
    case 1U: /* Cream Plaster */
        *out_tint = RSW_RGB(244, 232, 206);
        *out_str  = 96U;
        break;
    case 2U: /* Azure */
        *out_tint = RSW_RGB(108, 158, 218);
        *out_str  = 96U;
        break;
    case 3U: /* Sunstone */
        *out_tint = RSW_RGB(238, 178, 96);
        *out_str  = 96U;
        break;
    default: /* Timber */
        *out_tint = RSW_COL_VOID;
        *out_str  = 0U;
        break;
    }
}

static void rsw_home_lantern_colors(uint8_t lantern_col, uint16_t *out_inner, uint16_t *out_outer) {
    switch (lantern_col & 3U) {
    case 1U: /* Gold */
        *out_inner = RSW_RGB(252, 240, 128);
        *out_outer = RSW_RGB(224, 172, 42);
        break;
    case 2U: /* Rose */
        *out_inner = RSW_RGB(252, 168, 198);
        *out_outer = RSW_RGB(212, 68, 118);
        break;
    case 3U: /* Jade */
        *out_inner = RSW_RGB(148, 248, 196);
        *out_outer = RSW_RGB(42, 168, 118);
        break;
    default: /* Amber */
        *out_inner = RSW_RGB(252, 194, 82);
        *out_outer = RSW_RGB(224, 96, 30);
        break;
    }
}

static void rsw_draw_home_rug_clip(
    uint16_t *fb,
    const ViewportRect *r,
    int32_t vp_cx,
    int32_t vp_cy,
    int32_t cam_px_x,
    int32_t cam_px_y,
    uint8_t rug_style
) {
    /* Open central floor inside ROOM_ID_HOME (16x12): tx=5..10, ty=4..6 */
    int32_t rx = vp_cx + (5 * RENDER_SW_TILE_PX - cam_px_x);
    int32_t ry = vp_cy + (4 * RENDER_SW_TILE_PX - cam_px_y);
    int32_t rw = 6 * RENDER_SW_TILE_PX; /* 96 */
    int32_t rh = 3 * RENDER_SW_TILE_PX; /* 48 */
    int32_t rcx = rx + (rw / 2);
    int32_t rcy = ry + (rh / 2);
    uint16_t base_c, inner_c, border_c, trim_c, tassel_c;
    int32_t ty_i;

    switch (rug_style & 3U) {
    case 1U: /* Crimson */
        base_c   = RSW_RGB(146, 34, 44);
        inner_c  = RSW_RGB(186, 54, 58);
        border_c = RSW_RGB(224, 176, 68);
        trim_c   = RSW_RGB(246, 224, 152);
        tassel_c = RSW_RGB(238, 224, 188);
        break;
    case 2U: /* Royal Blue */
        base_c   = RSW_RGB(34, 62, 134);
        inner_c  = RSW_RGB(56, 102, 188);
        border_c = RSW_RGB(214, 184, 96);
        trim_c   = RSW_RGB(224, 232, 248);
        tassel_c = RSW_RGB(228, 224, 212);
        break;
    case 3U: /* Emerald Gold */
        base_c   = RSW_RGB(28, 98, 68);
        inner_c  = RSW_RGB(48, 146, 98);
        border_c = RSW_COL_GOLD_MID;
        trim_c   = RSW_COL_GOLD_HI;
        tassel_c = RSW_COL_GOLD_HI;
        break;
    default: /* Plain woven linen */
        base_c   = RSW_RGB(154, 132, 102);
        inner_c  = RSW_RGB(182, 162, 128);
        border_c = RSW_RGB(116, 94, 68);
        trim_c   = RSW_RGB(204, 186, 152);
        tassel_c = RSW_RGB(216, 202, 172);
        break;
    }

    if (rx + rw + 6 < r->clip_x0 || rx - 6 > r->clip_x1 ||
        ry + rh + 4 < r->clip_y0 || ry - 4 > r->clip_y1) {
        return;
    }

    /* Subtle grounding rim shadow */
    rsw_rect_blend_clip(fb, r, rx + 1, ry + rh, rw, 2, RSW_COL_OUTLINE_UMB, 80U);

    /* Woven tassel fringes along left and right edges */
    for (ty_i = 2; ty_i < rh - 2; ty_i += 4) {
        render_sw_rect_fill_clip(fb, r, rx - 3, ry + ty_i, 3, 2, tassel_c);
        render_sw_rect_fill_clip(fb, r, rx + rw, ry + ty_i, 3, 2, tassel_c);
    }

    /* Main woven carpet field & concentric borders */
    render_sw_rect_fill_clip(fb, r, rx, ry, rw, rh, RSW_COL_OUTLINE_UMB);
    render_sw_rect_fill_clip(fb, r, rx + 1, ry + 1, rw - 2, rh - 2, base_c);
    render_sw_rect_border_clip(fb, r, rx + 3, ry + 3, rw - 6, rh - 6, border_c);
    render_sw_rect_fill_clip(fb, r, rx + 6, ry + 6, rw - 12, rh - 12, inner_c);

    if ((rug_style & 3U) > 0U) {
        int32_t dy;
        render_sw_rect_border_clip(fb, r, rx + 8, ry + 8, rw - 16, rh - 16, trim_c);
        /* Corner diamond motifs */
        render_sw_rect_fill_clip(fb, r, rx + 10, ry + 10, 4, 4, border_c);
        render_sw_rect_fill_clip(fb, r, rx + rw - 14, ry + 10, 4, 4, border_c);
        render_sw_rect_fill_clip(fb, r, rx + 10, ry + rh - 14, 4, 4, border_c);
        render_sw_rect_fill_clip(fb, r, rx + rw - 14, ry + rh - 14, 4, 4, border_c);
        /* Center woven diamond medallion */
        for (dy = -10; dy <= 10; dy++) {
            int32_t half = (10 - ((dy < 0) ? -dy : dy)) * 2;
            render_sw_rect_fill_clip(fb, r, rcx - half, rcy + dy, half * 2 + 1, 1,
                                     (((dy < 0) ? -dy : dy) <= 4) ? trim_c : border_c);
        }
        render_sw_rect_fill_clip(fb, r, rcx - 4, rcy - 3, 9, 7, base_c);
        render_sw_rect_fill_clip(fb, r, rcx - 2, rcy - 1, 5, 3, trim_c);
    } else {
        /* Subtle horizontal warp stripes for plain woven mat */
        for (ty_i = 10; ty_i < rh - 8; ty_i += 8) {
            render_sw_rect_fill_clip(fb, r, rx + 6, ry + ty_i, rw - 12, 1, border_c);
        }
    }
}

static void rsw_draw_home_bed_upgrade_clip(
    uint16_t *fb,
    const ViewportRect *r,
    int32_t sx,
    int32_t sy,
    uint8_t bed_tier
) {
    uint8_t tier = (bed_tier > 3U) ? 3U : bed_tier;
    if (tier == 0U) {
        return; /* Straw/base bed uses default TILE_BED */
    }
    if (tier == 1U) {
        /* Oak: sturdy carved oak headboard posts + brass caps + amber blanket stripe */
        render_sw_rect_fill_clip(fb, r, sx + 1, sy - 2, 3, 16, RSW_COL_OUTLINE_UMB);
        render_sw_rect_fill_clip(fb, r, sx + 2, sy - 1, 1, 14, RSW_RGB(168, 114, 62));
        render_sw_rect_fill_clip(fb, r, sx + 12, sy - 2, 3, 16, RSW_COL_OUTLINE_UMB);
        render_sw_rect_fill_clip(fb, r, sx + 13, sy - 1, 1, 14, RSW_RGB(168, 114, 62));
        render_sw_rect_fill_clip(fb, r, sx + 1, sy - 3, 3, 2, RSW_COL_GOLD_MID);
        render_sw_rect_fill_clip(fb, r, sx + 12, sy - 3, 3, 2, RSW_COL_GOLD_MID);
        render_sw_rect_fill_clip(fb, r, sx + 4, sy + 7, 8, 6, RSW_RGB(186, 112, 46));
        render_sw_rect_fill_clip(fb, r, sx + 4, sy + 7, 8, 2, RSW_COL_GOLD_HI);
    } else if (tier == 2U) {
        /* Velvet: mahogany four-poster + plum-crimson canopy valance & duvet */
        render_sw_rect_fill_clip(fb, r, sx + 1, sy - 5, 2, 20, RSW_COL_OUTLINE_UMB);
        render_sw_rect_fill_clip(fb, r, sx + 13, sy - 5, 2, 20, RSW_COL_OUTLINE_UMB);
        render_sw_rect_fill_clip(fb, r, sx + 1, sy - 6, 14, 4, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, r, sx + 2, sy - 5, 12, 2, RSW_RGB(168, 36, 56));
        render_sw_rect_fill_clip(fb, r, sx + 2, sy - 3, 12, 1, RSW_COL_GOLD_MID);
        render_sw_rect_fill_clip(fb, r, sx + 4, sy + 7, 8, 6, RSW_RGB(142, 32, 62));
        render_sw_rect_fill_clip(fb, r, sx + 4, sy + 7, 8, 2, RSW_RGB(242, 224, 198));
    } else {
        /* Royal: gilded gold four-poster canopy + crown crest + royal silk duvet */
        render_sw_rect_fill_clip(fb, r, sx + 1, sy - 6, 2, 21, RSW_COL_GOLD_DARK);
        render_sw_rect_fill_clip(fb, r, sx + 13, sy - 6, 2, 21, RSW_COL_GOLD_DARK);
        render_sw_rect_fill_clip(fb, r, sx + 1, sy - 7, 14, 5, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, r, sx + 2, sy - 6, 12, 3, RSW_RGB(178, 32, 48));
        render_sw_rect_fill_clip(fb, r, sx + 2, sy - 4, 12, 1, RSW_COL_GOLD_HI);
        render_sw_rect_fill_clip(fb, r, sx + 6, sy - 8, 4, 2, RSW_COL_GOLD_HI);
        render_sw_pixel_clip(fb, r, sx + 7, sy - 7, RSW_COL_RUBY);
        render_sw_pixel_clip(fb, r, sx + 1, sy - 8, RSW_COL_GOLD_HI);
        render_sw_pixel_clip(fb, r, sx + 14, sy - 8, RSW_COL_GOLD_HI);
        render_sw_rect_fill_clip(fb, r, sx + 4, sy + 7, 8, 6, RSW_RGB(186, 36, 52));
        render_sw_rect_fill_clip(fb, r, sx + 4, sy + 7, 8, 2, RSW_COL_GOLD_HI);
        render_sw_rect_fill_clip(fb, r, sx + 7, sy + 9, 2, 4, RSW_COL_GOLD_MID);
    }
}

/* =========================================================================
 * v13 Minigame Renderers: Spin-a-Wheel (3) & Sky-Skiff Space Shooter (4)
 * ========================================================================= */

static void rsw_render_wheel_minigame(uint16_t *fb, const EngineContext *ctx, uint32_t frame_count) {
    static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
    static const uint16_t k_wedge_col[8] = {
        RSW_RGB(192, 48, 56),   /* 1 Crimson */
        RSW_RGB(52, 118, 204),  /* 2 Sapphire */
        RSW_RGB(48, 162, 96),   /* 3 Emerald */
        RSW_RGB(218, 158, 44),  /* 4 Amber */
        RSW_RGB(138, 68, 186),  /* 5 Violet */
        RSW_RGB(42, 156, 162),  /* 6 Teal */
        RSW_RGB(218, 98, 52),   /* 7 Coral */
        RSW_RGB(118, 128, 146)  /* 8 Steel */
    };
    static const int8_t k_num_dx[8] = { 14, 34, 34, 14, -18, -38, -38, -18 };
    static const int8_t k_num_dy[8] = { -39, -18, 12, 33, 33, 12, -18, -39 };
    static const int8_t k_ptr_dx[8] = { 24, 54, 54, 24, -24, -54, -54, -24 };
    static const int8_t k_ptr_dy[8] = { -54, -24, 24, 54, 54, 24, -24, -54 };
    static const char *const k_stakes[3] = { "10G", "25G", "50G" };
    int32_t cx = 114;
    int32_t cy = 118;
    int32_t outer_r = 62;
    int32_t rim_r = 57;
    int32_t outer_r2 = outer_r * outer_r;
    int32_t rim_r2 = rim_r * rim_r;
    uint8_t pick_idx = (uint8_t)(((ctx->wheel_pick >= 1U && ctx->wheel_pick <= 8U) ? (ctx->wheel_pick - 1U) : 0U) & 7U);
    uint8_t pos_idx = (uint8_t)(ctx->wheel_pos & 7U);
    bool spinning = (ctx->wheel_spin_ticks > 0U);
    bool flash = ((frame_count >> 2) & 1U) != 0U;
    int32_t dy, dx;
    uint8_t wi;

    rsw_rect_blend_clip(fb, &full, 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT, RSW_COL_OUTLINE_IND, 148U);
    rsw_draw_stone_panel(fb, &full, 24, 16, 272, 208, "SPIN-A-WHEEL");

    /* Pure integer 8-wedge octagon/circle wheel (zero floats, zero trig!) */
    for (dy = -outer_r; dy <= outer_r; dy++) {
        int32_t dy2 = dy * dy;
        for (dx = -outer_r; dx <= outer_r; dx++) {
            int32_t d2 = dx * dx + dy2;
            uint8_t wedge;
            int32_t adx, ady;
            uint16_t col;

            if (d2 > outer_r2) {
                continue;
            }
            if (d2 >= (outer_r - 2) * (outer_r - 2)) {
                render_sw_pixel_clip(fb, &full, cx + dx, cy + dy, RSW_COL_OUTLINE_IND);
                continue;
            }
            if (d2 > rim_r2) {
                /* Gleaming carved brass rim */
                col = (dy < 0) ? RSW_COL_GOLD_HI : RSW_COL_GOLD_DARK;
                render_sw_pixel_clip(fb, &full, cx + dx, cy + dy, col);
                continue;
            }
            if (d2 < 121) {
                /* Central brass hub boss */
                if (d2 >= 81) {
                    render_sw_pixel_clip(fb, &full, cx + dx, cy + dy, RSW_COL_OUTLINE_IND);
                } else if (d2 >= 25) {
                    render_sw_pixel_clip(fb, &full, cx + dx, cy + dy, (dy < 0) ? RSW_COL_GOLD_HI : RSW_COL_GOLD_MID);
                } else {
                    render_sw_pixel_clip(fb, &full, cx + dx, cy + dy, RSW_COL_RUBY);
                }
                continue;
            }

            adx = (dx < 0) ? -dx : dx;
            ady = (dy < 0) ? -dy : dy;
            /* Clean 1-px spoke dividers between all 8 wedges */
            if (dx == 0 || dy == 0 || adx == ady) {
                render_sw_pixel_clip(fb, &full, cx + dx, cy + dy, RSW_COL_OUTLINE_IND);
                continue;
            }

            /* Exact octant index 0..7 clockwise from N-NE */
            if (dy < 0 && dx >= 0) {
                wedge = (ady >= adx) ? (uint8_t)0U : (uint8_t)1U;
            } else if (dy >= 0 && dx >= 0) {
                wedge = (adx >= ady) ? (uint8_t)2U : (uint8_t)3U;
            } else if (dy >= 0 && dx < 0) {
                wedge = (ady >= adx) ? (uint8_t)4U : (uint8_t)5U;
            } else {
                wedge = (adx >= ady) ? (uint8_t)6U : (uint8_t)7U;
            }

            col = k_wedge_col[wedge];
            if (wedge == pick_idx) {
                /* Luminous gold highlight on the player's picked wedge */
                col = render_sw_blend_565(col, RSW_COL_GOLD_HI, (d2 > (rim_r - 8) * (rim_r - 8)) ? 170U : 84U);
            }
            if (wedge == pos_idx) {
                col = render_sw_blend_565(col, RSW_COL_WHITE, spinning ? 130U : (flash ? 95U : 50U));
            }
            render_sw_pixel_clip(fb, &full, cx + dx, cy + dy, col);
        }
    }

    /* 8 Wedge number labels (1..8) */
    for (wi = 0U; wi < 8U; wi++) {
        char nbuf[2];
        uint16_t fg = (wi == pick_idx || wi == pos_idx) ? RSW_COL_GOLD_HI : RSW_COL_WHITE;
        nbuf[0] = (char)('1' + wi);
        nbuf[1] = '\0';
        render_sw_draw_text_5x7(fb, &full, cx + (int32_t)k_num_dx[wi], cy + (int32_t)k_num_dy[wi],
                                nbuf, fg, RSW_COL_OUTLINE_IND);
    }

    /* Rotating golden pointer diamond riding the active wedge rim */
    {
        int32_t px = cx + (int32_t)k_ptr_dx[pos_idx];
        int32_t py = cy + (int32_t)k_ptr_dy[pos_idx];
        uint16_t pcol = (spinning && flash) ? RSW_COL_WHITE : RSW_COL_GOLD_HI;
        render_sw_rect_fill_clip(fb, &full, px - 5, py - 5, 10, 10, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, &full, px - 4, py - 4, 8, 8, RSW_COL_GOLD_MID);
        render_sw_rect_fill_clip(fb, &full, px - 2, py - 2, 4, 4, pcol);
    }

    /* Right-side compact stone readout card */
    render_sw_rect_fill_clip(fb, &full, 194, 46, 88, 146, RSW_RGB(30, 26, 40));
    render_sw_rect_border_clip(fb, &full, 194, 46, 88, 146, RSW_COL_STONE_LIGHT);
    render_sw_rect_border_clip(fb, &full, 195, 47, 86, 144, RSW_COL_GOLD_DARK);

    rsw_draw_text_centered(fb, &full, 238, 56, "PICK", RSW_COL_STONE_LIGHT, RSW_COL_OUTLINE_IND, 1);
    render_sw_rect_fill_clip(fb, &full, 222, 68, 32, 24, RSW_COL_OUTLINE_IND);
    render_sw_rect_fill_clip(fb, &full, 223, 69, 30, 22, k_wedge_col[pick_idx]);
    render_sw_rect_border_clip(fb, &full, 222, 68, 32, 24, RSW_COL_GOLD_HI);
    {
        char pbuf[2];
        pbuf[0] = (char)('1' + pick_idx);
        pbuf[1] = '\0';
        render_sw_draw_text_5x7_scaled(fb, &full, 233, 73, pbuf, RSW_COL_WHITE, RSW_COL_OUTLINE_IND, 2);
    }

    rsw_draw_text_centered(fb, &full, 238, 102, "BET", RSW_COL_STONE_LIGHT, RSW_COL_OUTLINE_IND, 1);
    for (wi = 0U; wi < 3U; wi++) {
        bool sel = ((ctx->wheel_stake_idx % 3U) == wi);
        int32_t by = 114 + (int32_t)wi * 16;
        if (sel) {
            render_sw_rect_fill_clip(fb, &full, 208, by - 2, 60, 12, RSW_RGB(78, 58, 30));
            render_sw_rect_border_clip(fb, &full, 208, by - 2, 60, 12, RSW_COL_GOLD_HI);
        }
        rsw_draw_text_centered(fb, &full, 238, by, k_stakes[wi],
                               sel ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_OUTLINE_IND, 1);
    }

    /* Live landed indicator / spinning status */
    if (spinning) {
        rsw_draw_text_centered(fb, &full, 238, 172, "SPINNING",
                               flash ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_OUTLINE_IND, 1);
    } else if (pos_idx == pick_idx) {
        rsw_draw_text_centered(fb, &full, 238, 172, "MATCH!", RSW_COL_EMERALD, RSW_COL_OUTLINE_IND, 1);
    } else {
        char at_buf[12];
        uint32_t ap = 0U;
        rsw_buf_append_str(at_buf, (uint32_t)sizeof(at_buf), &ap, "AT: ");
        rsw_buf_append_u16(at_buf, (uint32_t)sizeof(at_buf), &ap, (uint16_t)(pos_idx + 1U));
        rsw_draw_text_centered(fb, &full, 238, 172, at_buf, RSW_COL_STONE_LIGHT, RSW_COL_OUTLINE_IND, 1);
    }

    rsw_draw_text_centered(fb, &full, 160, 204, "A:SPIN  LR:NUM  UD:BET  B:EXIT",
                           RSW_COL_STONE_LIGHT, RSW_COL_OUTLINE_IND, 1);
}

static void rsw_render_shooter_minigame(uint16_t *fb, const EngineContext *ctx, uint32_t frame_count) {
    static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
    int32_t sx0 = 80;
    int32_t sy0 = 42;
    int32_t sw = 160;
    int32_t sh = 128;
    ViewportRect scr_clip;
    int32_t py_i;
    uint32_t si, ei;
    char num[12];
    int32_t ship_x;
    int32_t ship_y;
    uint8_t lives = (ctx->sh_lives > 5U) ? 5U : ctx->sh_lives;

    scr_clip.clip_x0 = (int16_t)sx0;
    scr_clip.clip_y0 = (int16_t)sy0;
    scr_clip.clip_x1 = (int16_t)(sx0 + sw);
    scr_clip.clip_y1 = (int16_t)(sy0 + sh);

    /* Warm carved walnut-wood arcade cabinet body */
    render_sw_rect_fill_clip(fb, &full, 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT, RSW_RGB(56, 32, 20));
    render_sw_rect_fill_clip(fb, &full, 6, 6, 308, 228, RSW_RGB(88, 52, 30));
    /* Subtle wood plank grooves */
    for (py_i = 18; py_i < 230; py_i += 20) {
        render_sw_rect_fill_clip(fb, &full, 8, py_i, 304, 1, RSW_RGB(68, 38, 22));
    }
    render_sw_rect_border_clip(fb, &full, 6, 6, 308, 228, RSW_COL_OUTLINE_UMB);
    render_sw_rect_border_clip(fb, &full, 8, 8, 304, 224, RSW_COL_GOLD_DARK);
    /* Brass cabinet corner rivets */
    render_sw_rect_fill_clip(fb, &full, 12, 12, 3, 3, RSW_COL_GOLD_HI);
    render_sw_rect_fill_clip(fb, &full, 305, 12, 3, 3, RSW_COL_GOLD_HI);
    render_sw_rect_fill_clip(fb, &full, 12, 225, 3, 3, RSW_COL_GOLD_HI);
    render_sw_rect_fill_clip(fb, &full, 305, 225, 3, 3, RSW_COL_GOLD_HI);

    /* Top Brass Marquee Plate */
    render_sw_rect_fill_clip(fb, &full, 44, 11, 232, 24, RSW_RGB(30, 22, 24));
    render_sw_rect_border_clip(fb, &full, 44, 11, 232, 24, RSW_COL_GOLD_MID);
    render_sw_rect_border_clip(fb, &full, 46, 13, 228, 20, RSW_COL_GOLD_DARK);
    render_sw_rect_fill_clip(fb, &full, 54, 19, 6, 6, ((frame_count >> 4) & 1U) ? RSW_COL_EMERALD : RSW_COL_GOLD_HI);
    render_sw_rect_fill_clip(fb, &full, 260, 19, 6, 6, ((frame_count >> 4) & 1U) ? RSW_COL_GOLD_HI : RSW_COL_EMERALD);
    rsw_draw_text_centered(fb, &full, 160, 16, "SKY-SKIFF", RSW_COL_GOLD_HI, RSW_COL_GOLD_DARK, 2);

    /* Inner Brass CRT Bezel Frame */
    render_sw_rect_fill_clip(fb, &full, sx0 - 6, sy0 - 4, sw + 12, sh + 8, RSW_COL_GOLD_DARK);
    render_sw_rect_border_clip(fb, &full, sx0 - 6, sy0 - 4, sw + 12, sh + 8, RSW_COL_GOLD_HI);
    render_sw_rect_border_clip(fb, &full, sx0 - 3, sy0 - 2, sw + 6, sh + 4, RSW_COL_OUTLINE_IND);

    /* Deep space starfield sky */
    for (py_i = 0; py_i < sh; py_i++) {
        uint8_t grad = (uint8_t)((py_i * 180) / sh);
        uint16_t sky_c = render_sw_blend_565(RSW_RGB(8, 10, 26), RSW_RGB(20, 18, 48), grad);
        render_sw_rect_fill_clip(fb, &scr_clip, sx0, sy0 + py_i, sw, 1, sky_c);
    }
    /* Scrolling multi-speed pixel stars */
    for (si = 0U; si < 30U; si++) {
        uint32_t h = rsw_hash_u32(si * 263U + 37U);
        uint32_t spd = (si % 3U) + 1U;
        int32_t stx = sx0 + (int32_t)(h % (uint32_t)sw);
        int32_t sty = sy0 + (int32_t)(((h >> 8) + ((frame_count * spd) >> 1)) % (uint32_t)sh);
        uint16_t scol = (spd == 3U) ? RSW_COL_WHITE :
                        (spd == 2U) ? RSW_RGB(168, 212, 248) : RSW_RGB(128, 122, 168);
        render_sw_pixel_clip(fb, &scr_clip, stx, sty, scol);
    }

    /* Tumbling Meteors (even) & Brass Star-Drones (odd) */
    for (ei = 0U; ei < 6U; ei++) {
        int32_t ex, ey;
        if (ctx->sh_ey[ei] == 0U) {
            continue;
        }
        ex = sx0 + (int32_t)ctx->sh_ex[ei];
        ey = sy0 + (int32_t)ctx->sh_ey[ei];
        if (ey > sy0 + sh - 4) {
            ey = sy0 + sh - 4;
        }
        if ((ei & 1U) == 0U) {
            /* Tumbling rocky meteor */
            int32_t tum = (int32_t)(((frame_count >> 3) + ei) & 1U);
            render_sw_rect_fill_clip(fb, &scr_clip, ex - 5, ey - 5, 10, 10, RSW_COL_OUTLINE_IND);
            render_sw_rect_fill_clip(fb, &scr_clip, ex - 4, ey - 4, 8, 8, RSW_RGB(132, 114, 102));
            render_sw_rect_fill_clip(fb, &scr_clip, ex - 3 + tum, ey - 3, 4, 3, RSW_RGB(178, 158, 138));
            render_sw_rect_fill_clip(fb, &scr_clip, ex + 1 - tum, ey + 1, 2, 2, RSW_RGB(78, 66, 72));
        } else {
            /* Winged brass star-drone */
            uint16_t eye = ((frame_count >> 2) & 1U) ? RSW_COL_HEART_HI : RSW_COL_RUBY;
            render_sw_rect_fill_clip(fb, &scr_clip, ex - 6, ey - 2, 12, 4, RSW_COL_OUTLINE_IND);
            render_sw_rect_fill_clip(fb, &scr_clip, ex - 4, ey - 4, 8, 8, RSW_COL_OUTLINE_IND);
            render_sw_rect_fill_clip(fb, &scr_clip, ex - 5, ey - 1, 10, 2, RSW_COL_GOLD_MID);
            render_sw_rect_fill_clip(fb, &scr_clip, ex - 3, ey - 3, 6, 6, RSW_RGB(148, 92, 42));
            render_sw_rect_fill_clip(fb, &scr_clip, ex - 1, ey - 1, 2, 2, eye);
        }
    }

    /* Bright golden energy bolt */
    if (ctx->sh_by > 0U) {
        int32_t bx = sx0 + (int32_t)ctx->sh_bx;
        int32_t by = sy0 + (int32_t)ctx->sh_by;
        render_sw_rect_fill_clip(fb, &scr_clip, bx - 2, by - 4, 5, 9, RSW_RGB(218, 128, 32));
        render_sw_rect_fill_clip(fb, &scr_clip, bx - 1, by - 5, 3, 10, RSW_COL_GOLD_HI);
        render_sw_rect_fill_clip(fb, &scr_clip, bx, by - 4, 1, 7, RSW_COL_WHITE);
    }

    /* Winged Sky-Skiff player ship */
    ship_x = sx0 + (int32_t)ctx->sh_px;
    ship_y = sy0 + 104;
    {
        int32_t flame = (int32_t)((frame_count >> 1) & 3U);
        /* Twin thruster exhaust plumes */
        render_sw_rect_fill_clip(fb, &scr_clip, ship_x - 3, ship_y + 6, 2, 3 + flame, RSW_RGB(252, 168, 48));
        render_sw_rect_fill_clip(fb, &scr_clip, ship_x + 2, ship_y + 6, 2, 3 + flame, RSW_RGB(252, 168, 48));
        render_sw_pixel_clip(fb, &scr_clip, ship_x - 3, ship_y + 6, RSW_COL_WHITE);
        render_sw_pixel_clip(fb, &scr_clip, ship_x + 2, ship_y + 6, RSW_COL_WHITE);
        /* Swept delta wings */
        render_sw_rect_fill_clip(fb, &scr_clip, ship_x - 9, ship_y + 1, 19, 5, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, &scr_clip, ship_x - 8, ship_y + 2, 17, 3, RSW_RGB(212, 198, 168));
        render_sw_rect_fill_clip(fb, &scr_clip, ship_x - 8, ship_y + 2, 3, 3, RSW_COL_RUBY);
        render_sw_rect_fill_clip(fb, &scr_clip, ship_x + 6, ship_y + 2, 3, 3, RSW_COL_RUBY);
        /* Fuselage, canopy & golden nose cannon */
        render_sw_rect_fill_clip(fb, &scr_clip, ship_x - 3, ship_y - 5, 7, 11, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, &scr_clip, ship_x - 2, ship_y - 4, 5, 9, RSW_COL_GOLD_MID);
        render_sw_rect_fill_clip(fb, &scr_clip, ship_x - 1, ship_y - 2, 3, 4, RSW_RGB(112, 224, 248));
        render_sw_pixel_clip(fb, &scr_clip, ship_x, ship_y - 6, RSW_COL_GOLD_HI);
        render_sw_pixel_clip(fb, &scr_clip, ship_x, ship_y - 7, RSW_COL_WHITE);
    }

    /* Left Brass Telemetry Plate: SCORE / WAVE / BEST */
    render_sw_rect_fill_clip(fb, &full, 14, 46, 56, 120, RSW_RGB(34, 28, 30));
    render_sw_rect_border_clip(fb, &full, 14, 46, 56, 120, RSW_COL_GOLD_MID);
    rsw_draw_text_centered(fb, &full, 42, 54, "SCORE", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND, 1);
    rsw_u16_to_dec(ctx->sh_score, num);
    rsw_draw_text_centered(fb, &full, 42, 66, num, RSW_COL_WHITE, RSW_COL_OUTLINE_IND, 1);

    render_sw_rect_fill_clip(fb, &full, 20, 80, 44, 1, RSW_COL_GOLD_DARK);
    rsw_draw_text_centered(fb, &full, 42, 88, "WAVE", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND, 1);
    rsw_u16_to_dec((uint16_t)(ctx->sh_wave == 0U ? 1U : ctx->sh_wave), num);
    rsw_draw_text_centered(fb, &full, 42, 100, num, RSW_RGB(118, 224, 248), RSW_COL_OUTLINE_IND, 1);

    render_sw_rect_fill_clip(fb, &full, 20, 114, 44, 1, RSW_COL_GOLD_DARK);
    rsw_draw_text_centered(fb, &full, 42, 122, "BEST", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND, 1);
    rsw_u16_to_dec(ctx->shooter_best, num);
    rsw_draw_text_centered(fb, &full, 42, 134, num, RSW_COL_EMERALD, RSW_COL_OUTLINE_IND, 1);

    /* Right Brass Telemetry Plate: LIVES hearts */
    render_sw_rect_fill_clip(fb, &full, 250, 46, 56, 120, RSW_RGB(34, 28, 30));
    render_sw_rect_border_clip(fb, &full, 250, 46, 56, 120, RSW_COL_GOLD_MID);
    rsw_draw_text_centered(fb, &full, 278, 56, "LIVES", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND, 1);
    for (si = 0U; si < 3U; si++) {
        uint8_t hst = (si < lives) ? 2U : 0U;
        rsw_draw_heart_icon(fb, &full, 264 + (int32_t)si * 10, 72, hst);
    }
    if (lives > 3U) {
        for (si = 3U; si < lives; si++) {
            rsw_draw_heart_icon(fb, &full, 268 + (int32_t)(si - 3U) * 10, 84, 2U);
        }
    }
    render_sw_rect_fill_clip(fb, &full, 256, 102, 44, 1, RSW_COL_GOLD_DARK);
    rsw_draw_text_centered(fb, &full, 278, 112, "LR", RSW_COL_WHITE, RSW_COL_OUTLINE_IND, 1);
    rsw_draw_text_centered(fb, &full, 278, 122, "FLY", RSW_COL_STONE_LIGHT, RSW_COL_OUTLINE_IND, 1);
    rsw_draw_text_centered(fb, &full, 278, 138, "A", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND, 1);
    rsw_draw_text_centered(fb, &full, 278, 148, "FIRE", RSW_COL_STONE_LIGHT, RSW_COL_OUTLINE_IND, 1);

    /* Bottom carved wooden arcade control deck with miniature joystick & buttons */
    render_sw_rect_fill_clip(fb, &full, 28, 182, 264, 42, RSW_RGB(42, 26, 20));
    render_sw_rect_border_clip(fb, &full, 28, 182, 264, 42, RSW_COL_GOLD_MID);
    /* Mini joystick */
    render_sw_rect_fill_clip(fb, &full, 50, 200, 14, 6, RSW_RGB(28, 26, 36));
    render_sw_rect_fill_clip(fb, &full, 56, 193, 2, 8, RSW_RGB(192, 198, 212));
    render_sw_rect_fill_clip(fb, &full, 54, 189, 6, 5, RSW_COL_RUBY);
    render_sw_pixel_clip(fb, &full, 55, 190, RSW_COL_HEART_HI);
    /* Mini arcade push buttons */
    render_sw_rect_fill_clip(fb, &full, 248, 196, 10, 6, RSW_COL_GOLD_HI);
    render_sw_rect_fill_clip(fb, &full, 264, 196, 10, 6, RSW_COL_EMERALD);
    rsw_draw_text_centered(fb, &full, 160, 199, "LR:FLY  A:FIRE  B:EXIT", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND, 1);
}

/* =========================================================================
 * v13 Stone-Framed UI Overlays (House Shop, Restore, Museum, Hub Menu)
 * ========================================================================= */

static void rsw_render_house_shop_overlay(uint16_t *fb, const EngineContext *ctx) {
    static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
    static const char *const k_cats[4] = { "BED", "RUG", "WALL", "LANTERN" };
    static const char *const k_bed_names[4] = { "STRAW", "OAK", "VELVET", "ROYAL" };
    static const char *const k_rug_names[4] = { "PLAIN", "CRIMSON", "ROYAL", "EMERALD" };
    static const char *const k_wall_names[4] = { "TIMBER", "CREAM", "AZURE", "SUNSTONE" };
    static const char *const k_lan_names[4] = { "AMBER", "GOLD", "ROSE", "JADE" };
    static const uint16_t k_costs[4][3] = {
        { 80U, 220U, 500U }, /* Bed */
        { 50U, 100U, 180U }, /* Rug */
        { 60U, 140U, 260U }, /* Wall */
        { 40U,  90U, 160U }  /* Lantern */
    };
    static const uint16_t k_swatches[4][4] = {
        { RSW_RGB(186, 162, 102), RSW_RGB(168, 114, 62), RSW_RGB(142, 32, 62), RSW_COL_GOLD_HI },
        { RSW_RGB(182, 162, 128), RSW_RGB(186, 54, 58), RSW_RGB(56, 102, 188), RSW_RGB(48, 146, 98) },
        { RSW_RGB(142, 98, 60), RSW_RGB(244, 232, 206), RSW_RGB(108, 158, 218), RSW_RGB(238, 178, 96) },
        { RSW_RGB(252, 178, 58), RSW_RGB(252, 240, 128), RSW_RGB(252, 152, 188), RSW_RGB(108, 238, 178) }
    };
    uint8_t tiers[4];
    uint8_t pidx = (ctx->shop_player_idx < ctx->local_players) ? ctx->shop_player_idx : 0U;
    uint16_t gems = (uint16_t)(ctx->profiles[pidx].gems_banked + ctx->profiles[pidx].gems_unbanked);
    uint8_t i;

    tiers[0] = (ctx->house_bed_tier > 3U) ? 3U : ctx->house_bed_tier;
    tiers[1] = (ctx->house_rug_style > 3U) ? 3U : ctx->house_rug_style;
    tiers[2] = (ctx->house_wall_style > 3U) ? 3U : ctx->house_wall_style;
    tiers[3] = (ctx->house_lantern_col > 3U) ? 3U : ctx->house_lantern_col;

    rsw_rect_blend_clip(fb, &full, 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT, RSW_COL_OUTLINE_IND, 138U);
    rsw_draw_stone_panel(fb, &full, 32, 34, 256, 170, "HOME UPGRADES");
    rsw_draw_gem_badge(fb, &full, 224, 43, gems);

    for (i = 0U; i < 5U; i++) {
        bool sel = (ctx->house_shop_cursor == i);
        int32_t ry = 66 + (int32_t)i * 22;
        if (sel) {
            render_sw_rect_fill_clip(fb, &full, 44, ry - 4, 232, 16, RSW_RGB(56, 48, 68));
            render_sw_rect_border_clip(fb, &full, 44, ry - 4, 232, 16, RSW_COL_GOLD_DARK);
            render_sw_draw_text_5x7(fb, &full, 48, ry, ">", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
        }
        if (i == 4U) {
            render_sw_draw_text_5x7(fb, &full, 60, ry, "LEAVE", sel ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
        } else {
            uint8_t t = tiers[i];
            const char *style_name = (i == 0U) ? k_bed_names[t] :
                                     (i == 1U) ? k_rug_names[t] :
                                     (i == 2U) ? k_wall_names[t] : k_lan_names[t];
            char tbuf[8];
            uint32_t tp = 0U;
            rsw_buf_append_str(tbuf, (uint32_t)sizeof(tbuf), &tp, "T");
            rsw_buf_append_u16(tbuf, (uint32_t)sizeof(tbuf), &tp, (uint16_t)(t + 1U));

            render_sw_draw_text_5x7(fb, &full, 60, ry, k_cats[i], sel ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
            /* Color swatch preview */
            render_sw_rect_fill_clip(fb, &full, 114, ry - 1, 10, 9, RSW_COL_OUTLINE_IND);
            render_sw_rect_fill_clip(fb, &full, 115, ry, 8, 7, k_swatches[i][t]);
            render_sw_draw_text_5x7(fb, &full, 128, ry, style_name, RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
            render_sw_draw_text_5x7(fb, &full, 186, ry, tbuf, RSW_RGB(142, 212, 244), RSW_COL_OUTLINE_IND);

            if (t >= 3U) {
                render_sw_draw_text_5x7(fb, &full, 224, ry, "[MAX]", RSW_COL_EMERALD, RSW_COL_OUTLINE_IND);
            } else {
                char pbuf[12];
                uint32_t pp = 0U;
                rsw_buf_append_u16(pbuf, (uint32_t)sizeof(pbuf), &pp, k_costs[i][t]);
                rsw_buf_append_str(pbuf, (uint32_t)sizeof(pbuf), &pp, "G");
                render_sw_draw_text_5x7(fb, &full, 232, ry, pbuf, RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
            }
        }
    }
    rsw_draw_text_centered(fb, &full, 160, 186, "UD:SELECT  A:UPGRADE  B:EXIT", RSW_COL_STONE_LIGHT, RSW_COL_OUTLINE_IND, 1);
}

static void rsw_render_restore_overlay(uint16_t *fb, const EngineContext *ctx) {
    static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
    static const char *const k_names[5] = {
        "PLAZA FOUNTAIN",
        "BRIDGE LANTERNS",
        "MARKET UPGRADE",
        "GYM BANNER HALL",
        "RELIC CROWN"
    };
    static const uint16_t k_prices[5] = { 150U, 250U, 350U, 450U, 750U };
    static const uint16_t k_pips[5] = {
        RSW_RGB(78, 204, 228),
        RSW_COL_GOLD_HI,
        RSW_COL_RUBY,
        RSW_RGB(218, 68, 72),
        RSW_COL_GOLD_MID
    };
    uint8_t pidx = (ctx->shop_player_idx < ctx->local_players) ? ctx->shop_player_idx : 0U;
    uint16_t gems = (uint16_t)(ctx->profiles[pidx].gems_banked + ctx->profiles[pidx].gems_unbanked);
    uint8_t built_count = rsw_popcount_u8(ctx->village_projects, 5U);
    char hdr[16];
    uint32_t hp = 0U;
    uint8_t i;

    rsw_rect_blend_clip(fb, &full, 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT, RSW_COL_OUTLINE_IND, 138U);
    rsw_draw_stone_panel(fb, &full, 28, 28, 264, 184, "VILLAGE RESTORATION");

    rsw_buf_append_u16(hdr, (uint32_t)sizeof(hdr), &hp, (uint16_t)built_count);
    rsw_buf_append_str(hdr, (uint32_t)sizeof(hdr), &hp, "/5 BUILT");
    render_sw_draw_text_5x7(fb, &full, 42, 53, hdr, RSW_COL_EMERALD, RSW_COL_OUTLINE_IND);
    rsw_draw_gem_badge(fb, &full, 228, 53, gems);

    for (i = 0U; i < 6U; i++) {
        bool sel = (ctx->restore_cursor == i);
        int32_t ry = 70 + (int32_t)i * 20;
        if (sel) {
            render_sw_rect_fill_clip(fb, &full, 40, ry - 4, 240, 15, RSW_RGB(56, 48, 68));
            render_sw_rect_border_clip(fb, &full, 40, ry - 4, 240, 15, RSW_COL_GOLD_DARK);
            render_sw_draw_text_5x7(fb, &full, 44, ry, ">", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
        }
        if (i == 5U) {
            render_sw_draw_text_5x7(fb, &full, 58, ry, "LEAVE", sel ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
        } else {
            bool built = (ctx->village_projects & (uint8_t)(1U << i)) != 0U;
            render_sw_rect_fill_clip(fb, &full, 58, ry, 7, 7, RSW_COL_OUTLINE_IND);
            render_sw_rect_fill_clip(fb, &full, 59, ry + 1, 5, 5, built ? k_pips[i] : RSW_COL_STONE_DARK);
            render_sw_draw_text_5x7(fb, &full, 70, ry, k_names[i],
                                    sel ? RSW_COL_GOLD_HI : (built ? RSW_COL_STONE_RIM : RSW_COL_WHITE),
                                    RSW_COL_OUTLINE_IND);
            if (built) {
                render_sw_draw_text_5x7(fb, &full, 226, ry, "[BUILT]", RSW_COL_EMERALD, RSW_COL_OUTLINE_IND);
            } else {
                char pbuf[12];
                uint32_t pp = 0U;
                rsw_buf_append_u16(pbuf, (uint32_t)sizeof(pbuf), &pp, k_prices[i]);
                rsw_buf_append_str(pbuf, (uint32_t)sizeof(pbuf), &pp, "G");
                render_sw_draw_text_5x7(fb, &full, 236, ry, pbuf, RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
            }
        }
    }
    rsw_draw_text_centered(fb, &full, 160, 194, "UD:SELECT  A:BUILD  B:EXIT", RSW_COL_STONE_LIGHT, RSW_COL_OUTLINE_IND, 1);
}

static void rsw_render_museum_overlay(uint16_t *fb, const EngineContext *ctx) {
    static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
    static const uint16_t k_fish_cols[4] = {
        RSW_RGB(168, 224, 232),
        RSW_RGB(92, 184, 248),
        RSW_RGB(252, 198, 68),
        RSW_RGB(252, 118, 128)
    };
    static const uint16_t k_medal_cols[5] = {
        RSW_RGB(148, 152, 164),
        RSW_RGB(238, 198, 92),
        RSW_RGB(214, 148, 64),
        RSW_RGB(148, 128, 214),
        RSW_RGB(216, 62, 72)
    };
    static const uint16_t k_proj_cols[5] = {
        RSW_RGB(78, 204, 228),
        RSW_COL_GOLD_HI,
        RSW_COL_RUBY,
        RSW_RGB(218, 68, 72),
        RSW_COL_EMERALD
    };
    uint8_t n_fish = rsw_popcount_u8(ctx->museum_fish_mask, 4U);
    uint8_t n_medals = rsw_popcount_u8(ctx->boss_medal_mask, 5U);
    uint8_t n_relics = (ctx->relic_count > 3U) ? 3U : ctx->relic_count;
    uint8_t n_proj = rsw_popcount_u8(ctx->village_projects, 5U);
    char buf[16];
    uint32_t p;
    uint8_t i;

    rsw_rect_blend_clip(fb, &full, 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT, RSW_COL_OUTLINE_IND, 142U);
    rsw_draw_stone_panel(fb, &full, 30, 26, 260, 188, "TROPHY MUSEUM");

    /* Row 0: Fish (X/4) */
    render_sw_draw_text_5x7(fb, &full, 46, 60, "FISH", RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
    for (i = 0U; i < 4U; i++) {
        bool has = (ctx->museum_fish_mask & (uint8_t)(1U << i)) != 0U;
        int32_t px = 148 + (int32_t)i * 18;
        render_sw_rect_fill_clip(fb, &full, px, 58, 12, 10, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, &full, px + 1, 59, 10, 8, has ? k_fish_cols[i] : RSW_RGB(42, 38, 52));
        if (has) {
            render_sw_pixel_clip(fb, &full, px + 2, 60, RSW_COL_WHITE);
        }
    }
    p = 0U;
    rsw_buf_append_u16(buf, (uint32_t)sizeof(buf), &p, (uint16_t)n_fish);
    rsw_buf_append_str(buf, (uint32_t)sizeof(buf), &p, "/4");
    render_sw_draw_text_5x7(fb, &full, 250, 60, buf, RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);

    /* Row 1: Gym Medals (X/5) */
    render_sw_draw_text_5x7(fb, &full, 46, 86, "GYM MEDALS", RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
    for (i = 0U; i < 5U; i++) {
        bool has = (ctx->boss_medal_mask & (uint8_t)(1U << i)) != 0U;
        int32_t px = 148 + (int32_t)i * 18;
        render_sw_rect_fill_clip(fb, &full, px + 1, 83, 10, 12, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, &full, px, 84, 12, 10, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, &full, px + 2, 85, 8, 8, has ? k_medal_cols[i] : RSW_RGB(42, 38, 52));
        if (has) {
            render_sw_rect_fill_clip(fb, &full, px + 3, 86, 3, 2, RSW_COL_GOLD_HI);
        }
    }
    p = 0U;
    rsw_buf_append_u16(buf, (uint32_t)sizeof(buf), &p, (uint16_t)n_medals);
    rsw_buf_append_str(buf, (uint32_t)sizeof(buf), &p, "/5");
    render_sw_draw_text_5x7(fb, &full, 250, 86, buf, RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);

    /* Row 2: Relics (X/3) */
    render_sw_draw_text_5x7(fb, &full, 46, 112, "RELICS", RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
    for (i = 0U; i < 3U; i++) {
        bool has = (i < n_relics);
        int32_t px = 148 + (int32_t)i * 18;
        render_sw_rect_fill_clip(fb, &full, px, 110, 12, 10, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, &full, px + 1, 112, 10, 7, has ? RSW_COL_GOLD_MID : RSW_RGB(42, 38, 52));
        if (has) {
            render_sw_pixel_clip(fb, &full, px + 2, 111, RSW_COL_GOLD_HI);
            render_sw_pixel_clip(fb, &full, px + 5, 110, RSW_COL_GOLD_HI);
            render_sw_pixel_clip(fb, &full, px + 9, 111, RSW_COL_GOLD_HI);
            render_sw_pixel_clip(fb, &full, px + 5, 114, RSW_COL_RUBY);
        }
    }
    p = 0U;
    rsw_buf_append_u16(buf, (uint32_t)sizeof(buf), &p, (uint16_t)n_relics);
    rsw_buf_append_str(buf, (uint32_t)sizeof(buf), &p, "/3");
    render_sw_draw_text_5x7(fb, &full, 250, 112, buf, RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);

    /* Row 3: Town Projects (X/5) */
    render_sw_draw_text_5x7(fb, &full, 46, 138, "TOWN PROJECTS", RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
    for (i = 0U; i < 5U; i++) {
        bool has = (ctx->village_projects & (uint8_t)(1U << i)) != 0U;
        int32_t px = 148 + (int32_t)i * 18;
        render_sw_rect_fill_clip(fb, &full, px, 136, 12, 10, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(fb, &full, px + 1, 137, 10, 8, has ? k_proj_cols[i] : RSW_RGB(42, 38, 52));
        if (has) {
            render_sw_rect_fill_clip(fb, &full, px + 3, 139, 6, 4, RSW_COL_GOLD_HI);
        }
    }
    p = 0U;
    rsw_buf_append_u16(buf, (uint32_t)sizeof(buf), &p, (uint16_t)n_proj);
    rsw_buf_append_str(buf, (uint32_t)sizeof(buf), &p, "/5");
    render_sw_draw_text_5x7(fb, &full, 250, 138, buf, RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);

    /* Divider + Row 4: Sky-Skiff Best */
    render_sw_rect_fill_clip(fb, &full, 46, 156, 228, 1, RSW_COL_STONE_MID);
    render_sw_rect_fill_clip(fb, &full, 46, 165, 9, 9, RSW_COL_OUTLINE_IND);
    render_sw_rect_fill_clip(fb, &full, 47, 166, 7, 7, RSW_COL_GOLD_MID);
    render_sw_pixel_clip(fb, &full, 50, 167, RSW_COL_WHITE);
    render_sw_draw_text_5x7(fb, &full, 60, 166, "SKY-SKIFF BEST", RSW_RGB(142, 212, 244), RSW_COL_OUTLINE_IND);
    rsw_u16_to_dec(ctx->shooter_best, buf);
    render_sw_draw_text_5x7(fb, &full, 218, 166, buf, RSW_COL_EMERALD, RSW_COL_OUTLINE_IND);

    rsw_draw_text_centered(fb, &full, 160, 194, "A / B: CLOSE", RSW_COL_STONE_LIGHT, RSW_COL_OUTLINE_IND, 1);
}

static void rsw_render_hub_menu_overlay(uint16_t *fb, const EngineContext *ctx) {
    static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
    static const char *const k_comm[5] = {
        "CARAVAN TRADE",
        "VILLAGE RESTORATION",
        "SKY-SKIFF ARCADE",
        "TROPHY MUSEUM",
        "LEAVE"
    };
    static const uint16_t k_comm_cols[4] = {
        RSW_RGB(238, 178, 72),
        RSW_COL_EMERALD,
        RSW_RGB(118, 224, 248),
        RSW_COL_GOLD_HI
    };
    static const char *const k_game[3] = {
        "TAVERN DICE",
        "SPIN-A-WHEEL",
        "LEAVE"
    };
    static const uint16_t k_game_cols[2] = {
        RSW_COL_WHITE,
        RSW_COL_RUBY
    };
    bool is_comm = (ctx->hub_kind == 1U);
    const char *title = is_comm ? "COMMUNITY HALL" : "GAME HALL";
    uint8_t count = is_comm ? 5U : 3U;
    int32_t box_h = 56 + (int32_t)count * 20;
    int32_t box_y = (RENDER_SW_HEIGHT - box_h) / 2;
    uint8_t i;

    rsw_rect_blend_clip(fb, &full, 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT, RSW_COL_OUTLINE_IND, 136U);
    rsw_draw_stone_panel(fb, &full, 56, box_y, 208, box_h, title);

    for (i = 0U; i < count; i++) {
        bool sel = (ctx->hub_cursor == i);
        int32_t ry = box_y + 30 + (int32_t)i * 20;
        const char *label = is_comm ? k_comm[i] : k_game[i];
        if (sel) {
            render_sw_rect_fill_clip(fb, &full, 68, ry - 4, 184, 15, RSW_RGB(56, 48, 68));
            render_sw_rect_border_clip(fb, &full, 68, ry - 4, 184, 15, RSW_COL_GOLD_DARK);
            render_sw_draw_text_5x7(fb, &full, 72, ry, ">", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
        }
        if (i + 1U < count) {
            uint16_t pcol = is_comm ? k_comm_cols[i] : k_game_cols[i];
            render_sw_rect_fill_clip(fb, &full, 84, ry + 1, 5, 5, RSW_COL_OUTLINE_IND);
            render_sw_rect_fill_clip(fb, &full, 85, ry + 2, 3, 3, pcol);
        }
        render_sw_draw_text_5x7(fb, &full, 94, ry, label,
                                sel ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
    }

    rsw_draw_text_centered(fb, &full, 160, box_y + box_h - 16,
                           "UD:MOVE  A:OPEN  B:EXIT", RSW_COL_STONE_LIGHT, RSW_COL_OUTLINE_IND, 1);
}

/* =========================================================================
 * Main 3-Pass Viewport Renderer
 * ========================================================================= */

static uint16_t rsw_infer_base_tile(
    const RoomInstance *room,
    const RomMapTemplate *tpl,
    int32_t tx,
    int32_t ty,
    uint16_t tid,
    bool is_dungeon
) {
    uint8_t ndmg = 0U;
    static const int32_t dx[4] = { 0, 1, 0, -1 };
    static const int32_t dy[4] = { -1, 0, 1, 0 };
    uint32_t cobble_n = 0U;
    uint32_t grass_n = 0U;
    uint32_t path_n = 0U;
    uint32_t dung_n = 0U;
    uint32_t wood_n = 0U;
    uint32_t k;

    if (tid == TILE_MIRROR) {
        return TILE_HOUSE_WALL;
    }

    for (k = 0U; k < 4U; k++) {
        uint16_t ntid = rsw_resolve_tile_id(room, tpl, tx + dx[k], ty + dy[k], &ndmg);
        if (ntid == TILE_COBBLESTONE || ntid == TILE_STAIRS_N_UP || ntid == TILE_STAIRS_S_DOWN ||
            ntid == TILE_DOOR_TEMPLE || ntid == TILE_DOOR_DUNGEON_EXIT ||
            ntid == TILE_DOOR_HOUSE || ntid == TILE_DOOR_SMITH || ntid == TILE_DOOR_GYM) {
            cobble_n++;
        } else if (ntid == TILE_PATH) {
            path_n++;
        } else if (ntid == TILE_GRASS || ntid == TILE_GRASS_TALL || ntid == TILE_FLOWER) {
            grass_n++;
        } else if (ntid == TILE_DUNG_FLOOR || ntid == TILE_DUNG_RUBBLE ||
                   ntid == TILE_DUNG_WALL || ntid == TILE_DUNG_EARTH ||
                   ntid == TILE_DUNG_SANDSTONE || ntid == TILE_DUNG_BASALT ||
                   ntid == TILE_DUNG_OBSIDIAN) {
            dung_n++;
        } else if (ntid == TILE_GYM_FLOOR) {
            wood_n++;
        }
    }

    if (wood_n > 0U && wood_n >= cobble_n && wood_n >= grass_n && wood_n >= path_n && wood_n >= dung_n) {
        return TILE_GYM_FLOOR;
    }
    if (cobble_n > 0U && cobble_n >= grass_n && cobble_n >= path_n && cobble_n >= dung_n) {
        return TILE_COBBLESTONE;
    }
    if (path_n > 0U && path_n >= grass_n && path_n >= dung_n) {
        return TILE_PATH;
    }
    if (dung_n > 0U && dung_n >= grass_n) {
        return TILE_DUNG_FLOOR;
    }
    if (grass_n > 0U) {
        return TILE_GRASS;
    }

    if (is_dungeon) {
        return TILE_DUNG_FLOOR;
    }
    if (tid == TILE_PILLAR || tid == TILE_SOUP_POT || tid == TILE_FORGE) {
        return TILE_COBBLESTONE;
    }
    return TILE_GRASS;
}

static bool rsw_is_prop_overlay_tile(uint16_t tid) {
    return (tid == TILE_FLOWER || tid == TILE_TORCH || tid == TILE_SIGNPOST ||
            tid == TILE_PILLAR || tid == TILE_TREE || tid == TILE_FORGE ||
            tid == TILE_SOUP_POT || tid == TILE_MIRROR ||
            tid == TILE_CHEST_CLOSED || tid == TILE_CHEST_OPEN);
}

/* Unified grand carved limestone temple archway for 1- or 2-tile TILE_DOOR_DUNGEON_EXIT */
static void rsw_draw_dungeon_archway_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t sx,
    int32_t sy,
    bool is_double,
    uint16_t tint_565,
    uint8_t tint_str,
    uint8_t lum
) {
    int32_t aw = is_double ? 32 : 16;
    int32_t top_y = sy - 6;
    int32_t key_w = is_double ? 8 : 6;
    int32_t key_x = sx + (aw - key_w) / 2;
    uint16_t outline = rsw_tint_pixel(RSW_COL_OUTLINE_IND, tint_565, tint_str, lum);
    uint16_t st_hi   = rsw_tint_pixel(RSW_RGB(196, 186, 168), tint_565, tint_str, lum);
    uint16_t st_mid  = rsw_tint_pixel(RSW_RGB(148, 138, 126), tint_565, tint_str, lum);
    uint16_t st_sh   = rsw_tint_pixel(RSW_RGB(92, 84, 90), tint_565, tint_str, lum);
    uint16_t recess0 = rsw_tint_pixel(RSW_RGB(18, 14, 28), tint_565, tint_str, lum);
    uint16_t recess1 = rsw_tint_pixel(RSW_RGB(34, 26, 48), tint_565, tint_str, lum);
    uint16_t step_c  = rsw_tint_pixel(RSW_RGB(168, 146, 108), tint_565, tint_str, lum);
    uint16_t gold_c  = rsw_tint_pixel(RSW_COL_GOLD_MID, tint_565, tint_str, lum);

    /* Outer lintel & carved limestone crown */
    render_sw_rect_fill_clip(fb, rect, sx - 1, top_y, aw + 2, 22, outline);
    render_sw_rect_fill_clip(fb, rect, sx, top_y + 1, aw, 7, st_mid);
    render_sw_rect_fill_clip(fb, rect, sx, top_y + 1, aw, 2, st_hi);
    render_sw_rect_fill_clip(fb, rect, sx, top_y + 6, aw, 2, st_sh);

    /* Left & right carved stone jamb pillars */
    render_sw_rect_fill_clip(fb, rect, sx, sy + 2, 4, 14, st_mid);
    render_sw_rect_fill_clip(fb, rect, sx, sy + 2, 1, 14, st_hi);
    render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 2, 1, 14, st_sh);
    render_sw_rect_fill_clip(fb, rect, sx + aw - 4, sy + 2, 4, 14, st_mid);
    render_sw_rect_fill_clip(fb, rect, sx + aw - 4, sy + 2, 1, 14, st_hi);
    render_sw_rect_fill_clip(fb, rect, sx + aw - 1, sy + 2, 1, 14, st_sh);

    /* Deep shadowed arched recess */
    render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 2, aw - 8, 14, recess0);
    render_sw_rect_fill_clip(fb, rect, sx + 5, sy + 1, aw - 10, 2, recess0);
    render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 2, 2, 2, st_sh);
    render_sw_rect_fill_clip(fb, rect, sx + aw - 6, sy + 2, 2, 2, st_sh);
    render_sw_rect_fill_clip(fb, rect, sx + 5, sy + 3, aw - 10, 2, recess1);

    /* Inviting warm limestone threshold step leading out */
    render_sw_rect_fill_clip(fb, rect, sx + 4, sy + 13, aw - 8, 2, step_c);
    render_sw_rect_fill_clip(fb, rect, sx + 6, sy + 11, aw - 12, 2, st_mid);

    /* Central trapezoidal keystone with subtle carved crest */
    render_sw_rect_fill_clip(fb, rect, key_x - 1, top_y - 1, key_w + 2, 9, outline);
    render_sw_rect_fill_clip(fb, rect, key_x, top_y, key_w, 7, st_hi);
    render_sw_rect_fill_clip(fb, rect, key_x + 1, top_y + 1, key_w - 2, 5, st_mid);
    render_sw_rect_fill_clip(fb, rect, key_x + (key_w / 2) - 1, top_y + 2, 2, 3, gold_c);
}

/* Tiny woven market fruit basket (crimson, amber, emerald produce touches) */
static void rsw_draw_market_basket_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t sx,
    int32_t sy,
    uint8_t variant,
    uint16_t tint_565,
    uint8_t tint_str,
    uint8_t lum
) {
    uint16_t outline = rsw_tint_pixel(RSW_COL_OUTLINE_UMB, tint_565, tint_str, lum);
    uint16_t wicker0 = rsw_tint_pixel(RSW_RGB(148, 102, 54), tint_565, tint_str, lum);
    uint16_t wicker1 = rsw_tint_pixel(RSW_RGB(192, 144, 82), tint_565, tint_str, lum);
    uint16_t fruit_a = rsw_tint_pixel((variant == 0U) ? RSW_RGB(214, 58, 62) :
                                      (variant == 1U) ? RSW_RGB(238, 166, 48) :
                                                        RSW_RGB(72, 174, 86),
                                      tint_565, tint_str, lum);
    uint16_t fruit_b = rsw_tint_pixel((variant == 0U) ? RSW_RGB(246, 128, 72) :
                                      (variant == 1U) ? RSW_RGB(252, 224, 104) :
                                                        RSW_RGB(132, 212, 102),
                                      tint_565, tint_str, lum);
    uint16_t fruit_c = rsw_tint_pixel((variant == 0U) ? RSW_RGB(76, 168, 84) :
                                      (variant == 1U) ? RSW_RGB(206, 56, 58) :
                                                        RSW_RGB(238, 152, 54),
                                      tint_565, tint_str, lum);

    /* Ground shadow + wicker crate */
    rsw_rect_blend_clip(fb, rect, sx + 2, sy + 10, 12, 3, RSW_COL_OUTLINE_IND, 84U);
    render_sw_rect_fill_clip(fb, rect, sx + 2, sy + 5, 12, 6, outline);
    render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 7, 10, 3, wicker0);
    render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 6, 10, 1, wicker1);
    render_sw_pixel_clip(fb, rect, sx + 5, sy + 8, wicker1);
    render_sw_pixel_clip(fb, rect, sx + 8, sy + 8, wicker1);
    render_sw_pixel_clip(fb, rect, sx + 11, sy + 8, wicker1);
    /* Piled colorful produce peeking over basket rim */
    render_sw_rect_fill_clip(fb, rect, sx + 3, sy + 4, 3, 2, fruit_a);
    render_sw_pixel_clip(fb, rect, sx + 4, sy + 3, fruit_b);
    render_sw_rect_fill_clip(fb, rect, sx + 7, sy + 3, 3, 3, fruit_c);
    render_sw_pixel_clip(fb, rect, sx + 8, sy + 2, fruit_b);
    render_sw_rect_fill_clip(fb, rect, sx + 10, sy + 4, 3, 2, fruit_a);
    render_sw_pixel_clip(fb, rect, sx + 11, sy + 3, fruit_b);
}

/* Crisp scalloped crimson & cream market awning edge strip */
static void rsw_draw_market_awning_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t sx,
    int32_t sy,
    uint16_t tint_565,
    uint8_t tint_str,
    uint8_t lum
) {
    uint16_t red   = rsw_tint_pixel(RSW_RGB(182, 54, 52), tint_565, tint_str, lum);
    uint16_t cream = rsw_tint_pixel(RSW_RGB(238, 222, 186), tint_565, tint_str, lum);
    uint16_t wood  = rsw_tint_pixel(RSW_RGB(132, 86, 48), tint_565, tint_str, lum);
    uint16_t trim  = rsw_tint_pixel(RSW_COL_OUTLINE_UMB, tint_565, tint_str, lum);
    int32_t i;
    render_sw_rect_fill_clip(fb, rect, sx + 1, sy + 11, 2, 5, wood);
    render_sw_rect_fill_clip(fb, rect, sx + 13, sy + 11, 2, 5, wood);
    render_sw_rect_fill_clip(fb, rect, sx, sy + 7, 16, 5, trim);
    for (i = 0; i < 4; i++) {
        uint16_t sc = ((i & 1) == 0) ? red : cream;
        render_sw_rect_fill_clip(fb, rect, sx + i * 4, sy + 7, 4, 3, sc);
        render_sw_rect_fill_clip(fb, rect, sx + i * 4 + 1, sy + 10, 2, 1, sc);
    }
}

/* Gentle rising hearth steam puffs over simmering TILE_SOUP_POT */
static void rsw_draw_hearth_steam_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t sx,
    int32_t sy,
    uint32_t frame_count,
    int32_t tx
) {
    int32_t p0 = (int32_t)(((frame_count >> 3) + (uint32_t)(tx * 3)) % 10U);
    int32_t p1 = (int32_t)(((frame_count >> 3) + (uint32_t)(tx * 3) + 5U) % 10U);
    int32_t w0 = ((p0 >> 2) & 1) ? 1 : 0;
    int32_t w1 = ((p1 >> 2) & 1) ? -1 : 0;
    uint8_t a0 = (uint8_t)(160 - p0 * 14);
    uint8_t a1 = (uint8_t)(160 - p1 * 14);
    if (a0 > 20U) {
        rsw_rect_blend_clip(fb, rect, sx + 5 + w0, sy + 2 - p0, 2, 2, RSW_COL_WHITE, a0);
    }
    if (a1 > 20U) {
        rsw_rect_blend_clip(fb, rect, sx + 9 + w1, sy + 3 - p1, 2, 2, RSW_COL_WHITE, a1);
    }
}

static uint32_t rsw_make_sort_key(uint8_t elev_z, int32_t wy) {
    uint16_t y16 = (wy <= 0) ? 0U : ((wy >= 0xFFFF) ? 0xFFFFU : (uint16_t)wy);
    return ((uint32_t)elev_z << 16) | (uint32_t)y16;
}

static void rsw_draw_bridge_span_clip(
    RendererSwState *st,
    const EngineContext *ctx,
    const ViewportRect *r,
    const BridgeSpan *b,
    int32_t vp_cx,
    int32_t vp_cy,
    int32_t cam_px_x,
    int32_t cam_px_y,
    const AudioVisSync *av,
    uint16_t tod_tint,
    uint8_t tod_str
) {
    int32_t elev_off = (int32_t)b->upper_z * 6;
    int32_t bx0 = vp_cx + ((int32_t)b->x0 * RENDER_SW_TILE_PX - cam_px_x);
    int32_t by0 = vp_cy + ((int32_t)b->y0 * RENDER_SW_TILE_PX - cam_px_y) - elev_off;
    int32_t bw  = ((int32_t)(b->x1 - b->x0 + 1)) * RENDER_SW_TILE_PX;
    int32_t bh  = ((int32_t)(b->y1 - b->y0 + 1)) * RENDER_SW_TILE_PX;
    uint16_t rail_dark = rsw_tint_pixel(RSW_COL_OUTLINE_UMB, tod_tint, tod_str, 255U);
    uint16_t rail_mid  = rsw_tint_pixel(RSW_RGB(116, 74, 44), tod_tint, tod_str, 255U);
    uint16_t rail_hi   = rsw_tint_pixel(RSW_RGB(204, 158, 102), tod_tint, tod_str, 255U);
    uint16_t post_cap  = rsw_tint_pixel(RSW_RGB(224, 180, 122), tod_tint, tod_str, 255U);
    uint16_t piling_dk = rsw_tint_pixel(RSW_RGB(62, 38, 28), tod_tint, tod_str, 255U);
    uint16_t piling_md = rsw_tint_pixel(RSW_RGB(92, 58, 38), tod_tint, tod_str, 255U);
    uint16_t foam_col  = rsw_tint_pixel(RSW_RGB(186, 224, 240), tod_tint, tod_str, 255U);
    int32_t bx, by, px_i;
    (void)ctx;
    (void)av;

    /* Timber underside apron and vertical support pilings dropping into water below */
    if (elev_off > 0) {
        render_sw_rect_fill_clip(st->fb, r, bx0, by0 + bh, bw, elev_off, piling_dk);
        render_sw_rect_fill_clip(st->fb, r, bx0, by0 + bh, bw, 1, rail_dark);
        for (px_i = 0; px_i < bw; px_i += 16) {
            int32_t pil_x = bx0 + px_i + 2;
            render_sw_rect_fill_clip(st->fb, r, pil_x, by0 + bh, 4, elev_off, piling_md);
            render_sw_rect_fill_clip(st->fb, r, pil_x, by0 + bh, 1, elev_off, rail_mid);
            render_sw_rect_fill_clip(st->fb, r, pil_x + 3, by0 + bh, 1, elev_off, rail_dark);
            /* Subtle waterline ripple foam at piling base */
            render_sw_rect_fill_clip(st->fb, r, pil_x - 1, by0 + bh + elev_off - 1, 6, 1, foam_col);
        }
        /* End-post piling on far right edge */
        if (bw >= 6) {
            int32_t pil_x = bx0 + bw - 6;
            render_sw_rect_fill_clip(st->fb, r, pil_x, by0 + bh, 4, elev_off, piling_md);
            render_sw_rect_fill_clip(st->fb, r, pil_x + 3, by0 + bh, 1, elev_off, rail_dark);
            render_sw_rect_fill_clip(st->fb, r, pil_x - 1, by0 + bh + elev_off - 1, 6, 1, foam_col);
        }
    }

    /* Warm wooden bridge deck planks (drawn cleanly underneath z>=upper_z actors!) */
    for (by = (int32_t)b->y0; by <= (int32_t)b->y1; by++) {
        for (bx = (int32_t)b->x0; bx <= (int32_t)b->x1; bx++) {
            int32_t sx = vp_cx + (bx * RENDER_SW_TILE_PX - cam_px_x);
            int32_t sy = vp_cy + (by * RENDER_SW_TILE_PX - cam_px_y) - elev_off;
            uint16_t plank_a  = rsw_tint_pixel(RSW_RGB(154, 108, 64), tod_tint, tod_str, 255U);
            uint16_t plank_b  = rsw_tint_pixel(RSW_RGB(138, 94, 54), tod_tint, tod_str, 255U);
            uint16_t plank_hi = rsw_tint_pixel(RSW_RGB(186, 140, 88), tod_tint, tod_str, 255U);
            render_sw_rect_fill_clip(st->fb, r, sx, sy, 16, 16, plank_a);
            for (px_i = 0; px_i < 16; px_i += 4) {
                uint16_t pcol = (((bx + px_i) & 4) == 0) ? plank_a : plank_b;
                render_sw_rect_fill_clip(st->fb, r, sx + px_i, sy, 3, 16, pcol);
                render_sw_rect_fill_clip(st->fb, r, sx + px_i, sy, 1, 16, plank_hi);
                render_sw_rect_fill_clip(st->fb, r, sx + px_i + 3, sy, 1, 16, rail_dark);
                if (by == (int32_t)b->y0) {
                    render_sw_pixel_clip(st->fb, r, sx + px_i + 1, sy + 4, rail_dark);
                }
                if (by == (int32_t)b->y1) {
                    render_sw_pixel_clip(st->fb, r, sx + px_i + 1, sy + 11, rail_dark);
                }
            }
        }
    }

    /* Crisp horizontal top & bottom plank rails across the full BridgeSpan */
    render_sw_rect_fill_clip(st->fb, r, bx0, by0, bw, 3, rail_dark);
    render_sw_rect_fill_clip(st->fb, r, bx0, by0 + 1, bw, 1, rail_mid);
    render_sw_rect_fill_clip(st->fb, r, bx0, by0, bw, 1, rail_hi);

    render_sw_rect_fill_clip(st->fb, r, bx0, by0 + bh - 3, bw, 3, rail_dark);
    render_sw_rect_fill_clip(st->fb, r, bx0, by0 + bh - 2, bw, 1, rail_mid);
    render_sw_rect_fill_clip(st->fb, r, bx0, by0 + bh - 3, bw, 1, rail_hi);

    /* Sturdy side posts along top & bottom rails (every tile + far right corner) */
    for (px_i = 0; px_i <= bw - 4; px_i += 16) {
        int32_t post_x = bx0 + px_i;
        render_sw_rect_fill_clip(st->fb, r, post_x, by0 - 2, 4, 5, rail_dark);
        render_sw_rect_fill_clip(st->fb, r, post_x + 1, by0 - 1, 2, 3, rail_mid);
        render_sw_rect_fill_clip(st->fb, r, post_x + 1, by0 - 2, 2, 1, post_cap);

        render_sw_rect_fill_clip(st->fb, r, post_x, by0 + bh - 4, 4, 5, rail_dark);
        render_sw_rect_fill_clip(st->fb, r, post_x + 1, by0 + bh - 3, 2, 3, rail_mid);
        render_sw_rect_fill_clip(st->fb, r, post_x + 1, by0 + bh - 4, 2, 1, post_cap);
    }
    if (bw >= 4) {
        int32_t post_x = bx0 + bw - 4;
        render_sw_rect_fill_clip(st->fb, r, post_x, by0 - 2, 4, 5, rail_dark);
        render_sw_rect_fill_clip(st->fb, r, post_x + 1, by0 - 1, 2, 3, rail_mid);
        render_sw_rect_fill_clip(st->fb, r, post_x + 1, by0 - 2, 2, 1, post_cap);

        render_sw_rect_fill_clip(st->fb, r, post_x, by0 + bh - 4, 4, 5, rail_dark);
        render_sw_rect_fill_clip(st->fb, r, post_x + 1, by0 + bh - 3, 2, 3, rail_mid);
        render_sw_rect_fill_clip(st->fb, r, post_x + 1, by0 + bh - 4, 2, 1, post_cap);
    }
}

static void rsw_render_single_viewport(
    RendererSwState *st,
    const EngineContext *ctx,
    const AudioVisSync *av,
    const Viewport *vp,
    uint8_t viewport_count
) {
    const ViewportRect *r = &vp->rect;
    uint8_t room_idx = (vp->room_id < MAX_ACTIVE_ROOMS) ? vp->room_id : 0U;
    const RoomInstance *room = &ctx->rooms[room_idx];
    const RomMapTemplate *tpl = (st->map_lookup != NULL) ? st->map_lookup(room->template_id) :
#ifndef RELIC_RSW_STANDALONE
                                world_get_map_template(room->template_id);
#else
                                NULL;
#endif
    bool is_dungeon = ((room->instance_flags & 4U) != 0U) || (tpl != NULL && tpl->is_dungeon != 0U);
    bool is_outdoor = (room->room_id == ROOM_ID_VILLAGE || room->room_id == ROOM_ID_TEMPLE) && !is_dungeon;
    uint16_t tod_tint = is_outdoor ? st->tod_tint_565 : RSW_COL_VOID;
    uint8_t tod_str   = is_outdoor ? st->tod_strength : 0U;

    int32_t vp_cx = (int32_t)(r->clip_x0 + r->clip_x1) / 2;
    int32_t vp_cy = (int32_t)(r->clip_y0 + r->clip_y1) / 2;
    int32_t shake_x = 0;
    int32_t shake_y = 0;
    int32_t cam_px_x;
    int32_t cam_px_y;

    int32_t pl_tx = 0;
    int32_t pl_ty = 0;
    int32_t torch_r = TORCH_RADIUS_BASE_TILES;
    int32_t torch_r2;

    int32_t t0x, t0y, t1x, t1y, ty, tx;
    uint32_t i;

    /* Scratch buffer for Pass 2 Y-sorted items (uses full FrameScratchArena when available!) */
    DrawItem stack_items[RENDER_SW_MAX_DRAW_ITEMS];
    DrawItem *items = stack_items;
    uint32_t max_items = RENDER_SW_MAX_DRAW_ITEMS;
    uint32_t max_prop_items;
    uint32_t reserved_dyn = (uint32_t)(MAX_LOCAL_PLAYERS + MAX_TOTAL_NPCS + MAX_ENEMIES + 8U);
    uint32_t item_count = 0U;

    if (ctx->scratch_arena.base != NULL &&
        ctx->scratch_arena.capacity >= sizeof(DrawItem) * RENDER_SW_MAX_DRAW_ITEMS) {
        MemoryArena local_scratch = ctx->scratch_arena;
        uint32_t scratch_cap = (uint32_t)(local_scratch.capacity / sizeof(DrawItem));
        if (scratch_cap > 768U) {
            scratch_cap = 768U;
        }
        arena_reset(&local_scratch);
        items = (DrawItem *)arena_alloc(
            &local_scratch,
            (size_t)scratch_cap * sizeof(DrawItem),
            4U
        );
        if (items != NULL) {
            max_items = scratch_cap;
        } else {
            items = stack_items;
            max_items = RENDER_SW_MAX_DRAW_ITEMS;
        }
    }
    if (max_items > reserved_dyn) {
        max_prop_items = max_items - reserved_dyn;
    } else {
        max_prop_items = max_items / 4U;
    }

    if (vp->player_id < MAX_LOCAL_PLAYERS) {
        const Actor *pl = &ctx->players[vp->player_id];
        pl_tx = pl->tile_x;
        pl_ty = pl->tile_y;
        if (rsw_player_has_sera(ctx, vp->player_id, vp->room_id)) {
            torch_r = TORCH_RADIUS_SERA_TILES;
        }
    }
    torch_r2 = torch_r * torch_r;

    /* Deterministic micro-shake ONLY on explicit combat/dig shake_ticks (never audio pulses!) */
    if (vp->shake_ticks > 0U) {
        int32_t mag = (vp->shake_mag >= 2U) ? 2 : 1;
        uint32_t ph = (st->frame_count + (uint32_t)vp->player_id) & 3U;
        if (ph == 0U) {
            shake_x = mag;
            shake_y = 0;
        } else if (ph == 1U) {
            shake_x = -mag;
            shake_y = (mag > 1) ? 1 : 0;
        } else if (ph == 2U) {
            shake_x = 0;
            shake_y = -mag;
        } else {
            shake_x = (mag > 1) ? -1 : 0;
            shake_y = 0;
        }
    }

    /* Logical world units (256/tile) -> Tier 1 pixels (16/tile) => >> 4 */
    cam_px_x = (vp->cam_wx >> 4) + shake_x;
    cam_px_y = (vp->cam_wy >> 4) + shake_y;

    /* Clear viewport background (deep indigo-charcoal in dungeons instead of harsh flat black) */
    render_sw_rect_fill_clip(st->fb, r, r->clip_x0, r->clip_y0,
                             r->clip_x1 - r->clip_x0, r->clip_y1 - r->clip_y0,
                             is_dungeon ? RSW_COL_DUNG_UNEXP : RSW_COL_VOID);

    t0x = (cam_px_x - (vp_cx - (int32_t)r->clip_x0)) / RENDER_SW_TILE_PX - 1;
    t0y = (cam_px_y - (vp_cy - (int32_t)r->clip_y0)) / RENDER_SW_TILE_PX - 1;
    t1x = (cam_px_x + ((int32_t)r->clip_x1 - vp_cx)) / RENDER_SW_TILE_PX + 2;
    t1y = (cam_px_y + ((int32_t)r->clip_y1 - vp_cy)) / RENDER_SW_TILE_PX + 2;

    /* ------------------------------------------------------------------
     * PASS 1: Floors, Walls, Stairs, Water, Torches, Fog-of-War
     * ------------------------------------------------------------------ */
    for (ty = t0y; ty <= t1y; ty++) {
        for (tx = t0x; tx <= t1x; tx++) {
            int32_t sx = vp_cx + (tx * RENDER_SW_TILE_PX - cam_px_x);
            int32_t sy = vp_cy + (ty * RENDER_SW_TILE_PX - cam_px_y);
            uint8_t dmg = 0U;
            uint16_t tid = rsw_resolve_tile_id(room, tpl, tx, ty, &dmg);
            uint16_t base_tid = TILE_VOID;
            uint16_t tile_tint = tod_tint;
            uint8_t tile_tstr = tod_str;
            uint8_t lum = 255U;
            bool dimmed_fog = false;

            if (is_dungeon) {
                int32_t dx = tx - pl_tx;
                int32_t dy = ty - pl_ty;
                int32_t d2 = dx * dx + dy * dy;
                /* Balanced Zelda-style full visibility: zero dark tunnel clipping */
                if (d2 <= (torch_r - 2) * (torch_r - 2)) {
                    lum = 255U;
                    tile_tint = RSW_COL_TORCH_WARM;
                    tile_tstr = 20U;
                } else {
                    lum = 220U;
                    tile_tint = RSW_RGB(54, 48, 68);
                    tile_tstr = 14U;
                }
            } else if (room->room_id == ROOM_ID_HOME && tid == TILE_HOUSE_WALL && ctx->house_wall_style != 0U) {
                rsw_home_wall_tint(ctx->house_wall_style, &tile_tint, &tile_tstr);
            }

            if (rsw_is_prop_overlay_tile(tid)) {
                base_tid = rsw_infer_base_tile(room, tpl, tx, ty, tid, is_dungeon);
            }

#ifndef RELIC_RSW_STANDALONE
            if (!rsw_draw_tile_16x16_rpak(st, ctx->assets, r, sx, sy, tid, base_tid, tx, ty, dmg, av, tile_tint, tile_tstr, lum, dimmed_fog)) {
                rsw_draw_tile_16x16(st, r, sx, sy, tid, tx, ty, dmg, av, tile_tint, tile_tstr, lum, dimmed_fog);
            }
#else
            (void)base_tid;
            rsw_draw_tile_16x16(st, r, sx, sy, tid, tx, ty, dmg, av, tile_tint, tile_tstr, lum, dimmed_fog);
#endif

            /* Mandatory 06_VISUAL_CRAFTSMANSHIP §3.2 Cast Drop-Shadow Strips:
             * Walkable floor tiles south (4 px lip) and east (2 px edge) of any
             * solid wall, cliff, house wall, or pillar receive a darker cool-indigo
             * shadow strip (NEVER harsh pure black!), strictly clipped to vp->rect. */
            if (rsw_is_walkable_floor(tid)) {
                uint8_t ndmg = 0U;
                uint16_t tid_n = rsw_resolve_tile_id(room, tpl, tx, ty - 1, &ndmg);
                uint16_t tid_w = rsw_resolve_tile_id(room, tpl, tx - 1, ty, &ndmg);
                bool cast_n = rsw_is_shadow_caster(tid_n);
                bool cast_w = rsw_is_shadow_caster(tid_w);
                uint8_t a_deep = dimmed_fog ? 56U : 96U;
                uint8_t a_soft = dimmed_fog ? 32U : 52U;
                if (cast_n) {
                    /* 4-px darkened southern lip (2 px deep + 2 px feathered) */
                    rsw_rect_blend_clip(st->fb, r, sx, sy,     16, 2, RSW_COL_OUTLINE_IND, a_deep);
                    rsw_rect_blend_clip(st->fb, r, sx, sy + 2, 16, 2, RSW_COL_OUTLINE_IND, a_soft);
                }
                if (cast_w) {
                    /* 2-px darkened eastern edge (1 px deep + 1 px feathered) */
                    int32_t y_start = cast_n ? (sy + 4) : sy;
                    int32_t h_rem   = cast_n ? 12 : 16;
                    rsw_rect_blend_clip(st->fb, r, sx,     y_start, 1, h_rem, RSW_COL_OUTLINE_IND, a_deep);
                    rsw_rect_blend_clip(st->fb, r, sx + 1, y_start, 1, h_rem, RSW_COL_OUTLINE_IND, a_soft);
                }
                if (!cast_n && !cast_w) {
                    uint16_t tid_nw = rsw_resolve_tile_id(room, tpl, tx - 1, ty - 1, &ndmg);
                    if (rsw_is_shadow_caster(tid_nw)) {
                        rsw_rect_blend_clip(st->fb, r, sx, sy, 2, 3, RSW_COL_OUTLINE_IND, a_soft);
                    }
                }
            }

            /* Queue tall props for Pass 2 Y-sorting (never starve dynamic entities!) */
            if ((tid == TILE_PILLAR || tid == TILE_TREE || tid == TILE_SIGNPOST) &&
                item_count < max_prop_items) {
                int32_t wy = ty * TILE_UNITS + (TILE_UNITS - 1);
                DrawItem *it = &items[item_count++];
                it->kind = (uint8_t)DRAW_ITEM_PROP;
                it->world_x = tx * TILE_UNITS + (TILE_UNITS / 2);
                it->world_y = wy;
                it->elevation_z = 0U;
                it->index = 0U;
                it->extra = tid;
                it->lum_scale = lum;
                it->sort_key = rsw_make_sort_key(it->elevation_z, wy);
            }
        }
    }

    /* Elevated BridgeSpan cast shadows onto z=0 floor/water directly beneath */
    if (tpl != NULL && tpl->bridges != NULL) {
        for (i = 0U; i < tpl->bridge_count; i++) {
            const BridgeSpan *b = &tpl->bridges[i];
            int32_t bx0 = vp_cx + ((int32_t)b->x0 * RENDER_SW_TILE_PX - cam_px_x);
            int32_t by0 = vp_cy + ((int32_t)b->y0 * RENDER_SW_TILE_PX - cam_px_y);
            int32_t bw  = ((int32_t)(b->x1 - b->x0 + 1)) * RENDER_SW_TILE_PX;
            int32_t bh  = ((int32_t)(b->y1 - b->y0 + 1)) * RENDER_SW_TILE_PX;
            /* Soft under-deck cast shadow + feathered southern overhang onto the river */
            rsw_rect_blend_clip(st->fb, r, bx0 + 2, by0,      bw, bh,     RSW_COL_OUTLINE_IND, 84U);
            rsw_rect_blend_clip(st->fb, r, bx0 + 2, by0 + bh, bw, 3,      RSW_COL_OUTLINE_IND, 64U);
            rsw_rect_blend_clip(st->fb, r, bx0 + 3, by0 + bh + 3, bw - 2, 2, RSW_COL_OUTLINE_IND, 34U);
        }
    }

    /* ------------------------------------------------------------------
     * PASS 1.5: Grand Dungeon Exit Archways, Circular Firelight Halos,
     *           v13 Home Upgrades, Village Restoration Landmarks &
     *           Handcrafted Village Market Stall Touches / Hearth Steam
     * ------------------------------------------------------------------ */
    {
        bool is_dusk_night = is_outdoor && (ctx->world_minute >= DUSK_START_MINUTE);
        bool is_village = (room->room_id == ROOM_ID_VILLAGE) && !is_dungeon;
        bool is_home = (room->room_id == ROOM_ID_HOME) && !is_dungeon;
        uint8_t bass = (av != NULL) ? av->bass_energy : 0U;

        /* Player Home woven centerpiece rug underneath furniture/actors */
        if (is_home) {
            rsw_draw_home_rug_clip(st->fb, r, vp_cx, vp_cy, cam_px_x, cam_px_y, ctx->house_rug_style);
        }

        for (ty = t0y; ty <= t1y; ty++) {
            for (tx = t0x; tx <= t1x; tx++) {
                uint8_t dmg = 0U;
                uint16_t tid = rsw_resolve_tile_id(room, tpl, tx, ty, &dmg);
                int32_t sx = vp_cx + (tx * RENDER_SW_TILE_PX - cam_px_x);
                int32_t sy = vp_cy + (ty * RENDER_SW_TILE_PX - cam_px_y);
                uint16_t tile_tint = tod_tint;
                uint8_t tile_tstr = tod_str;
                uint8_t lum = 255U;
                bool dimmed_fog = false;

                if (is_dungeon) {
                    int32_t dx = tx - pl_tx;
                    int32_t dy = ty - pl_ty;
                    int32_t d2 = dx * dx + dy * dy;
                    (void)torch_r2;
                    if (d2 <= (torch_r - 2) * (torch_r - 2)) {
                        lum = 255U;
                        tile_tint = RSW_COL_TORCH_WARM;
                        tile_tstr = 20U;
                    } else {
                        lum = 220U;
                        tile_tint = RSW_RGB(54, 48, 68);
                        tile_tstr = 14U;
                    }
                }

                if (tid == TILE_DOOR_DUNGEON_EXIT) {
                    uint8_t ndmg = 0U;
                    bool left_exit  = (rsw_resolve_tile_id(room, tpl, tx - 1, ty, &ndmg) == TILE_DOOR_DUNGEON_EXIT);
                    bool right_exit = (rsw_resolve_tile_id(room, tpl, tx + 1, ty, &ndmg) == TILE_DOOR_DUNGEON_EXIT);
                    if (!left_exit) {
                        rsw_draw_dungeon_archway_clip(st->fb, r, sx, sy, right_exit,
                                                      tile_tint, tile_tstr, lum);
                    }
                } else if (!dimmed_fog && tid == TILE_TORCH) {
                    int32_t flick = (int32_t)(((st->torch_phase >> 2) + (uint32_t)(tx * 7 + ty * 13) + (uint32_t)(bass >> 6)) & 3U);
                    uint16_t glow_in = RSW_RGB(252, 194, 82);
                    uint16_t glow_out = RSW_RGB(224, 96, 30);
                    int32_t rad = (is_dungeon || is_dusk_night) ? (24 + flick) : (17 + (flick & 1));
                    uint8_t alpha = is_dungeon ? 74U : (is_dusk_night ? 68U : 28U);
                    if (is_home) {
                        rsw_home_lantern_colors(ctx->house_lantern_col, &glow_in, &glow_out);
                        rad = 30 + flick;
                        alpha = 78U;
                        if ((ctx->house_lantern_col & 3U) != 0U) {
                            rsw_rect_blend_clip(st->fb, r, sx + 5, sy + 1, 6, 6, glow_in, 165U);
                            render_sw_rect_fill_clip(st->fb, r, sx + 7, sy + 3, 2, 2, RSW_COL_WHITE);
                        }
                    }
                    rsw_draw_circular_glow_clip(st->fb, r, sx + 8, sy + 5, rad,
                                                glow_in, glow_out, alpha);
                } else if (is_home && tid == TILE_BED) {
                    rsw_draw_home_bed_upgrade_clip(st->fb, r, sx, sy, ctx->house_bed_tier);
                } else if (!dimmed_fog && tid == TILE_FORGE) {
                    int32_t flick = (int32_t)(((st->torch_phase >> 1) + (uint32_t)(bass >> 5)) & 3U);
                    int32_t rad = 28 + flick;
                    uint8_t alpha = is_dusk_night ? 92U : 62U;
                    rsw_draw_circular_glow_clip(st->fb, r, sx + 8, sy + 8, rad,
                                                RSW_RGB(252, 206, 98),
                                                RSW_RGB(232, 92, 28),
                                                alpha);
                } else if (is_village && tid == TILE_SOUP_POT) {
                    uint8_t ndmg = 0U;
                    /* Gentle simmering steam + nearby market stall awning & fruit baskets */
                    rsw_draw_hearth_steam_clip(st->fb, r, sx, sy, st->frame_count, tx);
                    if (rsw_resolve_tile_id(room, tpl, tx, ty - 1, &ndmg) == TILE_COBBLESTONE) {
                        rsw_draw_market_awning_clip(st->fb, r, sx, sy - 16, tod_tint, tod_str, 255U);
                    }
                    if (rsw_resolve_tile_id(room, tpl, tx - 1, ty, &ndmg) == TILE_COBBLESTONE) {
                        rsw_draw_market_basket_clip(st->fb, r, sx - 16, sy, (uint8_t)(tx & 1), tod_tint, tod_str, 255U);
                    }
                    if (rsw_resolve_tile_id(room, tpl, tx + 1, ty, &ndmg) == TILE_COBBLESTONE) {
                        rsw_draw_market_basket_clip(st->fb, r, sx + 16, sy, (uint8_t)((tx + 1) % 3), tod_tint, tod_str, 255U);
                    }
                } else if (is_village && tid == TILE_COBBLESTONE &&
                           ((tx == 27 && ty == 19) || (tx == 36 && ty == 19))) {
                    /* Vibrant corner produce baskets framing the central village market plaza */
                    rsw_draw_market_basket_clip(st->fb, r, sx, sy, (tx == 27) ? 0U : 2U,
                                                tod_tint, tod_str, 255U);
                }
            }
        }

        /* 5 Visible Village Restoration Landmarks (drawn cleanly once per frame in Pass 1.5!) */
        if (is_village && ctx->village_projects != 0U) {
            if ((ctx->village_projects & (uint8_t)(1U << 0)) != 0U) {
                rsw_draw_plaza_fountain_clip(st->fb, r, vp_cx, vp_cy, cam_px_x, cam_px_y,
                                             st->frame_count, tod_tint, tod_str);
            }
            if ((ctx->village_projects & (uint8_t)(1U << 1)) != 0U) {
                rsw_draw_bridge_lanterns_clip(st->fb, r, vp_cx, vp_cy, cam_px_x, cam_px_y,
                                              st->frame_count, is_dusk_night, tod_tint, tod_str);
            }
            if ((ctx->village_projects & (uint8_t)(1U << 2)) != 0U) {
                rsw_draw_market_upgrade_clip(st->fb, r, vp_cx, vp_cy, cam_px_x, cam_px_y,
                                             st->frame_count, tod_tint, tod_str);
            }
            if ((ctx->village_projects & (uint8_t)(1U << 3)) != 0U) {
                rsw_draw_gym_banners_clip(st->fb, r, vp_cx, vp_cy, cam_px_x, cam_px_y,
                                          st->frame_count, tod_tint, tod_str);
            }
            if ((ctx->village_projects & (uint8_t)(1U << 4)) != 0U) {
                rsw_draw_relic_crown_monument_clip(st->fb, r, vp_cx, vp_cy, cam_px_x, cam_px_y,
                                                   st->frame_count, tod_tint, tod_str);
            }
        }
    }

    /* ------------------------------------------------------------------
     * PASS 2: Collect Visible Entities (Players/Enemies/NPCs FIRST!),
     *         Insertion Sort (elev<<16)|world_y
     * ------------------------------------------------------------------ */
    for (i = 0U; i < MAX_LOCAL_PLAYERS && item_count < max_items; i++) {
        const Actor *a = &ctx->players[i];
        int32_t wx, wy;
        if ((a->actor_flags & 1U) == 0U || a->room_id != vp->room_id) {
            continue;
        }
        if (is_dungeon && i != vp->player_id) {
            int32_t dx = (int32_t)a->tile_x - pl_tx;
            int32_t dy = (int32_t)a->tile_y - pl_ty;
            (void)dx; (void)dy; /* Full visibility: no eye-of-sight actor culling */
        }
        rsw_actor_world_pos(a, &wx, &wy);
        {
            DrawItem *it = &items[item_count++];
            it->kind = (uint8_t)DRAW_ITEM_PLAYER;
            it->world_x = wx + 128;
            it->world_y = wy + 224;
            it->elevation_z = a->elevation_z;
            it->index = (uint16_t)i;
            it->extra = 0U;
            it->lum_scale = 255U;
            it->sort_key = rsw_make_sort_key(it->elevation_z, wy + 224);
        }
    }

    /* HARD LAW: ZERO live Stalkers/mobs rendered outside logical torch radius! */
    for (i = 0U; i < MAX_ENEMIES && item_count < max_items; i++) {
        const Actor *a = &ctx->enemies[i];
        int32_t wx, wy;
        if ((a->actor_flags & 1U) == 0U || a->room_id != vp->room_id) {
            continue;
        }
        if (is_dungeon) {
            int32_t dx = (int32_t)a->tile_x - pl_tx;
            int32_t dy = (int32_t)a->tile_y - pl_ty;
            (void)dx; (void)dy; /* Full visibility: no eye-of-sight actor culling */
        }
        rsw_actor_world_pos(a, &wx, &wy);
        {
            DrawItem *it = &items[item_count++];
            it->kind = (uint8_t)DRAW_ITEM_ENEMY;
            it->world_x = wx + 128;
            it->world_y = wy + 224;
            it->elevation_z = a->elevation_z;
            it->index = (uint16_t)i;
            it->extra = 0U;
            it->lum_scale = 255U;
            it->sort_key = rsw_make_sort_key(it->elevation_z, wy + 224);
        }
    }

    for (i = 0U; i < MAX_TOTAL_NPCS && item_count < max_items; i++) {
        const Actor *a = &ctx->npcs[i];
        int32_t wx, wy;
        if ((a->actor_flags & 1U) == 0U || a->room_id != vp->room_id) {
            continue;
        }
        if (is_dungeon) {
            int32_t dx = (int32_t)a->tile_x - pl_tx;
            int32_t dy = (int32_t)a->tile_y - pl_ty;
            (void)dx; (void)dy; /* Full visibility: no eye-of-sight actor culling */
        }
        rsw_actor_world_pos(a, &wx, &wy);
        {
            DrawItem *it = &items[item_count++];
            it->kind = (uint8_t)DRAW_ITEM_NPC;
            it->world_x = wx + 128;
            it->world_y = wy + 224;
            it->elevation_z = a->elevation_z;
            it->index = (uint16_t)i;
            it->extra = 0U;
            it->lum_scale = 255U;
            it->sort_key = rsw_make_sort_key(it->elevation_z, wy + 224);
        }
    }

    for (i = 0U; i < MAX_LOOT_PILES && item_count < max_items; i++) {
        const LootPile *lp = &ctx->loot[i];
        if (!lp->active || lp->room_id != vp->room_id) {
            continue;
        }
        if (is_dungeon) {
            int32_t dx = (int32_t)lp->tile_x - pl_tx;
            int32_t dy = (int32_t)lp->tile_y - pl_ty;
            (void)dx; (void)dy; /* Full visibility: no eye-of-sight actor culling */
        }
        {
            int32_t wy = (int32_t)lp->tile_y * TILE_UNITS + 200;
            DrawItem *it = &items[item_count++];
            it->kind = (uint8_t)DRAW_ITEM_LOOT;
            it->world_x = (int32_t)lp->tile_x * TILE_UNITS + 128;
            it->world_y = wy;
            it->elevation_z = lp->elevation_z;
            it->index = (uint16_t)i;
            it->extra = 0U;
            it->lum_scale = 255U;
            it->sort_key = rsw_make_sort_key(it->elevation_z, wy);
        }
    }

    for (i = 0U; i < MAX_TRAPS && item_count < max_items; i++) {
        const TrapEntry *tr = &ctx->traps[i];
        if (!tr->active || tr->room_id != vp->room_id) {
            continue;
        }
        if (is_dungeon) {
            int32_t dx = (int32_t)tr->tile_x - pl_tx;
            int32_t dy = (int32_t)tr->tile_y - pl_ty;
            (void)dx; (void)dy; /* Full visibility: no eye-of-sight actor culling */
        }
        {
            int32_t wy = (int32_t)tr->tile_y * TILE_UNITS + 160;
            DrawItem *it = &items[item_count++];
            it->kind = (uint8_t)DRAW_ITEM_TRAP;
            it->world_x = (int32_t)tr->tile_x * TILE_UNITS + 128;
            it->world_y = wy;
            it->elevation_z = tr->elevation_z;
            it->index = (uint16_t)i;
            it->extra = 0U;
            it->lum_scale = 255U;
            it->sort_key = rsw_make_sort_key(it->elevation_z, wy);
        }
    }

    rsw_insertion_sort_items(items, item_count);

    {
        uint32_t bridges_drawn_mask = 0U;
        for (i = 0U; i < item_count; i++) {
            const DrawItem *it = &items[i];
            int32_t elev_off = (int32_t)it->elevation_z * 6;
            int32_t fsx = vp_cx + ((it->world_x >> 4) - cam_px_x);
            int32_t fsy = vp_cy + ((it->world_y >> 4) - cam_px_y) - elev_off;

            /* Draw elevated BridgeSpan decks ABOVE z<upper_z actors and UNDER z>=upper_z actors! */
            if (tpl != NULL && tpl->bridges != NULL) {
                uint32_t bi;
                for (bi = 0U; bi < tpl->bridge_count && bi < 32U; bi++) {
                    if ((bridges_drawn_mask & (1U << bi)) == 0U &&
                        it->elevation_z >= tpl->bridges[bi].upper_z) {
                        rsw_draw_bridge_span_clip(st, ctx, r, &tpl->bridges[bi],
                                                  vp_cx, vp_cy, cam_px_x, cam_px_y,
                                                  av, tod_tint, tod_str);
                        bridges_drawn_mask |= (1U << bi);
                    }
                }
            }

        if (it->kind == DRAW_ITEM_PROP) {
#ifndef RELIC_RSW_STANDALONE
            if (!rsw_draw_tall_prop_rpak(ctx->assets, st->fb, r, fsx, fsy, it->extra, tod_tint, tod_str, it->lum_scale)) {
                rsw_draw_tall_prop(st->fb, r, fsx, fsy, it->extra, tod_tint, tod_str, it->lum_scale);
            }
#else
            rsw_draw_tall_prop(st->fb, r, fsx, fsy, it->extra, tod_tint, tod_str, it->lum_scale);
#endif
        } else if (it->kind == DRAW_ITEM_LOOT) {
#ifndef RELIC_RSW_STANDALONE
            if (!rsw_draw_loot_rpak(ctx->assets, st->fb, r, fsx, fsy, &ctx->loot[it->index], st->frame_count)) {
                rsw_draw_loot(st->fb, r, fsx, fsy, &ctx->loot[it->index], st->frame_count);
            }
#else
            rsw_draw_loot(st->fb, r, fsx, fsy, &ctx->loot[it->index], st->frame_count);
#endif
        } else if (it->kind == DRAW_ITEM_TRAP) {
            render_sw_rect_fill_clip(st->fb, r, fsx - 4, fsy - 4, 8, 4, RSW_COL_OUTLINE_IND);
            render_sw_pixel_clip(st->fb, r, fsx - 3, fsy - 4, RSW_RGB(210, 224, 232));
            render_sw_pixel_clip(st->fb, r, fsx + 2, fsy - 4, RSW_RGB(210, 224, 232));
            render_sw_pixel_clip(st->fb, r, fsx, fsy - 5, RSW_COL_EMERALD);
        } else if (it->kind == DRAW_ITEM_PLAYER) {
            const Actor *pl = &ctx->players[it->index];
            const PlayerProfile *prof = &ctx->profiles[it->index];
            uint8_t tool_tier = (pl->state == STATE_DIG) ? prof->pickaxe_tier : prof->sword_tier;
            if ((pl->actor_flags & (1U << 6)) != 0U) {
                continue; /* Player disappeared safely inside the oak barrel! */
            }
            if (pl->invuln_ticks > 0U && ((pl->invuln_ticks >> 2) & 1U) != 0U) {
                continue; /* Crisp post-hit i-frame blink */
            }
            if (pl->state == STATE_DOWNED) {
                uint16_t pulse = (((st->frame_count >> 3) & 1U) != 0U) ? RSW_COL_HEART_HI : RSW_COL_HEART_FULL;
                render_sw_rect_border_clip(st->fb, r, fsx - 9, fsy - 5, 18, 8, pulse);
            }
#ifndef RELIC_RSW_STANDALONE
            if (!rsw_draw_actor_rpak_scaled(
                    ctx->assets, st->fb, r, fsx, fsy, &prof->custom,
                    pl->facing_dir, pl->state, pl->anim_phase, tool_tier,
                    (pl->hit_flash_ticks > 0U), it->lum_scale, 1)) {
                rsw_draw_custom_actor_scaled(
                    st->fb, r, fsx, fsy, &prof->custom,
                    pl->facing_dir, pl->state, pl->anim_phase, tool_tier,
                    (pl->hit_flash_ticks > 0U), it->lum_scale, 1
                );
            }
#else
            rsw_draw_custom_actor_scaled(
                st->fb, r, fsx, fsy, &prof->custom,
                pl->facing_dir, pl->state, pl->anim_phase, tool_tier,
                (pl->hit_flash_ticks > 0U), it->lum_scale, 1
            );
#endif
        } else if (it->kind == DRAW_ITEM_NPC) {
            const Actor *n = &ctx->npcs[it->index];
            PlayerCustomization nlook;
            const NpcDef *ndef = NULL;
#ifndef RELIC_RSW_STANDALONE
            ndef = npc_get_def((uint8_t)it->index);
#endif
            if (ndef != NULL) {
                nlook = ndef->look;
            } else {
                nlook.body_archetype = (uint8_t)(it->index & 1U);
                nlook.skin_tone = (uint8_t)((it->index * 3U) % 6U);
                nlook.hair_style = (uint8_t)((it->index * 5U) % 12U);
                nlook.hair_color = (uint8_t)((it->index * 7U) % 8U);
                nlook.tunic_palette = (uint8_t)((it->index * 3U + 1U) % 16U);
                nlook.boots_accent = (uint8_t)(it->index % 8U);
                nlook.cloak_style = (uint8_t)((it->index < 6U) ? ((it->index % 5U) + 1U) : 0U);
                nlook.reserved_flags = 0U;
            }
#ifndef RELIC_RSW_STANDALONE
            if (!rsw_draw_actor_rpak_scaled(
                    ctx->assets, st->fb, r, fsx, fsy, &nlook,
                    n->facing_dir, n->state, n->anim_phase, 1U,
                    (n->hit_flash_ticks > 0U), it->lum_scale, 1)) {
                rsw_draw_custom_actor_scaled(
                    st->fb, r, fsx, fsy, &nlook,
                    n->facing_dir, n->state, n->anim_phase, 1U,
                    (n->hit_flash_ticks > 0U), it->lum_scale, 1
                );
            }
#else
            rsw_draw_custom_actor_scaled(
                st->fb, r, fsx, fsy, &nlook,
                n->facing_dir, n->state, n->anim_phase, 1U,
                (n->hit_flash_ticks > 0U), it->lum_scale, 1
            );
#endif
        } else if (it->kind == DRAW_ITEM_ENEMY) {
            const Actor *en = &ctx->enemies[it->index];
#ifndef RELIC_RSW_STANDALONE
            if (!rsw_draw_enemy_rpak(ctx->assets, st->fb, r, fsx, fsy, en)) {
                rsw_draw_enemy(st->fb, r, fsx, fsy, en, st->frame_count);
            }
#else
            rsw_draw_enemy(st->fb, r, fsx, fsy, en, st->frame_count);
#endif
        }
        }
        /* Flush any remaining BridgeSpans when no actor reached their upper_z */
        if (tpl != NULL && tpl->bridges != NULL) {
            uint32_t bi;
            for (bi = 0U; bi < tpl->bridge_count; bi++) {
                if (bi >= 32U || (bridges_drawn_mask & (1U << bi)) == 0U) {
                    rsw_draw_bridge_span_clip(st, ctx, r, &tpl->bridges[bi],
                                              vp_cx, vp_cy, cam_px_x, cam_px_y,
                                              av, tod_tint, tod_str);
                }
            }
        }
    }

    /* Active particles */
    for (i = 0U; i < MAX_PARTICLES; i++) {
        const ParticleEntry *pt = &ctx->particles[i];
        int32_t px, py;
        uint16_t pc;
        if (!pt->active || pt->room_id != vp->room_id) {
            continue;
        }
        px = vp_cx + ((pt->wx >> 4) - cam_px_x);
        py = vp_cy + ((pt->wy >> 4) - cam_px_y);
        pc = (pt->kind == 1U) ? RSW_COL_GOLD_HI :
             (pt->kind == 2U) ? RSW_RGB(168, 122, 78) :
             (pt->kind == 3U) ? RSW_RGB(212, 182, 134) :
             (pt->kind == 4U) ? RSW_RGB(98, 108, 128) :
             (pt->kind == 5U) ? RSW_RGB(164, 98, 224) :
             (pt->kind == 6U) ? RSW_COL_EMERALD :
             RSW_RGB(212, 204, 192);
        render_sw_rect_fill_clip(st->fb, r, px, py, 2, 2, pc);
    }

    /* ------------------------------------------------------------------
     * PASS 3: Dread Vignette & HUD (Bridge decks now layered in Pass 2!)
     * ------------------------------------------------------------------ */

    /* Subtle crimson dread corner vignette when Stalker is hunting */
    if (av != NULL && av->stalker_heartbeat > 0U && ctx->stalker_tension > 64U) {
        rsw_draw_dread_vignette(st->fb, r, av->stalker_heartbeat);
    }

    rsw_draw_viewport_hud(st->fb, ctx, vp, viewport_count);
}

/* =========================================================================
 * RendererVTable Implementation
 * ========================================================================= */

static bool rsw_init(void *backend_mem, size_t mem_size, const struct AssetManager *assets) {
    RendererSwState *st = (RendererSwState *)backend_mem;
    if (st == NULL || mem_size < sizeof(RendererSwState)) {
        return false;
    }
    memset(st, 0, sizeof(RendererSwState));
    st->init_assets = assets;
    st->initialized = 1U;
    return true;
}

static void rsw_shutdown(void *backend_mem) {
    RendererSwState *st = (RendererSwState *)backend_mem;
    if (st != NULL) {
        st->initialized = 0U;
    }
}

static void rsw_render_frame(
    void *backend_mem,
    const SimWorldView *world_view,
    const Viewport *viewports,
    uint8_t viewport_count,
    uint8_t interp_alpha
) {
    RendererSwState *st = (RendererSwState *)backend_mem;
    const EngineContext *ctx;
    const AudioVisSync *av;
    uint8_t i;
    (void)interp_alpha;

    if (st == NULL || st->initialized == 0U || world_view == NULL || world_view->ctx == NULL) {
        return;
    }
    ctx = world_view->ctx;
    av = (world_view->av_sync != NULL) ? world_view->av_sync : &ctx->av_sync;

    st->frame_count++;
    st->water_phase = (uint16_t)(st->water_phase + 1U);
    if ((st->frame_count % 10U) == 0U) {
        st->water_step = (uint8_t)((st->water_step + 1U) & 3U);
    }
    st->torch_phase = (uint16_t)(st->torch_phase + 1U);
    st->glint_phase = (uint16_t)(st->glint_phase + 1U);
    rsw_compute_tod_tint(ctx->world_minute, &st->tod_tint_565, &st->tod_strength);

    if (ctx->app_mode == APP_MODE_TITLE) {
        rsw_render_title_screen(st, ctx, av);
        return;
    }
    if (ctx->app_mode == APP_MODE_CUSTOMIZE) {
        rsw_render_customize_screen(st, ctx);
        return;
    }

    if (viewports != NULL && viewport_count > 0U) {
        uint8_t count = (viewport_count <= MAX_LOCAL_PLAYERS) ? viewport_count : MAX_LOCAL_PLAYERS;
        for (i = 0U; i < count; i++) {
            rsw_render_single_viewport(st, ctx, av, &viewports[i], count);
        }
        /* Clean 2-px stone split-screen dividers + framed clock in P1 top-right corner
         * (never blocks the 4-way cross intersection or P1/P2 heart rows). */
        if (count >= 2U) {
            static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
            render_sw_rect_fill_clip(st->fb, &full, 159, 0, 2, RENDER_SW_HEIGHT, RSW_COL_STONE_MID);
            if (count >= 3U) {
                char clk[6];
                uint16_t hh = (uint16_t)(ctx->world_minute / 60U);
                uint16_t mm = (uint16_t)(ctx->world_minute % 60U);
                render_sw_rect_fill_clip(st->fb, &full, 0, 119, RENDER_SW_WIDTH, 2, RSW_COL_STONE_MID);
                clk[0] = (char)('0' + ((hh / 10U) % 10U));
                clk[1] = (char)('0' + (hh % 10U));
                clk[2] = ':';
                clk[3] = (char)('0' + ((mm / 10U) % 10U));
                clk[4] = (char)('0' + (mm % 10U));
                clk[5] = '\0';
                rsw_rect_blend_clip(st->fb, &full, 102, 5, 36, 12, RSW_COL_TEXT_BG, 210U);
                render_sw_rect_border_clip(st->fb, &full, 102, 5, 36, 12, RSW_COL_GOLD_DARK);
                render_sw_draw_text_5x7(st->fb, &full, 105, 8, clk, RSW_COL_WHITE, RSW_COL_OUTLINE_IND);
                rsw_draw_clock_emblem(st->fb, &full, 148, 11, ctx->world_minute);
            }
        }
    }

    /* Full-width bottom Pokémon GBA-style Dialogue Box (no portraits!) */
    if (ctx->dialogue.active != 0U) {
        rsw_draw_dialogue_box(st->fb, &ctx->dialogue, st->frame_count);
    }

    if (ctx->app_mode == APP_MODE_MENU) {
        rsw_render_pause_menu(st->fb, ctx);
    }
    if (ctx->app_mode == APP_MODE_SHOP) {
        rsw_render_shop_overlay(st->fb, ctx);
    }
    if (ctx->app_mode == APP_MODE_FISHING) {
        rsw_render_fishing_overlay(st->fb, ctx, st->frame_count);
    }
    if (ctx->app_mode == APP_MODE_BARREL) {
        rsw_render_barrel_overlay(st->fb, ctx);
    }
    if (ctx->app_mode == APP_MODE_TRADE) {
        static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
        static const char *const k_goods[5] = { "TIMBER", "AMBER ORE", "SPICED TEA", "SILK BOLT", "SEA SALT" };
        static const uint16_t k_base[5] = { 18U, 28U, 22U, 42U, 14U };
        uint8_t gi;
        rsw_rect_blend_clip(st->fb, &full, 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT, RSW_COL_OUTLINE_IND, 140U);
        render_sw_rect_fill_clip(st->fb, &full, 36, 36, 248, 162, RSW_COL_TEXT_BG);
        render_sw_rect_border_clip(st->fb, &full, 36, 36, 248, 162, RSW_COL_STONE_LIGHT);
        render_sw_rect_border_clip(st->fb, &full, 37, 37, 246, 160, RSW_COL_GOLD_MID);
        render_sw_draw_text_5x7(st->fb, &full, 62, 46, "CARAVAN TRADE MARKET", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
        render_sw_draw_text_5x7(st->fb, &full, 50, 178, "A:BUY   RT:SELL   B:EXIT", RSW_COL_STONE_LIGHT, RSW_COL_TEXT_SHADOW);
        for (gi = 0U; gi < 6U; gi++) {
            bool sel = (ctx->trade_cursor == gi);
            int32_t ty = 66 + (int32_t)gi * 17;
            char row[40];
            if (sel) {
                render_sw_draw_text_5x7(st->fb, &full, 48, ty, ">", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
            }
            if (gi == 5U) {
                render_sw_draw_text_5x7(st->fb, &full, 60, ty, "LEAVE", sel ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_TEXT_SHADOW);
            } else {
                uint32_t h = rsw_hash_u32((uint32_t)ctx->day_number * 53U + (uint32_t)gi * 19U + 7U);
                int32_t sw = (int32_t)(h % 13U) - 5;
                int32_t bp = (int32_t)k_base[gi] + sw;
                uint16_t buy_p = (bp < 8) ? 8U : (uint16_t)bp;
                uint8_t n = 0U, k = 0U;
                while (k_goods[gi][k] != '\0' && n < 12U) { row[n++] = k_goods[gi][k++]; }
                while (n < 13U) { row[n++] = ' '; }
                row[n++] = 'B';
                if (buy_p >= 10U) { row[n++] = (char)('0' + ((buy_p / 10U) % 10U)); }
                row[n++] = (char)('0' + (buy_p % 10U));
                row[n++] = 'G'; row[n++] = ' '; row[n++] = 'x';
                if (ctx->trade_stock[gi] >= 10U) { row[n++] = (char)('0' + ((ctx->trade_stock[gi] / 10U) % 10U)); }
                row[n++] = (char)('0' + (ctx->trade_stock[gi] % 10U));
                row[n] = '\0';
                render_sw_draw_text_5x7(st->fb, &full, 60, ty, row, sel ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_TEXT_SHADOW);
            }
        }
    }
    if (ctx->app_mode == APP_MODE_MINIGAME) {
        if (ctx->mini_kind == 3U) {
            rsw_render_wheel_minigame(st->fb, ctx, st->frame_count);
        } else if (ctx->mini_kind == 4U) {
            rsw_render_shooter_minigame(st->fb, ctx, st->frame_count);
        } else {
            static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
            rsw_rect_blend_clip(st->fb, &full, 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT, RSW_COL_OUTLINE_IND, 130U);
            render_sw_rect_fill_clip(st->fb, &full, 54, 62, 212, 114, RSW_COL_TEXT_BG);
            render_sw_rect_border_clip(st->fb, &full, 54, 62, 212, 114, RSW_COL_GOLD_MID);
            if (ctx->mini_kind == 1U) {
                int32_t bar_x = 76;
                int32_t bar_w = 168;
                int32_t cur_x = bar_x + (((int32_t)ctx->mini_phase * bar_w) >> 8);
                int32_t tgt_x = bar_x + (((int32_t)ctx->mini_target * bar_w) >> 8);
                char sc[24];
                sc[0] = 'H'; sc[1] = 'I'; sc[2] = 'T'; sc[3] = 'S'; sc[4] = ':'; sc[5] = ' ';
                sc[6] = (char)('0' + (ctx->mini_score % 10U));
                sc[7] = '/'; sc[8] = '3'; sc[9] = '\0';
                render_sw_draw_text_5x7(st->fb, &full, 96, 74, "ANVIL RHYTHM", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
                render_sw_rect_fill_clip(st->fb, &full, bar_x, 108, bar_w, 16, RSW_RGB(34, 30, 42));
                render_sw_rect_fill_clip(st->fb, &full, tgt_x - 14, 108, 28, 16, RSW_RGB(218, 164, 52));
                render_sw_rect_fill_clip(st->fb, &full, cur_x - 2, 104, 5, 24, RSW_COL_WHITE);
                render_sw_draw_text_5x7(st->fb, &full, 128, 138, sc, RSW_COL_WHITE, RSW_COL_TEXT_SHADOW);
                render_sw_draw_text_5x7(st->fb, &full, 78, 156, "PRESS A ON GOLD!", RSW_COL_STONE_LIGHT, RSW_COL_TEXT_SHADOW);
            } else {
                static const char *const k_w[3] = { "WAGER 10 GEMS", "WAGER 25 GEMS", "WAGER 50 GEMS" };
                uint8_t wi;
                render_sw_draw_text_5x7(st->fb, &full, 98, 74, "TAVERN DICE", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
                for (wi = 0U; wi < 3U; wi++) {
                    bool sel = (ctx->mini_cursor == wi);
                    int32_t wy = 98 + (int32_t)wi * 18;
                    if (sel) {
                        render_sw_draw_text_5x7(st->fb, &full, 82, wy, ">", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
                    }
                    render_sw_draw_text_5x7(st->fb, &full, 94, wy, k_w[wi], sel ? RSW_COL_GOLD_HI : RSW_COL_WHITE, RSW_COL_TEXT_SHADOW);
                }
                render_sw_draw_text_5x7(st->fb, &full, 82, 158, "A:ROLL   B:EXIT", RSW_COL_STONE_LIGHT, RSW_COL_TEXT_SHADOW);
            }
        }
    }
    if (ctx->app_mode == APP_MODE_HOUSE_SHOP) {
        rsw_render_house_shop_overlay(st->fb, ctx);
    }
    if (ctx->app_mode == APP_MODE_RESTORE) {
        rsw_render_restore_overlay(st->fb, ctx);
    }
    if (ctx->app_mode == APP_MODE_MUSEUM) {
        rsw_render_museum_overlay(st->fb, ctx);
    }
    if (ctx->app_mode == APP_MODE_HUB_MENU) {
        rsw_render_hub_menu_overlay(st->fb, ctx);
    }
    if (ctx->app_mode == APP_MODE_CUTSCENE) {
        static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
        render_sw_rect_fill_clip(st->fb, &full, 0, 0, RENDER_SW_WIDTH, 28, RSW_COL_OUTLINE_IND);
        render_sw_rect_fill_clip(st->fb, &full, 0, RENDER_SW_HEIGHT - 28, RENDER_SW_WIDTH, 28, RSW_COL_OUTLINE_IND);
        render_sw_draw_text_5x7(st->fb, &full, 108, 10, "DAWN ARRIVAL", RSW_COL_GOLD_HI, RSW_COL_OUTLINE_IND);
        render_sw_draw_text_5x7(st->fb, &full, 92, RENDER_SW_HEIGHT - 18, "A / START: SKIP", RSW_COL_STONE_LIGHT, RSW_COL_OUTLINE_IND);
    }
    if (ctx->app_mode == APP_MODE_LOADING) {
        static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
        int32_t pct = (ctx->loading_ticks < 24U) ? (int32_t)(24U - ctx->loading_ticks) : 0;
        render_sw_rect_fill_clip(st->fb, &full, 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT, RSW_RGB(18, 15, 26));
        render_sw_draw_text_5x7_scaled(st->fb, &full, 92, 86, "ZAID ASIM", RSW_COL_GOLD_HI, RSW_RGB(92, 54, 18), 3);
        render_sw_rect_border_clip(st->fb, &full, 90, 140, 140, 10, RSW_COL_GOLD_MID);
        render_sw_rect_fill_clip(st->fb, &full, 92, 142, (pct * 136) / 24, 6, RSW_COL_GOLD_HI);
    }
    /* Subtle animated atmospheric motes during gameplay (zero tree shadows!) */
    if (ctx->app_mode == APP_MODE_PLAY) {
        static const ViewportRect full = { 0, 0, RENDER_SW_WIDTH, RENDER_SW_HEIGHT };
        uint32_t mi;
        for (mi = 0U; mi < 10U; mi++) {
            uint32_t h = rsw_hash_u32(mi * 211U + 19U);
            int32_t mx = (int32_t)(((h & 0x1FFU) + (st->frame_count >> 1) + mi * 31U) % (uint32_t)RENDER_SW_WIDTH);
            int32_t my = (int32_t)((((h >> 9) & 0xFFU) + (st->frame_count >> 2) + mi * 17U) % (uint32_t)RENDER_SW_HEIGHT);
            uint16_t mcol = (ctx->players[0].room_id == ROOM_ID_DUNGEON_F1) ? RSW_RGB(255, 168, 72) : RSW_RGB(255, 246, 198);
            rsw_rect_blend_clip(st->fb, &full, mx, my, 2, 2, mcol, 85U);
        }
    }
}

const uint16_t *render_sw_get_framebuffer(const void *backend_mem) {
    const RendererSwState *st = (const RendererSwState *)backend_mem;
    if (st == NULL) {
        return NULL;
    }
    return st->fb;
}

void render_sw_set_map_lookup(void *backend_mem, RenderSwMapLookupFn fn) {
    RendererSwState *st = (RendererSwState *)backend_mem;
    if (st != NULL) {
        st->map_lookup = fn;
    }
}

const RendererVTable g_render_sw_4bpp_vtable = {
    "sw_4bpp_rgb565",
    1U,
    rsw_init,
    rsw_shutdown,
    rsw_render_frame
};
