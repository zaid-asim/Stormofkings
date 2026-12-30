#include "hal.h"
#include "engine_types.h"
#include "mod_sim.h"
#include "mod_assets.h"
#include "render_sw_4bpp.h"
#include "mod_audio.h"
#include "world_maps.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef RPAK_DEFAULT_PATH
#define RPAK_DEFAULT_PATH "builds/v5/assets_tier1.rpak"
#endif

uint32_t hal_time_us(void) { return 0U; }
void hal_sleep_us(uint32_t us) { (void)us; }
void *hal_alloc_block(size_t bytes) { return calloc(1U, bytes); }
void hal_free_block(void *ptr) { free(ptr); }
uint8_t hal_poll_inputs(uint16_t out_pads[4]) {
    memset(out_pads, 0, sizeof(uint16_t) * 4U);
    return 1U;
}
bool hal_storage_read(const char *s, uint8_t *b, size_t m, size_t *o) {
    (void)s; (void)b; (void)m;
    if (o != NULL) *o = 0U;
    return false;
}
bool hal_storage_write_atomic(const char *s, const uint8_t *b, size_t l) {
    (void)s; (void)b; (void)l;
    return false;
}
bool hal_audio_init(uint32_t sr, uint8_t ch, HalAudioCallback cb, void *ctx) {
    (void)sr; (void)ch; (void)cb; (void)ctx;
    return true;
}

static void save_fb_ppm(const char *path, const uint16_t *fb) {
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        return;
    }
    fprintf(f, "P6\n320 240\n255\n");
    for (size_t i = 0U; i < 320U * 240U; i++) {
        uint16_t c = fb[i];
        uint8_t r = (uint8_t)((c >> 11) & 0x1FU);
        uint8_t g = (uint8_t)((c >> 5) & 0x3FU);
        uint8_t b = (uint8_t)(c & 0x1FU);
        uint8_t rgb[3];
        rgb[0] = (uint8_t)((r << 3) | (r >> 2));
        rgb[1] = (uint8_t)((g << 2) | (g >> 4));
        rgb[2] = (uint8_t)((b << 3) | (b >> 2));
        fwrite(rgb, 1U, 3U, f);
    }
    fclose(f);
    printf("Saved %s\n", path);
}

static void write_u32(FILE *f, uint32_t v) {
    uint8_t b[4];
    b[0] = (uint8_t)(v & 0xFFU);
    b[1] = (uint8_t)((v >> 8) & 0xFFU);
    b[2] = (uint8_t)((v >> 16) & 0xFFU);
    b[3] = (uint8_t)((v >> 24) & 0xFFU);
    fwrite(b, 1U, 4U, f);
}

static void write_u16(FILE *f, uint16_t v) {
    uint8_t b[2];
    b[0] = (uint8_t)(v & 0xFFU);
    b[1] = (uint8_t)((v >> 8) & 0xFFU);
    fwrite(b, 1U, 2U, f);
}

static void export_wav_preview(const char *path, EngineContext *ctx) {
    const uint32_t sr = 22050U;
    const uint32_t ch = 2U;
    const uint32_t seconds = 12U;
    const uint32_t total_frames = sr * seconds;
    const uint32_t data_bytes = total_frames * ch * 2U;

    FILE *f = fopen(path, "wb");
    if (f == NULL) return;
    fwrite("RIFF", 1U, 4U, f);
    write_u32(f, 36U + data_bytes);
    fwrite("WAVEfmt ", 1U, 8U, f);
    write_u32(f, 16U);
    write_u16(f, 1U);
    write_u16(f, (uint16_t)ch);
    write_u32(f, sr);
    write_u32(f, sr * ch * 2U);
    write_u16(f, (uint16_t)(ch * 2U));
    write_u16(f, 16U);
    fwrite("data", 1U, 4U, f);
    write_u32(f, data_bytes);

    int16_t buf[512U * 2U];
    AudioVisSync av;
    memset(&av, 0, sizeof(av));
    uint32_t written = 0U;
    while (written < total_frames) {
        uint32_t block = (total_frames - written > 512U) ? 512U : (total_frames - written);
        if (written == 0U) {
            AudioCmd c = { (uint8_t)AUD_CMD_SET_MAJOR_ZONE, ZONE_VILLAGE, 255U, 128U, 0U, 0U };
            audio_push_cmd(ctx, c);
            AudioCmd sp = { (uint8_t)AUD_CMD_SET_ACOUSTIC_SPACE, SPACE_OUTDOOR, 0U, 128U, 0U, 0U };
            audio_push_cmd(ctx, sp);
        } else if (written >= sr * 4U && written < sr * 4U + 512U) {
            AudioCmd sp = { (uint8_t)AUD_CMD_SET_ACOUSTIC_SPACE, SPACE_WOOD_INTERIOR, 0U, 128U, 0U, 0U };
            audio_push_cmd(ctx, sp);
        } else if (written >= sr * 7U && written < sr * 7U + 512U) {
            AudioCmd c = { (uint8_t)AUD_CMD_SET_MAJOR_ZONE, ZONE_DUNGEON, 255U, 128U, 0U, 0U };
            audio_push_cmd(ctx, c);
            AudioCmd t = { (uint8_t)AUD_CMD_SET_TENSION, 0U, 220U, 128U, 0U, 0U };
            audio_push_cmd(ctx, t);
        }
        audio_process_commands(ctx->audio_mem, ctx);
        audio_render_block(ctx->audio_mem, buf, block, &av);
        fwrite(buf, sizeof(int16_t), block * ch, f);
        written += block;
    }
    fclose(f);
    printf("Saved %s\n", path);
}

