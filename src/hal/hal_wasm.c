#include "hal.h"
#include "../core/engine_types.h"
#include "../core/mod_sim.h"
#include "../assets/mod_assets.h"
#include "../gfx/render_sw_4bpp.h"
#include "../audio/mod_audio.h"
#include "../persist/mod_persist.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

/* HAL-owned single allocation state (outside src/core/ and src/audio/) */
static uint8_t      *g_memory_block = NULL;
static EngineContext *g_ctx = NULL;
static uint8_t      *g_rpak_buf = NULL;
static size_t        g_rpak_len = 0U;
static uint8_t       g_rgba_fb[320U * 240U * 4U];
static int16_t       g_audio_scratch[2048U * 2U];
static uint32_t      g_audio_sample_rate = 22050U;
static uint32_t      g_last_time_us = 0U;

uint32_t hal_time_us(void) {
#ifdef __EMSCRIPTEN__
    double ms = emscripten_get_now();
    return (uint32_t)(ms * 1000.0);
#else
    return 0U;
#endif
}

void hal_sleep_us(uint32_t us) {
    (void)us;
}

void *hal_alloc_block(size_t bytes) {
    return calloc(1U, bytes);
}

void hal_free_block(void *ptr) {
    free(ptr);
}

uint8_t hal_poll_inputs(uint16_t out_pads[4]) {
#ifdef __EMSCRIPTEN__
    out_pads[0] = (uint16_t)EM_ASM_INT({ return window.RelicKeys ? window.RelicKeys[0] : 0; });
    out_pads[1] = (uint16_t)EM_ASM_INT({ return window.RelicKeys ? window.RelicKeys[1] : 0; });
    out_pads[2] = (uint16_t)EM_ASM_INT({ return window.RelicKeys ? window.RelicKeys[2] : 0; });
    out_pads[3] = (uint16_t)EM_ASM_INT({ return window.RelicKeys ? window.RelicKeys[3] : 0; });
#else
    out_pads[0] = 0U;
    out_pads[1] = 0U;
    out_pads[2] = 0U;
    out_pads[3] = 0U;
#endif
    return (g_ctx != NULL) ? g_ctx->local_players : 1U;
}

bool hal_storage_read(const char *slot_name, uint8_t *buf, size_t max_len, size_t *out_len) {
    if (out_len != NULL) {
        *out_len = 0U;
    }
#ifdef __EMSCRIPTEN__
    int n = EM_ASM_INT({
        try {
            var key = "zaid_asim_" + UTF8ToString($0);
            var b64 = window.localStorage.getItem(key);
            if (!b64) return 0;
            var bin = window.atob(b64);
            var len = bin.length;
            if (len > $2) return 0;
            for (var i = 0; i < len; i++) {
                HEAPU8[$1 + i] = bin.charCodeAt(i);
            }
            return len;
        } catch (e) {
            return 0;
        }
    }, slot_name, buf, (int)max_len);
    if (n > 0) {
        if (out_len != NULL) {
            *out_len = (size_t)n;
        }
        return true;
    }
#else
    (void)slot_name;
    (void)buf;
    (void)max_len;
#endif
    return false;
}

bool hal_storage_write_atomic(const char *slot_name, const uint8_t *buf, size_t len) {
#ifdef __EMSCRIPTEN__
    int ok = EM_ASM_INT({
        try {
            var key = "zaid_asim_" + UTF8ToString($0);
            var s = "";
            for (var i = 0; i < $2; i++) {
                s += String.fromCharCode(HEAPU8[$1 + i]);
            }
            window.localStorage.setItem(key, window.btoa(s));
            return 1;
        } catch (e) {
            return 0;
        }
    }, slot_name, buf, (int)len);
    return (ok != 0);
#else
    (void)slot_name;
    (void)buf;
    (void)len;
    return false;
#endif
}

bool hal_audio_init(uint32_t sample_rate, uint8_t channels, HalAudioCallback cb, void *user_ctx) {
    (void)sample_rate;
    (void)channels;
    (void)cb;
    (void)user_ctx;
    return true;
}

static void rgb565_to_rgba(const uint16_t *src, uint8_t *dst, size_t count) {
    size_t i;
    for (i = 0U; i < count; i++) {
        uint16_t c = src[i];
        uint8_t r = (uint8_t)((c >> 11) & 0x1FU);
        uint8_t g = (uint8_t)((c >> 5) & 0x3FU);
        uint8_t b = (uint8_t)(c & 0x1FU);
        dst[i * 4U + 0U] = (uint8_t)((r << 3) | (r >> 2));
        dst[i * 4U + 1U] = (uint8_t)((g << 2) | (g >> 4));
        dst[i * 4U + 2U] = (uint8_t)((b << 3) | (b >> 2));
        dst[i * 4U + 3U] = 255U;
    }
}

#ifdef __EMSCRIPTEN__
EMSCRIPTEN_KEEPALIVE
void wasm_audio_init(uint32_t sample_rate) {
    if (sample_rate < 8000U || sample_rate > 96000U) {
        sample_rate = 22050U;
    }
    if (g_ctx == NULL || g_ctx->audio_mem == NULL) {
        return;
    }
    if (sample_rate != g_audio_sample_rate) {
        g_audio_sample_rate = sample_rate;
        audio_init(g_ctx->audio_mem, audio_state_size(), sample_rate, 2U);
        {
            AudioCmd cmd;
            cmd.cmd_type = (uint8_t)AUD_CMD_SET_MAJOR_ZONE;
            cmd.id = (uint8_t)ZONE_VILLAGE;
            cmd.param_a = 0U;
            cmd.param_b = 0U;
            cmd.extra = 0U;
            audio_push_cmd(g_ctx, cmd);
            audio_process_commands(g_ctx->audio_mem, g_ctx);
        }
    }
}

