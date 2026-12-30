#include "hal.h"
#include "../core/engine_types.h"
#include "../core/mod_sim.h"
#include "../assets/mod_assets.h"
#include "../gfx/render_sw_4bpp.h"
#include "../audio/mod_audio.h"
#include "../persist/mod_persist.h"

#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef RPAK_DEFAULT_PATH
#define RPAK_DEFAULT_PATH "builds/v5/assets_tier1.rpak"
#endif

static uint64_t g_perf_freq = 0U;
static EngineContext *g_sdl_ctx = NULL;

uint32_t hal_time_us(void) {
    if (g_perf_freq == 0U) {
        g_perf_freq = SDL_GetPerformanceFrequency();
    }
    return (uint32_t)((SDL_GetPerformanceCounter() * 1000000ULL) / g_perf_freq);
}

void hal_sleep_us(uint32_t us) {
    SDL_Delay(us / 1000U);
}

void *hal_alloc_block(size_t bytes) {
    return calloc(1U, bytes);
}

void hal_free_block(void *ptr) {
    free(ptr);
}

uint8_t hal_poll_inputs(uint16_t out_pads[4]) {
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    memset(out_pads, 0, sizeof(uint16_t) * 4U);

    if (k[SDL_SCANCODE_W]) out_pads[0] |= BTN_UP;
    if (k[SDL_SCANCODE_S]) out_pads[0] |= BTN_DOWN;
    if (k[SDL_SCANCODE_A]) out_pads[0] |= BTN_LEFT;
    if (k[SDL_SCANCODE_D]) out_pads[0] |= BTN_RIGHT;
    if (k[SDL_SCANCODE_F] || k[SDL_SCANCODE_SPACE]) out_pads[0] |= BTN_A;
    if (k[SDL_SCANCODE_G] || k[SDL_SCANCODE_Q]) out_pads[0] |= BTN_B;
    if (k[SDL_SCANCODE_TAB]) out_pads[0] |= BTN_START;

    if (k[SDL_SCANCODE_I]) out_pads[1] |= BTN_UP;
    if (k[SDL_SCANCODE_K]) out_pads[1] |= BTN_DOWN;
    if (k[SDL_SCANCODE_J]) out_pads[1] |= BTN_LEFT;
    if (k[SDL_SCANCODE_L]) out_pads[1] |= BTN_RIGHT;
    if (k[SDL_SCANCODE_U]) out_pads[1] |= BTN_A;
    if (k[SDL_SCANCODE_O]) out_pads[1] |= BTN_B;
    if (k[SDL_SCANCODE_P]) out_pads[1] |= BTN_START;

    if (k[SDL_SCANCODE_UP]) out_pads[2] |= BTN_UP;
    if (k[SDL_SCANCODE_DOWN]) out_pads[2] |= BTN_DOWN;
    if (k[SDL_SCANCODE_LEFT]) out_pads[2] |= BTN_LEFT;
    if (k[SDL_SCANCODE_RIGHT]) out_pads[2] |= BTN_RIGHT;
    if (k[SDL_SCANCODE_RCTRL]) out_pads[2] |= BTN_A;
    if (k[SDL_SCANCODE_RSHIFT]) out_pads[2] |= BTN_B;
    if (k[SDL_SCANCODE_RETURN]) out_pads[2] |= BTN_START;

    if (k[SDL_SCANCODE_KP_8]) out_pads[3] |= BTN_UP;
    if (k[SDL_SCANCODE_KP_5]) out_pads[3] |= BTN_DOWN;
    if (k[SDL_SCANCODE_KP_4]) out_pads[3] |= BTN_LEFT;
    if (k[SDL_SCANCODE_KP_6]) out_pads[3] |= BTN_RIGHT;
    if (k[SDL_SCANCODE_KP_7]) out_pads[3] |= BTN_A;
    if (k[SDL_SCANCODE_KP_9]) out_pads[3] |= BTN_B;
    if (k[SDL_SCANCODE_KP_0]) out_pads[3] |= BTN_START;

    return (g_sdl_ctx != NULL) ? g_sdl_ctx->local_players : 1U;
}

bool hal_storage_read(const char *slot_name, uint8_t *buf, size_t max_len, size_t *out_len) {
    FILE *f = fopen(slot_name, "rb");
    if (f == NULL) {
        return false;
    }
    size_t n = fread(buf, 1U, max_len, f);
    fclose(f);
    if (out_len != NULL) {
        *out_len = n;
    }
    return (n > 0U);
}

