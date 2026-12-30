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
#define RPAK_DEFAULT_PATH "builds/v6/assets_tier1.rpak"
#endif

#define GAMEPAD_DEADZONE 11500

typedef struct {
    SDL_Scancode key;
    uint8_t      player;
    uint16_t     btn;
} KeyBind;

static const KeyBind k_default_key_binds[] = {
    /* Player 1 */
    { SDL_SCANCODE_W,         0U, (uint16_t)BTN_UP },
    { SDL_SCANCODE_S,         0U, (uint16_t)BTN_DOWN },
    { SDL_SCANCODE_A,         0U, (uint16_t)BTN_LEFT },
    { SDL_SCANCODE_D,         0U, (uint16_t)BTN_RIGHT },
    { SDL_SCANCODE_F,         0U, (uint16_t)BTN_A },
    { SDL_SCANCODE_SPACE,     0U, (uint16_t)BTN_A },
    { SDL_SCANCODE_E,         0U, (uint16_t)BTN_A },
    { SDL_SCANCODE_Z,         0U, (uint16_t)BTN_A },
    { SDL_SCANCODE_G,         0U, (uint16_t)BTN_B },
    { SDL_SCANCODE_Q,         0U, (uint16_t)BTN_B },
    { SDL_SCANCODE_X,         0U, (uint16_t)BTN_B },
    { SDL_SCANCODE_TAB,       0U, (uint16_t)BTN_START },
    { SDL_SCANCODE_ESCAPE,    0U, (uint16_t)BTN_START },
    { SDL_SCANCODE_GRAVE,     0U, (uint16_t)BTN_SELECT },
    { SDL_SCANCODE_C,         0U, (uint16_t)BTN_SELECT },
    { SDL_SCANCODE_LSHIFT,    0U, (uint16_t)BTN_DASH },

    /* Player 2 */
    { SDL_SCANCODE_I,         1U, (uint16_t)BTN_UP },
    { SDL_SCANCODE_K,         1U, (uint16_t)BTN_DOWN },
    { SDL_SCANCODE_J,         1U, (uint16_t)BTN_LEFT },
    { SDL_SCANCODE_L,         1U, (uint16_t)BTN_RIGHT },
    { SDL_SCANCODE_U,         1U, (uint16_t)BTN_A },
    { SDL_SCANCODE_O,         1U, (uint16_t)BTN_B },
    { SDL_SCANCODE_P,         1U, (uint16_t)BTN_START },
    { SDL_SCANCODE_Y,         1U, (uint16_t)BTN_SELECT },
    { SDL_SCANCODE_H,         1U, (uint16_t)BTN_DASH },

    /* Player 3 */
    { SDL_SCANCODE_UP,        2U, (uint16_t)BTN_UP },
    { SDL_SCANCODE_DOWN,      2U, (uint16_t)BTN_DOWN },
    { SDL_SCANCODE_LEFT,      2U, (uint16_t)BTN_LEFT },
    { SDL_SCANCODE_RIGHT,     2U, (uint16_t)BTN_RIGHT },
    { SDL_SCANCODE_RCTRL,     2U, (uint16_t)BTN_A },
    { SDL_SCANCODE_SLASH,     2U, (uint16_t)BTN_B },
    { SDL_SCANCODE_RETURN,    2U, (uint16_t)BTN_START },
    { SDL_SCANCODE_BACKSLASH, 2U, (uint16_t)BTN_SELECT },
    { SDL_SCANCODE_RSHIFT,    2U, (uint16_t)BTN_DASH },

    /* Player 4 */
    { SDL_SCANCODE_KP_8,       3U, (uint16_t)BTN_UP },
    { SDL_SCANCODE_KP_5,       3U, (uint16_t)BTN_DOWN },
    { SDL_SCANCODE_KP_4,       3U, (uint16_t)BTN_LEFT },
    { SDL_SCANCODE_KP_6,       3U, (uint16_t)BTN_RIGHT },
    { SDL_SCANCODE_KP_7,       3U, (uint16_t)BTN_A },
    { SDL_SCANCODE_KP_9,       3U, (uint16_t)BTN_B },
    { SDL_SCANCODE_KP_0,       3U, (uint16_t)BTN_START },
    { SDL_SCANCODE_KP_PERIOD,  3U, (uint16_t)BTN_SELECT },
    { SDL_SCANCODE_KP_ENTER,   3U, (uint16_t)BTN_DASH }
};

