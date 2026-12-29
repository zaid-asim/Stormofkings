#ifndef RELIC_MOD_SIM_H
#define RELIC_MOD_SIM_H

#include "engine_types.h"

bool engine_init(
    EngineContext *ctx,
    uint8_t *memory_block,
    size_t block_size,
    const RendererVTable *renderer,
    void *render_mem,
    struct AssetManager *assets,
    void *audio_mem
);

void engine_set_local_players(EngineContext *ctx, uint8_t count);

void sim_configure_viewports(EngineContext *ctx, int16_t screen_w, int16_t screen_h);

void engine_step_frame(
    EngineContext *ctx,
    uint32_t dt_us,
    const uint16_t raw_pads[4],
    uint8_t active_pad_count
);

void sim_tick_60hz(EngineContext *ctx);

void sim_get_actor_world_pos(const Actor *a, int32_t *out_wx, int32_t *out_wy);

void sim_spawn_dungeon_floor(EngineContext *ctx, uint8_t room_id, uint8_t floor_num);

void sim_trigger_midnight_rollover(EngineContext *ctx);

bool sim_check_tile_collision(
    const EngineContext *ctx,
    uint8_t room_id,
    int16_t x,
    int16_t y,
    uint8_t z
);

void sim_apply_noise(
    EngineContext *ctx,
    uint8_t room_id,
    int16_t x,
    int16_t y,
    uint8_t radius
);

void sim_open_dialogue(EngineContext *ctx, const char *text);

void sim_enter_room(
    EngineContext *ctx,
    uint8_t player_idx,
    uint8_t dst_room_id,
    int16_t dst_x,
    int16_t dst_y,
    uint8_t dst_z,
    uint8_t dst_dir,
    bool is_major_zone
);

void sim_start_new_game(EngineContext *ctx, uint8_t player_count);

#endif /* RELIC_MOD_SIM_H */