bool hal_storage_write_atomic(const char *slot_name, const uint8_t *buf, size_t len) {
    char tmp[256];
    snprintf(tmp, sizeof(tmp), "%s.tmp", slot_name);
    FILE *f = fopen(tmp, "wb");
    if (f == NULL) {
        return false;
    }
    size_t w = fwrite(buf, 1U, len, f);
    fflush(f);
    fclose(f);
    if (w != len) {
        remove(tmp);
        return false;
    }
    return (rename(tmp, slot_name) == 0);
}

static void sdl_audio_bridge(void *userdata, Uint8 *stream, int len) {
    EngineContext *ctx = (EngineContext *)userdata;
    int16_t *out = (int16_t *)stream;
    uint32_t frames = (uint32_t)len / 4U;
    if (ctx != NULL && ctx->audio_mem != NULL) {
        audio_process_commands(ctx->audio_mem, ctx);
        audio_render_block(ctx->audio_mem, out, frames, &ctx->av_sync);
    } else {
        memset(stream, 0, (size_t)len);
    }
}

bool hal_audio_init(uint32_t sample_rate, uint8_t channels, HalAudioCallback cb, void *user_ctx) {
    (void)cb;
    SDL_AudioSpec want;
    memset(&want, 0, sizeof(want));
    want.freq = (int)sample_rate;
    want.format = AUDIO_S16SYS;
    want.channels = channels;
    want.samples = 512;
    want.callback = sdl_audio_bridge;
    want.userdata = user_ctx;
    SDL_AudioDeviceID dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (dev == 0U) {
        return false;
    }
    SDL_PauseAudioDevice(dev, 0);
    return true;
}

int main(void) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow("Zaid Asim",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 720, SDL_WINDOW_RESIZABLE);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, 320, 240);

    size_t total_alloc = ARENA_TOTAL_TIER1_BYTES + sizeof(EngineContext) + sizeof(RendererSwState) +
                         sizeof(AssetManager) + audio_state_size() + 64U;
    uint8_t *block = (uint8_t *)hal_alloc_block(total_alloc);
    if (block == NULL) {
        return 1;
    }

    uint8_t *ptr = block + ARENA_TOTAL_TIER1_BYTES;
    EngineContext *ctx = (EngineContext *)ptr; ptr += sizeof(EngineContext);
    void *render_mem = ptr; ptr += sizeof(RendererSwState);
    AssetManager *assets = (AssetManager *)ptr; ptr += sizeof(AssetManager);
    void *audio_mem = ptr;
    g_sdl_ctx = ctx;

    engine_init(ctx, block, ARENA_TOTAL_TIER1_BYTES, &g_render_sw_4bpp_vtable, render_mem, assets, audio_mem);
    audio_init(audio_mem, audio_state_size(), 22050U, 2U);

    FILE *f = fopen(RPAK_DEFAULT_PATH, "rb");
    uint8_t *rpak = NULL;
    if (f != NULL) {
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        rewind(f);
        if (sz > 0) {
            rpak = (uint8_t *)malloc((size_t)sz);
            if (rpak != NULL && fread(rpak, 1U, (size_t)sz, f) == (size_t)sz) {
                uint8_t *lru = (uint8_t *)arena_alloc(&ctx->media_arena, 64U * 1024U, 8U);
                assets_init_from_memory(assets, rpak, (size_t)sz, lru, 64U * 1024U);
            }
        }
        fclose(f);
    }

    g_render_sw_4bpp_vtable.init(render_mem, sizeof(RendererSwState), assets);
    sim_configure_viewports(ctx, 320, 240);
    hal_audio_init(22050U, 2U, NULL, ctx);

    uint32_t last = hal_time_us();
    bool running = true;
    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                running = false;
            }
        }
        uint32_t now = hal_time_us();
        uint32_t dt = now - last;
        last = now;
        uint16_t pads[4];
        uint8_t n = hal_poll_inputs(pads);
        engine_step_frame(ctx, dt, pads, n);
        const uint16_t *fb = render_sw_get_framebuffer(render_mem);
        SDL_UpdateTexture(tex, NULL, fb, 320 * 2);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
    }

    free(rpak);
    hal_free_block(block);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