typedef struct {
    SDL_GameController *pad;
    SDL_JoystickID      instance_id;
} ControllerSlot;

static uint64_t          g_perf_freq = 0U;
static EngineContext    *g_sdl_ctx = NULL;
static SDL_AudioDeviceID g_audio_dev = 0U;
static ControllerSlot    g_controllers[MAX_LOCAL_PLAYERS];

static void sdl_open_controller_index(int device_index) {
    size_t i;
    SDL_GameController *gc;
    SDL_Joystick *joy;
    SDL_JoystickID jid;

    if (!SDL_IsGameController(device_index)) {
        return;
    }
    gc = SDL_GameControllerOpen(device_index);
    if (gc == NULL) {
        return;
    }
    joy = SDL_GameControllerGetJoystick(gc);
    jid = (joy != NULL) ? SDL_JoystickInstanceID(joy) : -1;

    for (i = 0U; i < MAX_LOCAL_PLAYERS; i++) {
        if (g_controllers[i].pad != NULL && g_controllers[i].instance_id == jid) {
            SDL_GameControllerClose(gc);
            return;
        }
    }
    for (i = 0U; i < MAX_LOCAL_PLAYERS; i++) {
        if (g_controllers[i].pad == NULL) {
            g_controllers[i].pad = gc;
            g_controllers[i].instance_id = jid;
            return;
        }
    }
    SDL_GameControllerClose(gc);
}

static void sdl_close_controller_id(SDL_JoystickID instance_id) {
    size_t i;
    for (i = 0U; i < MAX_LOCAL_PLAYERS; i++) {
        if (g_controllers[i].pad != NULL && g_controllers[i].instance_id == instance_id) {
            SDL_GameControllerClose(g_controllers[i].pad);
            g_controllers[i].pad = NULL;
            g_controllers[i].instance_id = -1;
            return;
        }
    }
}

static void sdl_close_all_controllers(void) {
    size_t i;
    for (i = 0U; i < MAX_LOCAL_PLAYERS; i++) {
        if (g_controllers[i].pad != NULL) {
            SDL_GameControllerClose(g_controllers[i].pad);
            g_controllers[i].pad = NULL;
            g_controllers[i].instance_id = -1;
        }
    }
}

static void sdl_poll_controllers(uint16_t out_pads[4]) {
    size_t i;
    for (i = 0U; i < MAX_LOCAL_PLAYERS; i++) {
        SDL_GameController *gc = g_controllers[i].pad;
        uint16_t mask = 0U;
        Sint16 ax;
        Sint16 ay;

        if (gc == NULL || !SDL_GameControllerGetAttached(gc)) {
            continue;
        }
        if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_UP))    mask |= (uint16_t)BTN_UP;
        if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_DOWN))  mask |= (uint16_t)BTN_DOWN;
        if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_LEFT))  mask |= (uint16_t)BTN_LEFT;
        if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) mask |= (uint16_t)BTN_RIGHT;
        if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_A))          mask |= (uint16_t)BTN_A;
        if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_B))          mask |= (uint16_t)BTN_B;
        if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_X))          mask |= (uint16_t)BTN_B;
        if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_Y))          mask |= (uint16_t)BTN_DASH;
        if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_LEFTSHOULDER))  mask |= (uint16_t)BTN_DASH;
        if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) mask |= (uint16_t)BTN_DASH;
        if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_START))      mask |= (uint16_t)BTN_START;
        if (SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_BACK))       mask |= (uint16_t)BTN_SELECT;

        ax = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX);
        ay = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY);
        if (ay < -GAMEPAD_DEADZONE)     mask |= (uint16_t)BTN_UP;
        else if (ay > GAMEPAD_DEADZONE) mask |= (uint16_t)BTN_DOWN;
        if (ax < -GAMEPAD_DEADZONE)     mask |= (uint16_t)BTN_LEFT;
        else if (ax > GAMEPAD_DEADZONE) mask |= (uint16_t)BTN_RIGHT;

        out_pads[i] |= mask;
    }
}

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
    int num_keys = 0;
    const Uint8 *k = SDL_GetKeyboardState(&num_keys);
    size_t i;
    size_t bind_count = sizeof(k_default_key_binds) / sizeof(k_default_key_binds[0]);

    memset(out_pads, 0, sizeof(uint16_t) * 4U);

    if (k != NULL && num_keys > 0) {
        for (i = 0U; i < bind_count; i++) {
            int sc = (int)k_default_key_binds[i].key;
            if (sc >= 0 && sc < num_keys && k[sc] != 0U) {
                uint8_t p = k_default_key_binds[i].player;
                if (p < 4U) {
                    out_pads[p] |= k_default_key_binds[i].btn;
                }
            }
        }
    }

    sdl_poll_controllers(out_pads);
    return (g_sdl_ctx != NULL) ? g_sdl_ctx->local_players : 1U;
}