EMSCRIPTEN_KEEPALIVE
int16_t *wasm_audio_pull(uint32_t sample_frames) {
    if (sample_frames > 2048U) {
        sample_frames = 2048U;
    }
    if (g_ctx != NULL && g_ctx->audio_mem != NULL) {
        audio_process_commands(g_ctx->audio_mem, g_ctx);
        audio_render_block(g_ctx->audio_mem, g_audio_scratch, sample_frames, &g_ctx->av_sync);
    } else {
        memset(g_audio_scratch, 0, sizeof(g_audio_scratch));
    }
    return g_audio_scratch;
}

EMSCRIPTEN_KEEPALIVE
void wasm_set_players(int count) {
    if (g_ctx == NULL) {
        return;
    }
    if (count < 1) {
        count = 1;
    }
    if (count > 4) {
        count = 4;
    }
    engine_set_local_players(g_ctx, (uint8_t)count);
    sim_configure_viewports(g_ctx, 320, 240);
}

static void main_loop_tick(void) {
    uint32_t now = hal_time_us();
    uint32_t dt = (now >= g_last_time_us) ? (now - g_last_time_us) : 16666U;
    g_last_time_us = now;

    /* Clamp extreme browser timer pauses/spikes (e.g. tab switch) */
    if (dt > 100000U) {
        dt = 100000U;
    }
    /* Deadband/snap near-60 Hz display jitter to avoid 0-tick / 2-tick cadence stutter */
    if (dt >= 15000U && dt <= 18333U) {
        dt = 16666U;
    }

    uint16_t pads[4] = { 0U, 0U, 0U, 0U };
    uint8_t active = hal_poll_inputs(pads);
    engine_step_frame(g_ctx, dt, pads, active);

    const uint16_t *fb = render_sw_get_framebuffer(g_ctx->render_mem);
    if (fb != NULL) {
        rgb565_to_rgba(fb, g_rgba_fb, 320U * 240U);
        EM_ASM({
            if (window.RelicBlitRGBA) window.RelicBlitRGBA($0);
        }, g_rgba_fb);
    }
}
#endif

static bool load_rpak_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return false;
    }
    long sz = ftell(f);
    if (sz <= 0) {
        fclose(f);
        return false;
    }
    rewind(f);
    g_rpak_buf = (uint8_t *)hal_alloc_block((size_t)sz);
    if (g_rpak_buf == NULL) {
        fclose(f);
        return false;
    }
    size_t got = fread(g_rpak_buf, 1U, (size_t)sz, f);
    fclose(f);
    if (got != (size_t)sz) {
        return false;
    }
    g_rpak_len = got;
    return true;
}

int main(void) {
    /* Allocate ONE contiguous Tier 1 memory block (350 KB) + root context + subsystems */
    size_t total_alloc = ARENA_TOTAL_TIER1_BYTES + sizeof(EngineContext) + sizeof(RendererSwState) +
                         sizeof(AssetManager) + audio_state_size() + 64U;
    g_memory_block = (uint8_t *)hal_alloc_block(total_alloc);
    if (g_memory_block == NULL) {
        return 1;
    }

    uint8_t *arenas_mem = g_memory_block;
    uint8_t *extra_mem  = arenas_mem + ARENA_TOTAL_TIER1_BYTES;
    g_ctx = (EngineContext *)extra_mem;
    extra_mem += sizeof(EngineContext);

    void *render_mem = extra_mem;
    extra_mem += sizeof(RendererSwState);

    AssetManager *assets = (AssetManager *)extra_mem;
    extra_mem += sizeof(AssetManager);

    void *audio_mem = extra_mem;

    if (load_rpak_file("assets_tier1.rpak")) {
        static uint8_t s_lru_note[1];
        (void)s_lru_note;
    }

    if (!engine_init(g_ctx, arenas_mem, ARENA_TOTAL_TIER1_BYTES,
                     &g_render_sw_4bpp_vtable, render_mem, assets, audio_mem)) {
        return 2;
    }

    uint8_t *lru_mem = (uint8_t *)arena_alloc(&g_ctx->media_arena, 64U * 1024U, 8U);
    if (g_rpak_buf != NULL && lru_mem != NULL) {
        assets_init_from_memory(assets, g_rpak_buf, g_rpak_len, lru_mem, 64U * 1024U);
    }

    audio_init(audio_mem, audio_state_size(), g_audio_sample_rate, 2U);
    {
        AudioCmd boot_cmd;
        boot_cmd.cmd_type = (uint8_t)AUD_CMD_SET_MAJOR_ZONE;
        boot_cmd.id = (uint8_t)ZONE_VILLAGE;
        boot_cmd.param_a = 0U;
        boot_cmd.param_b = 0U;
        boot_cmd.extra = 0U;
        audio_push_cmd(g_ctx, boot_cmd);
        audio_process_commands(audio_mem, g_ctx);
    }
    g_render_sw_4bpp_vtable.init(render_mem, sizeof(RendererSwState), assets);
    sim_configure_viewports(g_ctx, 320, 240);

    uint8_t *save_scratch = (uint8_t *)arena_alloc(&g_ctx->scratch_arena, 8192U, 4U);
    if (save_scratch != NULL) {
        persist_load_profile_ab(&g_ctx->profiles[0], "save_a.bin", "save_b.bin", save_scratch, 8192U);
    }

    g_last_time_us = hal_time_us();
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(main_loop_tick, 0, 1);
#else
    (void)rgb565_to_rgba;
#endif
    return 0;
}
