#ifndef RELIC_RENDER_SW_4BPP_H
#define RELIC_RENDER_SW_4BPP_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "../core/engine_types.h"

/* =========================================================================
 * Tier 0 / Tier 1 Software 4bpp Indexed -> 320x240 RGB565 Renderer
 * Zero heap allocation, zero float math, zero mutable globals, strict ISO C99
 * ========================================================================= */

#define RENDER_SW_WIDTH          320
#define RENDER_SW_HEIGHT         240
#define RENDER_SW_TILE_PX        16
#define RENDER_SW_FB_PIXELS      (320U * 240U)        /* 76,800 px */
#define RENDER_SW_FB_BYTES       (RENDER_SW_FB_PIXELS * 2U) /* 153,600 B = 150 KB */
#define RENDER_SW_MAX_DRAW_ITEMS 96U

/* Optional callback allowing standalone tests or engine wiring to supply ROM maps */
typedef const RomMapTemplate *(*RenderSwMapLookupFn)(uint8_t template_id);

/* Renderer state stored directly inside MediaArena (~150.02 KB) */
typedef struct {
    uint16_t                    fb[RENDER_SW_FB_PIXELS];
    const struct AssetManager  *init_assets;
    RenderSwMapLookupFn         map_lookup;
    uint32_t                    frame_count;
    uint16_t                    water_phase;
    uint16_t                    torch_phase;
    uint16_t                    glint_phase;
    uint16_t                    tod_tint_565;
    uint8_t                     tod_strength;
    uint8_t                     water_step;
    uint8_t                     initialized;
    uint8_t                     reserved;
} RendererSwState;

/* Exported RendererVTable (immutable ROM descriptor) */
extern const RendererVTable g_render_sw_4bpp_vtable;

/* Framebuffer & wiring accessors */
const uint16_t *render_sw_get_framebuffer(const void *backend_mem);
void render_sw_set_map_lookup(void *backend_mem, RenderSwMapLookupFn fn);

/* Color utilities (pure integer RGB565, zero float) */
uint16_t render_sw_rgb888_to_565(uint8_t r, uint8_t g, uint8_t b);
uint16_t render_sw_blend_565(uint16_t dst, uint16_t src, uint8_t alpha);
uint16_t render_sw_scale_565(uint16_t c, uint8_t lum);

/* Strictly clipped drawing primitives (used by renderer and unit tests) */
void render_sw_pixel_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    uint16_t color
);

void render_sw_rect_fill_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    int32_t w,
    int32_t h,
    uint16_t color
);

void render_sw_rect_border_clip(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    int32_t w,
    int32_t h,
    uint16_t color
);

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
);

void render_sw_draw_text_5x7(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    const char *str,
    uint16_t fg,
    uint16_t shadow
);

void render_sw_draw_text_5x7_scaled(
    uint16_t *fb,
    const ViewportRect *rect,
    int32_t x,
    int32_t y,
    const char *str,
    uint16_t fg,
    uint16_t shadow,
    int32_t scale
);

#endif /* RELIC_RENDER_SW_4BPP_H */