bool hal_storage_read(const char *slot_name, uint8_t *buf, size_t max_len, size_t *out_len) {
    FILE *f = fopen(slot_name, "rb");
    size_t n;
    if (f == NULL) {
        return false;
    }
    n = fread(buf, 1U, max_len, f);
    fclose(f);
    if (out_len != NULL) {
        *out_len = n;
    }
    return (n > 0U);
}

bool hal_storage_write_atomic(const char *slot_name, const uint8_t *buf, size_t len) {
    char tmp[256];
    FILE *f;
    size_t w;
    snprintf(tmp, sizeof(tmp), "%s.tmp", slot_name);
    f = fopen(tmp, "wb");
    if (f == NULL) {
        return false;
    }
    w = fwrite(buf, 1U, len, f);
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
    uint32_t frames;
    if (len <= 0) {
        return;
    }
    frames = (uint32_t)len / 4U;
    if (ctx != NULL && ctx->audio_mem != NULL) {
        audio_process_commands(ctx->audio_mem, ctx);
        audio_render_block(ctx->audio_mem, out, frames, &ctx->av_sync);
    } else {
        memset(stream, 0, (size_t)len);
    }
}

bool hal_audio_init(uint32_t sample_rate, uint8_t channels, HalAudioCallback cb, void *user_ctx) {
    SDL_AudioSpec want;
    (void)cb;
    memset(&want, 0, sizeof(want));
    want.freq = (int)sample_rate;
    want.format = AUDIO_S16SYS;
    want.channels = channels;
    want.samples = 512;
    want.callback = sdl_audio_bridge;
    want.userdata = user_ctx;
    g_audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (g_audio_dev == 0U) {
        return false;
    }
    SDL_PauseAudioDevice(g_audio_dev, 0);
    return true;
}