int main(void) {
    size_t total = ARENA_TOTAL_TIER1_BYTES + sizeof(EngineContext) + sizeof(RendererSwState) +
                   sizeof(AssetManager) + audio_state_size() + 64U;
    uint8_t *block = (uint8_t *)calloc(1U, total);
    if (block == NULL) return 1;

    uint8_t *p = block + ARENA_TOTAL_TIER1_BYTES;
    EngineContext *ctx = (EngineContext *)p; p += sizeof(EngineContext);
    void *rmem = p; p += sizeof(RendererSwState);
    AssetManager *assets = (AssetManager *)p; p += sizeof(AssetManager);
    void *amem = p;

    engine_init(ctx, block, ARENA_TOTAL_TIER1_BYTES, &g_render_sw_4bpp_vtable, rmem, assets, amem);
    audio_init(amem, audio_state_size(), 22050U, 2U);

    uint8_t *rpak = NULL;
    FILE *f = fopen(RPAK_DEFAULT_PATH, "rb");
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

    g_render_sw_4bpp_vtable.init(rmem, sizeof(RendererSwState), assets);
    sim_configure_viewports(ctx, 320, 240);

    uint16_t pads[4] = { 0U, 0U, 0U, 0U };
    ctx->app_mode = APP_MODE_TITLE;
    engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    save_fb_ppm("build/preview_title.ppm", render_sw_get_framebuffer(rmem));

    ctx->app_mode = APP_MODE_CUSTOMIZE;
    ctx->profiles[0].custom.hair_style = 3U;
    ctx->profiles[0].custom.tunic_palette = 5U;
    ctx->profiles[0].custom.cloak_style = 2U;
    engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    save_fb_ppm("build/preview_customize.ppm", render_sw_get_framebuffer(rmem));

    sim_start_new_game(ctx, 1U);
    sim_configure_viewports(ctx, 320, 240);
    for (int i = 0; i < 6; i++) {
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    }
    save_fb_ppm("build/preview_village.ppm", render_sw_get_framebuffer(rmem));

    sim_start_new_game(ctx, 4U);
    sim_configure_viewports(ctx, 320, 240);
    const RomMapTemplate *dmap = world_get_map_template(ROOM_ID_DUNGEON_F1);
    const RomMapTemplate *tmap = world_get_map_template(ROOM_ID_TEMPLE);
    const RomMapTemplate *gmap = world_get_map_template(ROOM_ID_GYM);
    if (dmap != NULL) sim_enter_room(ctx, 1U, ROOM_ID_DUNGEON_F1, dmap->spawn_x, dmap->spawn_y, dmap->spawn_z, DIR_SOUTH, true);
    if (tmap != NULL) sim_enter_room(ctx, 2U, ROOM_ID_TEMPLE, tmap->spawn_x, tmap->spawn_y, tmap->spawn_z, DIR_NORTH, true);
    if (gmap != NULL) sim_enter_room(ctx, 3U, ROOM_ID_GYM, gmap->spawn_x, gmap->spawn_y, gmap->spawn_z, DIR_NORTH, true);
    ctx->av_sync.stalker_heartbeat = 180U;
    for (int i = 0; i < 6; i++) {
        engine_step_frame(ctx, SIM_TICK_US, pads, 4U);
    }
    save_fb_ppm("build/preview_split4.ppm", render_sw_get_framebuffer(rmem));

    export_wav_preview("build/preview_audio.wav", ctx);

    free(rpak);
    free(block);
    return 0;
}