int main(void) {
    SDL_Window *win;
    SDL_Renderer *ren;
    SDL_Texture *tex;
    uint8_t *block;
    EngineContext *ctx;
    size_t ctx_aligned;
    void *render_mem;
    AssetManager *assets;
    void *audio_mem;
    uint8_t *lru_mem;
    FILE *f;
    uint8_t *rpak = NULL;
    size_t rpak_len = 0U;
    int i;
    int num_joy;
    uint32_t last;
    bool running = true;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    memset(g_controllers, 0, sizeof(g_controllers));
    for (i = 0; i < (int)MAX_LOCAL_PLAYERS; i++) {
        g_controllers[i].instance_id = -1;
    }
    num_joy = SDL_NumJoysticks();
    for (i = 0; i < num_joy; i++) {
        sdl_open_controller_index(i);
    }

    win = SDL_CreateWindow("Zaid Asim",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 720, SDL_WINDOW_RESIZABLE);
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, 320, 240);
    if (win == NULL || ren == NULL || tex == NULL) {
        fprintf(stderr, "SDL window/renderer/texture creation failed: %s\n", SDL_GetError());
        if (tex != NULL) SDL_DestroyTexture(tex);
        if (ren != NULL) SDL_DestroyRenderer(ren);
        if (win != NULL) SDL_DestroyWindow(win);
        sdl_close_all_controllers();
        SDL_Quit();
        return 1;
    }

    /* Single Tier 1 memory block (350 KB exact) partitioned across all subsystems */
    block = (uint8_t *)hal_alloc_block(ARENA_TOTAL_TIER1_BYTES);
    if (block == NULL) {
        SDL_DestroyTexture(tex);
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        sdl_close_all_controllers();
        SDL_Quit();
        return 1;
    }

    ctx_aligned = (sizeof(EngineContext) + 7U) & ~((size_t)7U);
    if (ctx_aligned > ARENA_SESSION_BYTES) {
        hal_free_block(block);
        SDL_DestroyTexture(tex);
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        sdl_close_all_controllers();
        SDL_Quit();
        return 1;
    }

    ctx = (EngineContext *)(block + ARENA_PERMANENT_BYTES);
    if (!engine_init(ctx, block, ARENA_TOTAL_TIER1_BYTES,
                     &g_render_sw_4bpp_vtable, NULL, NULL, NULL)) {
        hal_free_block(block);
        SDL_DestroyTexture(tex);
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        sdl_close_all_controllers();
        SDL_Quit();
        return 2;
    }
    ctx->session_arena.offset = ctx_aligned;

    render_mem = arena_alloc(&ctx->media_arena, sizeof(RendererSwState), 8U);
    assets     = (AssetManager *)arena_alloc(&ctx->media_arena, sizeof(AssetManager), 8U);
    audio_mem  = arena_alloc(&ctx->media_arena, audio_state_size(), 8U);
    lru_mem    = (uint8_t *)arena_alloc(&ctx->media_arena, 64U * 1024U, 8U);
    if (render_mem == NULL || assets == NULL || audio_mem == NULL || lru_mem == NULL) {
        fprintf(stderr, "Tier 1 MediaArena exhausted\n");
        hal_free_block(block);
        SDL_DestroyTexture(tex);
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        sdl_close_all_controllers();
        SDL_Quit();
        return 3;
    }

    ctx->render_mem = render_mem;
    ctx->assets     = assets;
    ctx->audio_mem  = audio_mem;
    g_sdl_ctx = ctx;

    audio_init(audio_mem, audio_state_size(), 22050U, 2U);

    f = fopen(RPAK_DEFAULT_PATH, "rb");
    if (f != NULL) {
        long sz;
        if (fseek(f, 0, SEEK_END) == 0) {
            sz = ftell(f);
            rewind(f);
            if (sz > 0) {
                rpak = (uint8_t *)hal_alloc_block((size_t)sz);
                if (rpak != NULL) {
                    rpak_len = fread(rpak, 1U, (size_t)sz, f);
                    if (rpak_len == (size_t)sz) {
                        assets_init_from_memory(assets, rpak, rpak_len, lru_mem, 64U * 1024U);
                    }
                }
            }
        }
        fclose(f);
    }

    g_render_sw_4bpp_vtable.init(render_mem, sizeof(RendererSwState), assets);
    sim_configure_viewports(ctx, 320, 240);
    hal_audio_init(22050U, 2U, NULL, ctx);

    last = hal_time_us();
    while (running) {
        SDL_Event ev;
        uint32_t now;
        uint32_t dt;
        uint16_t pads[4];
        uint8_t n;
        const uint16_t *fb;

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                running = false;
            } else if (ev.type == SDL_CONTROLLERDEVICEADDED) {
                sdl_open_controller_index(ev.cdevice.which);
            } else if (ev.type == SDL_CONTROLLERDEVICEREMOVED) {
                sdl_close_controller_id(ev.cdevice.which);
            }
        }
        now = hal_time_us();
        dt = now - last;
        last = now;
        n = hal_poll_inputs(pads);
        engine_step_frame(ctx, dt, pads, n);
        fb = render_sw_get_framebuffer(render_mem);
        if (fb != NULL) {
            SDL_UpdateTexture(tex, NULL, fb, 320 * 2);
            SDL_RenderClear(ren);
            SDL_RenderCopy(ren, tex, NULL, NULL);
            SDL_RenderPresent(ren);
        }
    }

    if (g_audio_dev != 0U) {
        SDL_CloseAudioDevice(g_audio_dev);
        g_audio_dev = 0U;
    }
    sdl_close_all_controllers();
    if (rpak != NULL) {
        hal_free_block(rpak);
    }
    hal_free_block(block);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
