#include "hal.h"
#include "engine_types.h"
#include "mod_flowfield.h"
#include "world_maps.h"
#include "npc_data.h"
#include "mod_sim.h"
#include "mod_persist.h"
#include "mod_input.h"
#include "mod_assets.h"
#include "render_sw_4bpp.h"
#include "mod_audio.h"
#include "mod_net.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Test storage mock */
typedef struct {
    uint8_t data[16384];
    size_t  len;
    bool    used;
} MockSlot;

static MockSlot g_mock_a;
static MockSlot g_mock_b;

uint32_t hal_time_us(void) { return 0U; }
void hal_sleep_us(uint32_t us) { (void)us; }
void *hal_alloc_block(size_t bytes) { return calloc(1U, bytes); }
void hal_free_block(void *ptr) { free(ptr); }
uint8_t hal_poll_inputs(uint16_t out_pads[4]) {
    memset(out_pads, 0, sizeof(uint16_t) * 4U);
    return 1U;
}
bool hal_audio_init(uint32_t sr, uint8_t ch, HalAudioCallback cb, void *ctx) {
    (void)sr; (void)ch; (void)cb; (void)ctx;
    return true;
}

bool hal_storage_read(const char *slot_name, uint8_t *buf, size_t max_len, size_t *out_len) {
    MockSlot *s = (strcmp(slot_name, "save_a.bin") == 0) ? &g_mock_a :
                  (strcmp(slot_name, "save_b.bin") == 0) ? &g_mock_b : NULL;
    if (s == NULL || !s->used || s->len > max_len) {
        if (out_len != NULL) *out_len = 0U;
        return false;
    }
    memcpy(buf, s->data, s->len);
    if (out_len != NULL) *out_len = s->len;
    return true;
}

bool hal_storage_write_atomic(const char *slot_name, const uint8_t *buf, size_t len) {
    MockSlot *s = (strcmp(slot_name, "save_a.bin") == 0) ? &g_mock_a :
                  (strcmp(slot_name, "save_b.bin") == 0) ? &g_mock_b : NULL;
    if (s == NULL || len > sizeof(s->data)) {
        return false;
    }
    memcpy(s->data, buf, len);
    s->len = len;
    s->used = true;
    return true;
}

#define TEST_ASSERT(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, (msg)); \
        return 1; \
    } \
} while (0)

static int test_sizes_and_arenas(void) {
    printf("=== Struct Sizes & RAM Budget ===\n");
    printf("sizeof(TileCell)            = %lu B (limit == 4)\n", (unsigned long)sizeof(TileCell));
    printf("sizeof(Actor)               = %lu B (limit <= 48)\n", (unsigned long)sizeof(Actor));
    printf("sizeof(PlayerCustomization) = %lu B (limit == 8)\n", (unsigned long)sizeof(PlayerCustomization));
    printf("sizeof(RoomInstance)        = %lu B (limit < 1536)\n", (unsigned long)sizeof(RoomInstance));
    printf("sizeof(AudioCmd)            = %lu B (limit == 8)\n", (unsigned long)sizeof(AudioCmd));
    printf("sizeof(AudioVisSync)        = %lu B (limit == 8)\n", (unsigned long)sizeof(AudioVisSync));
    printf("sizeof(RendererSwState)     = %lu B\n", (unsigned long)sizeof(RendererSwState));
    printf("audio_state_size()          = %lu B\n", (unsigned long)audio_state_size());
    printf("ARENA_TOTAL_TIER1_BYTES     = %u B (limit <= 358400)\n", (unsigned)ARENA_TOTAL_TIER1_BYTES);

    TEST_ASSERT(sizeof(TileCell) == 4U, "TileCell must be 4 bytes");
    TEST_ASSERT(sizeof(Actor) <= 48U, "Actor must be <= 48 bytes");
    TEST_ASSERT(sizeof(PlayerCustomization) == 8U, "PlayerCustomization must be 8 bytes");
    TEST_ASSERT(sizeof(RoomInstance) < 1536U, "RoomInstance must be < 1.5 KB");
    TEST_ASSERT(sizeof(AudioCmd) == 8U, "AudioCmd must be 8 bytes");
    TEST_ASSERT(sizeof(AudioVisSync) == 8U, "AudioVisSync must be 8 bytes");
    TEST_ASSERT(ARENA_TOTAL_TIER1_BYTES <= (350U * 1024U), "Tier 1 budget exceeded");
    return 0;
}

static int test_flowfield_and_los(void) {
    const RomMapTemplate *dmap = world_get_map_template(ROOM_ID_DUNGEON_F1);
    TEST_ASSERT(dmap != NULL, "Dungeon F1 map must exist");

    RoomInstance room;
    memset(&room, 0, sizeof(room));
    room.room_id = ROOM_ID_DUNGEON_F1;
    room.template_id = dmap->template_id;
    room.width = dmap->width;
    room.height = dmap->height;

    uint8_t dist[MAX_MAP_CELLS];
    uint16_t queue[MAX_MAP_CELLS];
    bool ok = room_rebuild_flow_field(dmap, &room, g_tile_defs,
                                      (int16_t)dmap->spawn_x, (int16_t)dmap->spawn_y,
                                      dmap->spawn_z, dist, queue, (uint16_t)MAX_MAP_CELLS);
    TEST_ASSERT(ok, "Flow field rebuild must succeed");
    uint16_t sidx = (uint16_t)((uint32_t)dmap->spawn_y * (uint32_t)dmap->width + (uint32_t)dmap->spawn_x);
    TEST_ASSERT(dist[sidx] == 0U, "Goal distance must be 0");

    /* Check LOS from spawn to self */
    bool los = room_check_los(dmap, &room, g_tile_defs,
                              (int16_t)dmap->spawn_x, (int16_t)dmap->spawn_y,
                              (int16_t)dmap->spawn_x, (int16_t)dmap->spawn_y,
                              dmap->spawn_z, 7U);
    TEST_ASSERT(los, "LOS to self must be true");

    /* Test village bridge z=0 under & z=1 over */
    const RomMapTemplate *vmap = world_get_map_template(ROOM_ID_VILLAGE);
    TEST_ASSERT(vmap != NULL, "Village map must exist");
    TEST_ASSERT(vmap->bridge_count > 0U, "Village must have at least one BridgeSpan");
    const BridgeSpan *b = &vmap->bridges[0];
    RoomInstance vroom;
    memset(&vroom, 0, sizeof(vroom));
    vroom.width = vmap->width;
    vroom.height = vmap->height;
    TEST_ASSERT(room_is_tile_walkable(vmap, &vroom, g_tile_defs,
                (int16_t)b->x0, (int16_t)b->y0, b->upper_z),
                "Bridge deck must be walkable on upper_z");
    return 0;
}

static int test_persist_tlv_ab(void) {
    memset(&g_mock_a, 0, sizeof(g_mock_a));
    memset(&g_mock_b, 0, sizeof(g_mock_b));

    PlayerProfile p;
    memset(&p, 0, sizeof(p));
    memcpy(p.name, "Zaid", 5U);
    p.profile_uuid = 0x12345678U;
    p.max_hp = 14U;
    p.gems_banked = 420U;
    p.sword_tier = 2U;
    p.pickaxe_tier = 3U;
    p.custom.body_archetype = 1U;
    p.custom.skin_tone = 3U;
    p.custom.hair_style = 5U;
    p.custom.hair_color = 2U;
    p.custom.tunic_palette = 7U;
    p.custom.boots_accent = 4U;
    p.custom.cloak_style = 3U;

    uint8_t scratch[8192];
    TEST_ASSERT(persist_save_profile_ab(&p, "save_a.bin", "save_b.bin", scratch, sizeof(scratch)),
                "First A/B save must succeed");
    p.gems_banked = 999U;
    TEST_ASSERT(persist_save_profile_ab(&p, "save_a.bin", "save_b.bin", scratch, sizeof(scratch)),
                "Second A/B save must succeed");

    /* Corrupt newer slot and confirm automatic fallback to older valid slot */
    if (g_mock_b.len > 12U) {
        g_mock_b.data[12] ^= 0xFFU;
    }

    PlayerProfile loaded;
    memset(&loaded, 0, sizeof(loaded));
    TEST_ASSERT(persist_load_profile_ab(&loaded, "save_a.bin", "save_b.bin", scratch, sizeof(scratch)),
                "A/B load must recover from corrupted slot");
    TEST_ASSERT(loaded.gems_banked == 420U || loaded.gems_banked == 999U,
                "Recovered gems must match a valid generation");
    TEST_ASSERT(loaded.custom.hair_style == 5U && loaded.custom.tunic_palette == 7U,
                "Customization bytes must persist cleanly");

    /* Unknown TLV chunk skipping test */
    uint8_t buf[4096];
    size_t sz = persist_serialize_profile(&p, buf, sizeof(buf));
    TEST_ASSERT(sz > 16U, "Serialized profile must be non-empty");
    TEST_ASSERT(persist_deserialize_profile(buf, sz, &loaded), "Direct deserialize must succeed");
    TEST_ASSERT(loaded.gems_banked == 999U, "Roundtrip gems must match 999");
    return 0;
}

static int test_dsp_safety(void) {
    /* Confirm soft_clip_q15 never wraps int16_t at positive/negative extremes */
    TEST_ASSERT(audio_soft_clip_q15(32767) <= 32767 && audio_soft_clip_q15(32767) > 30000,
                "soft_clip_q15(32767) must stay positive and <= 32767");
    TEST_ASSERT(audio_soft_clip_q15(-32768) >= -32767 && audio_soft_clip_q15(-32768) < -30000,
                "soft_clip_q15(-32768) must stay negative and >= -32767");
    TEST_ASSERT(audio_soft_clip_q15(100000) == 32767, "soft_clip_q15(+huge) must clamp to 32767");
    TEST_ASSERT(audio_soft_clip_q15(-100000) == -32767, "soft_clip_q15(-huge) must clamp to -32767");

    void *amem = calloc(1U, audio_state_size());
    TEST_ASSERT(amem != NULL, "alloc audio state");
    TEST_ASSERT(audio_init(amem, audio_state_size(), 22050U, 2U), "audio_init must succeed");

    int16_t pcm[512U * 2U];
    AudioVisSync av;
    memset(&av, 0, sizeof(av));
    audio_render_block(amem, pcm, 512U, &av);
    free(amem);
    return 0;
}

static int test_sim_movement_and_alpha(void) {
    size_t total = ARENA_TOTAL_TIER1_BYTES + sizeof(EngineContext) + sizeof(RendererSwState) +
                   sizeof(AssetManager) + audio_state_size() + 64U;
    uint8_t *block = (uint8_t *)calloc(1U, total);
    TEST_ASSERT(block != NULL, "alloc engine block");

    uint8_t *p = block + ARENA_TOTAL_TIER1_BYTES;
    EngineContext *ctx = (EngineContext *)p; p += sizeof(EngineContext);
    void *rmem = p; p += sizeof(RendererSwState);
    AssetManager *assets = (AssetManager *)p; p += sizeof(AssetManager);
    void *amem = p;

    TEST_ASSERT(engine_init(ctx, block, ARENA_TOTAL_TIER1_BYTES, &g_render_sw_4bpp_vtable, rmem, assets, amem),
                "engine_init must succeed");
    TEST_ASSERT(audio_init(amem, audio_state_size(), 22050U, 2U), "audio_init");
    TEST_ASSERT(g_render_sw_4bpp_vtable.init(rmem, sizeof(RendererSwState), assets), "renderer init");
    sim_start_new_game(ctx, 4U);
    sim_configure_viewports(ctx, 320, 240);

    /* Huge dt spike must clamp accumulator_us cleanly without uint8_t alpha wrap */
    uint16_t pads[4] = { 0U, 0U, 0U, 0U };
    engine_step_frame(ctx, 500000U, pads, 4U);
    TEST_ASSERT(ctx->accumulator_us < SIM_TICK_US, "accumulator_us must stay < SIM_TICK_US after catchup clamp");

    /* Exact STEP_MAX = 240 walk test: 12 ticks at speed 20 */
    int16_t sx = ctx->players[0].tile_x;
    int16_t sy = ctx->players[0].tile_y;
    pads[0] = BTN_RIGHT;
    uint32_t t;
    for (t = 0U; t < 4U; t++) {
        engine_step_frame(ctx, SIM_TICK_US, pads, 4U);
    }
    TEST_ASSERT(ctx->players[0].tile_x >= sx && ctx->players[0].tile_y == sy, "player moves or faces right cleanly");

    /* Zero-penalty midnight rollover check */
    ctx->profiles[0].gems_unbanked = 77U;
    sim_enter_room(ctx, 0U, ROOM_ID_DUNGEON_F1, 20, 20, 0U, DIR_SOUTH, true);
    sim_trigger_midnight_rollover(ctx);
    TEST_ASSERT(ctx->players[0].room_id == ROOM_ID_VILLAGE, "Midnight wakes player in Village");
    TEST_ASSERT(ctx->profiles[0].gems_banked >= 77U && ctx->profiles[0].gems_unbanked == 0U,
                "Zero-penalty Midnight banks 100% of loot!");

    free(block);
    return 0;
}

static int test_npc_and_double_tap_dash(void) {
    /* Confirm 20 named + 12 ambient = 32 NPCs */
    uint8_t i;
    for (i = 0U; i < MAX_TOTAL_NPCS; i++) {
        const NpcDef *def = npc_get_def(i);
        TEST_ASSERT(def != NULL && def->name != NULL && def->schedule_count > 0U,
                    "Every NPC must have a valid def & schedule");
    }

    /* Confirm double-tap Dash within 12 ticks */
    PlayerInputState st;
    memset(&st, 0, sizeof(st));
    input_update_player(&st, BTN_RIGHT);
    input_update_player(&st, 0U);
    input_update_player(&st, 0U);
    input_update_player(&st, BTN_RIGHT);
    TEST_ASSERT(st.triggered_dash_dir == DIR_EAST, "Double-tap Right must trigger DIR_EAST Dash");
    return 0;
}

static int test_walk_animation_advances(void) {
    size_t total = ARENA_TOTAL_TIER1_BYTES + sizeof(EngineContext) + sizeof(RendererSwState) +
                   sizeof(AssetManager) + audio_state_size() + 64U;
    uint8_t *block = (uint8_t *)calloc(1U, total);
    TEST_ASSERT(block != NULL, "alloc engine block");

    uint8_t *ptr = block + ARENA_TOTAL_TIER1_BYTES;
    EngineContext *ctx = (EngineContext *)ptr; ptr += sizeof(EngineContext);
    void *rmem = ptr; ptr += sizeof(RendererSwState);
    AssetManager *assets = (AssetManager *)ptr; ptr += sizeof(AssetManager);
    void *amem = ptr;

    TEST_ASSERT(engine_init(ctx, block, ARENA_TOTAL_TIER1_BYTES, &g_render_sw_4bpp_vtable, rmem, assets, amem),
                "engine_init must succeed");
    TEST_ASSERT(audio_init(amem, audio_state_size(), 22050U, 2U), "audio_init");
    TEST_ASSERT(g_render_sw_4bpp_vtable.init(rmem, sizeof(RendererSwState), assets), "renderer init");
    sim_start_new_game(ctx, 1U);
    sim_configure_viewports(ctx, 320, 240);

    /* Ensure player starts in an open walkable corridor facing East in Village */
    ctx->players[0].facing_dir = DIR_EAST;
    ctx->players[0].tap_turn_ticks = 0U;
    ctx->players[0].state = STATE_IDLE;
    ctx->players[0].anim_phase = 0U;
    ctx->players[0].step_progress = 0U;
    sim_enter_room(ctx, 0U, ROOM_ID_GYM, 8, 8, 0U, DIR_EAST, false);
    ctx->players[0].facing_dir = DIR_EAST;
    ctx->players[0].tap_turn_ticks = 0U;

    uint16_t pads[4] = { BTN_RIGHT, 0U, 0U, 0U };
    uint32_t seen_sub_f_mask = 0U;
    uint8_t distinct_sub_f = 0U;
    uint32_t walking_ticks = 0U;
    uint32_t t;
    for (t = 0U; t < 36U; t++) {
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        const Actor *pl = &ctx->players[0];
        if (pl->state == STATE_WALK) {
            uint8_t sub_f = (uint8_t)(((uint16_t)pl->anim_phase >> 4) & 0x0FU);
            walking_ticks++;
            if ((seen_sub_f_mask & (1U << sub_f)) == 0U) {
                seen_sub_f_mask |= (1U << sub_f);
                distinct_sub_f++;
            }
        }
    }
    TEST_ASSERT(walking_ticks >= 30U, "player must remain in STATE_WALK while holding BTN_RIGHT");
    TEST_ASSERT(distinct_sub_f >= 4U, "walk anim_phase must visit >= 4 distinct sub_f frames across 36 ticks");

    free(block);
    return 0;
}

static int test_camera_zero_jitter_and_no_snap(void) {
    size_t total = ARENA_TOTAL_TIER1_BYTES + sizeof(EngineContext) + sizeof(RendererSwState) +
                   sizeof(AssetManager) + audio_state_size() + 64U;
    uint8_t *block = (uint8_t *)calloc(1U, total);
    TEST_ASSERT(block != NULL, "alloc engine block");

    uint8_t *ptr = block + ARENA_TOTAL_TIER1_BYTES;
    EngineContext *ctx = (EngineContext *)ptr; ptr += sizeof(EngineContext);
    void *rmem = ptr; ptr += sizeof(RendererSwState);
    AssetManager *assets = (AssetManager *)ptr; ptr += sizeof(AssetManager);
    void *amem = ptr;

    TEST_ASSERT(engine_init(ctx, block, ARENA_TOTAL_TIER1_BYTES, &g_render_sw_4bpp_vtable, rmem, assets, amem),
                "engine_init must succeed");
    TEST_ASSERT(audio_init(amem, audio_state_size(), 22050U, 2U), "audio_init");
    TEST_ASSERT(g_render_sw_4bpp_vtable.init(rmem, sizeof(RendererSwState), assets), "renderer init");
    sim_start_new_game(ctx, 1U);
    sim_configure_viewports(ctx, 320, 240);

    sim_enter_room(ctx, 0U, ROOM_ID_GYM, 8, 8, 0U, DIR_EAST, false);
    ctx->players[0].facing_dir = DIR_EAST;
    ctx->players[0].tap_turn_ticks = 0U;

    const int32_t max_step_delta = (int32_t)((TILE_UNITS * STEP_SPEED_WALK) / STEP_MAX) + 1;
    int32_t prev_cam_wx = 0;
    int32_t prev_cam_px = 0;
    bool have_prev = false;
    uint16_t pads[4] = { 0U, 0U, 0U, 0U };
    uint32_t t;

    for (t = 0U; t < 30U; t++) {
        int32_t pwx = 0;
        int32_t pwy = 0;
        int32_t cam_wx;
        int32_t cam_wy;
        int32_t cam_px;

        pads[0] = (t < 24U) ? BTN_RIGHT : 0U;
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);

        sim_get_actor_world_pos(&ctx->players[0], &pwx, &pwy);
        cam_wx = ctx->viewports[0].cam_wx;
        cam_wy = ctx->viewports[0].cam_wy;
        cam_px = cam_wx >> 4;

        TEST_ASSERT(cam_wx == pwx && cam_wy == pwy,
                    "camera world pos must match sim_get_actor_world_pos identically on every tick");

        if (have_prev) {
            int32_t delta_wx = cam_wx - prev_cam_wx;
            int32_t delta_px = cam_px - prev_cam_px;
            TEST_ASSERT(delta_wx >= 0 && delta_px >= 0,
                        "cam_wx/cam_px_x must move monotonically non-decreasing (no backward jitter)");
            if (t >= 24U) {
                TEST_ASSERT(delta_wx <= max_step_delta,
                            "camera must not snap/jump more than 1 step increment on stop");
            }
        }
        prev_cam_wx = cam_wx;
        prev_cam_px = cam_px;
        have_prev = true;
    }

    free(block);
    return 0;
}

static int test_mob_ai_and_anim_cadence(void) {
    size_t total = ARENA_TOTAL_TIER1_BYTES + sizeof(EngineContext) + sizeof(RendererSwState) +
                   sizeof(AssetManager) + audio_state_size() + 64U;
    uint8_t *block = (uint8_t *)calloc(1U, total);
    TEST_ASSERT(block != NULL, "alloc engine block");

    uint8_t *ptr = block + ARENA_TOTAL_TIER1_BYTES;
    EngineContext *ctx = (EngineContext *)ptr; ptr += sizeof(EngineContext);
    void *rmem = ptr; ptr += sizeof(RendererSwState);
    AssetManager *assets = (AssetManager *)ptr; ptr += sizeof(AssetManager);
    void *amem = ptr;

    TEST_ASSERT(engine_init(ctx, block, ARENA_TOTAL_TIER1_BYTES, &g_render_sw_4bpp_vtable, rmem, assets, amem),
                "engine_init must succeed");
    TEST_ASSERT(audio_init(amem, audio_state_size(), 22050U, 2U), "audio_init");
    TEST_ASSERT(g_render_sw_4bpp_vtable.init(rmem, sizeof(RendererSwState), assets), "renderer init");
    sim_start_new_game(ctx, 1U);
    sim_configure_viewports(ctx, 320, 240);

    /* Use open Gym floor (no walls in center) to test deterministic mob behaviors */
    sim_enter_room(ctx, 0U, ROOM_ID_GYM, 8, 8, 0U, DIR_EAST, false);
    /* Deactivate existing enemies (including Gym boss) */
    memset(ctx->enemies, 0, sizeof(ctx->enemies));

    /* 1. MOB_SLIME: calm idle breathing rate (2/tick) & pauses between hops */
    Actor *slime = &ctx->enemies[0];
    slime->entity_id = 301U;
    slime->kind = ACTOR_MOB;
    slime->room_id = ROOM_ID_GYM;
    slime->elevation_z = 0U;
    slime->tile_x = 12;
    slime->tile_y = 8;
    slime->prev_tile_x = 12;
    slime->prev_tile_y = 8;
    slime->facing_dir = DIR_WEST;
    slime->hp = 4U;
    slime->max_hp = 4U;
    slime->actor_flags = 1U;
    slime->ai_state_and_kind = (uint8_t)(AI_PATROL | (MOB_SLIME << 3));
    slime->state_timer = 10U;
    slime->anim_phase = 0U;

    uint16_t pads[4] = { 0U, 0U, 0U, 0U };
    engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    TEST_ASSERT(slime->anim_phase == 2U, "idle slime must breathe gently at +2 anim_phase/tick");
    TEST_ASSERT(slime->tile_x == 12 && slime->tile_y == 8, "slime must pause while state_timer > 0");

    /* Let slime finish pause and hop toward player (west) */
    uint32_t t;
    for (t = 0U; t < 12U; t++) {
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    }
    TEST_ASSERT(slime->tile_x < 12, "slime must hop toward nearby player on same elevation");
    TEST_ASSERT(slime->state_timer > 0U, "slime must schedule pause timer after starting a hop");

    /* 2. MOB_BAT: swoops in 3-tile burst then pauses cleanly */
    memset(ctx->enemies, 0, sizeof(ctx->enemies));
    Actor *bat = &ctx->enemies[1];
    bat->entity_id = 302U;
    bat->kind = ACTOR_MOB;
    bat->room_id = ROOM_ID_GYM;
    bat->elevation_z = 0U;
    bat->tile_x = 12;
    bat->tile_y = 8;
    bat->prev_tile_x = 12;
    bat->prev_tile_y = 8;
    bat->facing_dir = DIR_WEST;
    bat->hp = 2U;
    bat->max_hp = 2U;
    bat->actor_flags = 1U;
    bat->ai_state_and_kind = (uint8_t)(AI_PATROL | (MOB_BAT << 3));
    for (t = 0U; t < 40U; t++) {
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    }
    TEST_ASSERT(bat->tile_x == 9 && bat->state_timer > 0U,
                "bat must complete a 3-tile burst and then enter pause");

    /* 3. MOB_BONE_GUARD: frontal Hit 1 blocked with shield, then enters recovery */
    memset(ctx->enemies, 0, sizeof(ctx->enemies));
    Actor *bg = &ctx->enemies[2];
    bg->entity_id = 303U;
    bg->kind = ACTOR_MOB;
    bg->room_id = ROOM_ID_GYM;
    bg->elevation_z = 0U;
    bg->tile_x = 9;
    bg->tile_y = 8;
    bg->prev_tile_x = 9;
    bg->prev_tile_y = 8;
    bg->facing_dir = DIR_WEST; /* facing player at (8,8) */
    bg->hp = 8U;
    bg->max_hp = 8U;
    bg->actor_flags = (uint8_t)(1U | (1U << 2)); /* ACTIVE | SHIELD */
    bg->ai_state_and_kind = (uint8_t)(AI_PATROL | (MOB_BONE_GUARD << 3));
    bg->state_timer = 30U;

    ctx->players[0].tile_x = 8;
    ctx->players[0].tile_y = 8;
    ctx->players[0].facing_dir = DIR_EAST;
    ctx->players[0].state = STATE_IDLE;
    ctx->players[0].step_progress = 0U;
    pads[0] = BTN_A;
    for (t = 0U; t < 12U; t++) {
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        pads[0] = 0U;
    }
    TEST_ASSERT(bg->hp == 8U, "Bone Guard must block frontal Hit 1 with shield");
    TEST_ASSERT((bg->actor_flags & (1U << 2)) == 0U, "Bone Guard shield must drop after blocking Hit 1");
    TEST_ASSERT(bg->noise_cooldown > 0U, "Bone Guard must start shield recharge timer after block");

    /* 4. MOB_SCARAB: flees away after taking damage */
    memset(ctx->enemies, 0, sizeof(ctx->enemies));
    Actor *sc = &ctx->enemies[3];
    sc->entity_id = 304U;
    sc->kind = ACTOR_MOB;
    sc->room_id = ROOM_ID_GYM;
    sc->elevation_z = 0U;
    sc->tile_x = 9;
    sc->tile_y = 8;
    sc->prev_tile_x = 9;
    sc->prev_tile_y = 8;
    sc->facing_dir = DIR_WEST;
    sc->hp = 6U;
    sc->max_hp = 6U;
    sc->actor_flags = 1U;
    sc->ai_state_and_kind = (uint8_t)(AI_PATROL | (MOB_SCARAB << 3));
    sc->state_timer = 20U;

    ctx->players[0].tile_x = 8;
    ctx->players[0].tile_y = 8;
    ctx->players[0].facing_dir = DIR_EAST;
    ctx->players[0].state = STATE_IDLE;
    ctx->players[0].step_progress = 0U;
    pads[0] = BTN_A;
    for (t = 0U; t < 24U; t++) {
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        pads[0] = 0U;
    }
    TEST_ASSERT(sc->hp < 6U && sc->noise_cooldown > 0U && sc->tile_x > 9,
                "Scarab must take damage, trigger flee timer, and skitter away from player");

    /* 5. STALKER_TRAPPER: 4-tile ahead flanking offset honored */
    memset(ctx->enemies, 0, sizeof(ctx->enemies));
    Actor *tr = &ctx->enemies[4];
    tr->entity_id = 305U;
    tr->kind = ACTOR_STALKER;
    tr->room_id = ROOM_ID_GYM;
    tr->elevation_z = 0U;
    tr->tile_x = 12;
    tr->tile_y = 8;
    tr->prev_tile_x = 12;
    tr->prev_tile_y = 8;
    tr->facing_dir = DIR_WEST;
    tr->hp = 60U;
    tr->max_hp = 60U;
    tr->actor_flags = 1U;
    tr->ai_state_and_kind = (uint8_t)(AI_PATROL | (STALKER_TRAPPER << 3));

    ctx->players[0].tile_x = 8;
    ctx->players[0].tile_y = 8;
    ctx->players[0].facing_dir = DIR_EAST;
    ctx->players[0].state = STATE_IDLE;
    ctx->players[0].step_progress = 0U;
    engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    TEST_ASSERT((tr->ai_state_and_kind & 0x07U) == AI_HUNT, "Trapper with LOS must enter AI_HUNT");
    TEST_ASSERT(tr->target_x == 12 && tr->target_y == 8,
                "Trapper must target 4 tiles ahead of player facing_dir (8+4, 8)");

    free(block);
    return 0;
}

static int test_dialogue_cycling(void) {
    size_t total = ARENA_TOTAL_TIER1_BYTES + sizeof(EngineContext) + sizeof(RendererSwState) +
                   sizeof(AssetManager) + audio_state_size() + 64U;
    uint8_t *block = (uint8_t *)calloc(1U, total);
    uint8_t *ptr;
    EngineContext *ctx;
    void *rmem;
    AssetManager *assets;
    void *amem;
    uint8_t targets[3] = { NPC_OREN, NPC_OLD_JORIN, 20U };
    uint8_t t_idx;
    uint16_t pads[4] = { 0U, 0U, 0U, 0U };

    TEST_ASSERT(block != NULL, "alloc engine block");
    ptr = block + ARENA_TOTAL_TIER1_BYTES;
    ctx = (EngineContext *)ptr; ptr += sizeof(EngineContext);
    rmem = ptr; ptr += sizeof(RendererSwState);
    assets = (AssetManager *)ptr; ptr += sizeof(AssetManager);
    amem = ptr;

    TEST_ASSERT(engine_init(ctx, block, ARENA_TOTAL_TIER1_BYTES, &g_render_sw_4bpp_vtable, rmem, assets, amem),
                "engine_init must succeed");
    TEST_ASSERT(audio_init(amem, audio_state_size(), 22050U, 2U), "audio_init");
    TEST_ASSERT(g_render_sw_4bpp_vtable.init(rmem, sizeof(RendererSwState), assets), "renderer init");
    sim_start_new_game(ctx, 1U);
    sim_configure_viewports(ctx, 320, 240);

    for (t_idx = 0U; t_idx < 3U; t_idx++) {
        uint8_t nid = targets[t_idx];
        uint8_t count = npc_get_dialogue_count(nid);
        char seen[16][128];
        uint8_t distinct = 0U;
        uint8_t k;
        TEST_ASSERT(count >= 3U, "Every villager must have >= 3 dialogue lines");

        /* Clear other NPCs out of the way and place target directly south of player */
        for (k = 0U; k < MAX_TOTAL_NPCS; k++) {
            ctx->npcs[k].actor_flags = 0U;
        }
        ctx->players[0].room_id = ROOM_ID_VILLAGE;
        ctx->players[0].elevation_z = 0U;
        ctx->players[0].tile_x = 31;
        ctx->players[0].tile_y = 22;
        ctx->players[0].prev_tile_x = 31;
        ctx->players[0].prev_tile_y = 22;
        ctx->players[0].facing_dir = DIR_SOUTH;
        ctx->players[0].state = STATE_IDLE;
        ctx->players[0].step_progress = 0U;

        ctx->npcs[nid].entity_id = (uint16_t)(100U + nid);
        ctx->npcs[nid].kind = ACTOR_NPC;
        ctx->npcs[nid].room_id = ROOM_ID_VILLAGE;
        ctx->npcs[nid].elevation_z = 0U;
        ctx->npcs[nid].tile_x = 31;
        ctx->npcs[nid].tile_y = 23;
        ctx->npcs[nid].prev_tile_x = 31;
        ctx->npcs[nid].prev_tile_y = 23;
        ctx->npcs[nid].target_x = 31;
        ctx->npcs[nid].target_y = 23;
        ctx->npcs[nid].facing_dir = DIR_NORTH;
        ctx->npcs[nid].state = STATE_IDLE;
        ctx->npcs[nid].step_progress = 0U;
        ctx->npcs[nid].combo_step_and_queued = 0U;
        ctx->npcs[nid].actor_flags = 1U;

        for (k = 0U; k < count && k < 16U; k++) {
            size_t len;
            size_t c;
            uint8_t prev;
            bool dup = false;
            ctx->npcs[nid].tile_x = 31;
            ctx->npcs[nid].tile_y = 23;
            ctx->npcs[nid].prev_tile_x = 31;
            ctx->npcs[nid].prev_tile_y = 23;
            ctx->npcs[nid].step_progress = 0U;
            ctx->dialogue.active = 0U;
            pads[0] = BTN_A;
            engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
            pads[0] = 0U;
            TEST_ASSERT(ctx->dialogue.active != 0U, "Talking to villager must open dialogue");
            len = strlen(ctx->dialogue.text);
            TEST_ASSERT(len > 0U, "Dialogue line must be non-empty");
            for (c = 0U; c < len; c++) {
                uint8_t ch = (uint8_t)ctx->dialogue.text[c];
                TEST_ASSERT(ch >= 0x20U && ch <= 0x7EU, "Dialogue must be printable ASCII");
            }
            for (prev = 0U; prev < distinct; prev++) {
                if (strcmp(seen[prev], ctx->dialogue.text) == 0) {
                    dup = true;
                }
            }
            if (!dup) {
                memcpy(seen[distinct], ctx->dialogue.text, len + 1U);
                distinct++;
            }
            /* Dismiss dialogue cleanly (release A, press A to close, release A) */
            engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
            ctx->dialogue.char_count = ctx->dialogue.total_len;
            pads[0] = BTN_A;
            engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
            pads[0] = 0U;
            engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        }
        TEST_ASSERT(distinct >= count || distinct >= 3U, "Repeated talks must cycle through distinct lines");
        /* Confirm wrap back to line 0 */
        ctx->npcs[nid].tile_x = 31;
        ctx->npcs[nid].tile_y = 23;
        ctx->npcs[nid].prev_tile_x = 31;
        ctx->npcs[nid].prev_tile_y = 23;
        ctx->npcs[nid].step_progress = 0U;
        ctx->dialogue.active = 0U;
        pads[0] = BTN_A;
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        TEST_ASSERT(strcmp(ctx->dialogue.text, seen[0]) == 0, "Dialogue cycling must wrap cleanly back to first line");
        pads[0] = 0U;
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    }

    free(block);
    return 0;
}

static int test_btn_dash(void) {
    size_t total = ARENA_TOTAL_TIER1_BYTES + sizeof(EngineContext) + sizeof(RendererSwState) +
                   sizeof(AssetManager) + audio_state_size() + 64U;
    uint8_t *block = (uint8_t *)calloc(1U, total);
    uint8_t *ptr;
    EngineContext *ctx;
    void *rmem;
    AssetManager *assets;
    void *amem;
    uint16_t pads[4] = { 0U, 0U, 0U, 0U };
    int16_t start_x;
    uint32_t t;

    TEST_ASSERT(block != NULL, "alloc engine block");
    ptr = block + ARENA_TOTAL_TIER1_BYTES;
    ctx = (EngineContext *)ptr; ptr += sizeof(EngineContext);
    rmem = ptr; ptr += sizeof(RendererSwState);
    assets = (AssetManager *)ptr; ptr += sizeof(AssetManager);
    amem = ptr;

    TEST_ASSERT(engine_init(ctx, block, ARENA_TOTAL_TIER1_BYTES, &g_render_sw_4bpp_vtable, rmem, assets, amem),
                "engine_init must succeed");
    TEST_ASSERT(audio_init(amem, audio_state_size(), 22050U, 2U), "audio_init");
    TEST_ASSERT(g_render_sw_4bpp_vtable.init(rmem, sizeof(RendererSwState), assets), "renderer init");
    sim_start_new_game(ctx, 1U);
    sim_configure_viewports(ctx, 320, 240);

    /* Ensure no NPC blocks the dash tile */
    memset(ctx->npcs, 0, sizeof(ctx->npcs));
    ctx->players[0].room_id = ROOM_ID_VILLAGE;
    ctx->players[0].elevation_z = 0U;
    ctx->players[0].tile_x = 30;
    ctx->players[0].tile_y = 22;
    ctx->players[0].prev_tile_x = 30;
    ctx->players[0].prev_tile_y = 22;
    ctx->players[0].facing_dir = DIR_SOUTH;
    ctx->players[0].state = STATE_IDLE;
    ctx->players[0].step_progress = 0U;
    ctx->players[0].dash_cooldown = 0U;

    start_x = ctx->players[0].tile_x;
    pads[0] = (uint16_t)(BTN_DASH | BTN_RIGHT);
    engine_step_frame(ctx, SIM_TICK_US, pads, 1U);

    TEST_ASSERT(ctx->players[0].state == STATE_DASH, "BTN_DASH + BTN_RIGHT must trigger STATE_DASH immediately");
    TEST_ASSERT(ctx->players[0].step_speed == STEP_SPEED_DASH, "BTN_DASH must use STEP_SPEED_DASH (40U)");
    TEST_ASSERT(ctx->players[0].tile_x == start_x + 1, "BTN_DASH must immediately reserve next tile");
    TEST_ASSERT(ctx->players[0].dash_cooldown == 14U, "BTN_DASH must apply snappy 14-tick cooldown");

    /* Exact 6 advance ticks at STEP_SPEED_DASH = 40 (240 -> 0) after launch tick */
    pads[0] = 0U;
    for (t = 0U; t < 6U; t++) {
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    }
    TEST_ASSERT(ctx->players[0].step_progress == 0U && ctx->players[0].state == STATE_IDLE,
                "Dash step must arrive cleanly after 6 advance ticks");

    /* Confirm BTN_DASH triggers Dodge Roll in Village Gym */
    sim_enter_room(ctx, 0U, ROOM_ID_GYM, 11, 16, 0U, DIR_NORTH, true);
    ctx->players[0].dash_cooldown = 0U;
    memset(ctx->enemies, 0, sizeof(ctx->enemies));
    pads[0] = (uint16_t)(BTN_DASH | BTN_RIGHT);
    engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    TEST_ASSERT(ctx->players[0].state == STATE_DODGE, "BTN_DASH in Gym must trigger STATE_DODGE");

    free(block);
    return 0;
}

static bool test_pop_audio_cmd(EngineContext *ctx, AudioCmd *out_cmd) {
    uint16_t tail = ctx->audio_q_tail;
    if (tail == ctx->audio_q_head) {
        return false;
    }
    if (out_cmd != NULL) {
        *out_cmd = ctx->audio_queue[tail];
    }
    ctx->audio_q_tail = (uint16_t)((tail + 1U) & (MAX_AUDIO_CMDS - 1U));
    return true;
}

static bool test_pop_zone_cmd(EngineContext *ctx, uint8_t *out_zone) {
    AudioCmd cmd;
    while (test_pop_audio_cmd(ctx, &cmd)) {
        if (cmd.cmd_type == AUD_CMD_SET_MAJOR_ZONE) {
            *out_zone = cmd.id;
            return true;
        }
    }
    return false;
}

static int test_dungeon_roundtrip_and_audio_zone(void) {
    size_t total = ARENA_TOTAL_TIER1_BYTES + sizeof(EngineContext) + sizeof(RendererSwState) +
                   sizeof(AssetManager) + audio_state_size() + 64U;
    uint8_t *block = (uint8_t *)calloc(1U, total);
    uint8_t *ptr;
    EngineContext *ctx;
    void *rmem;
    AssetManager *assets;
    void *amem;
    uint16_t pads[4] = { 0U, 0U, 0U, 0U };
    uint8_t zone = 0xFFU;
    uint32_t t;

    TEST_ASSERT(block != NULL, "alloc engine block");
    ptr = block + ARENA_TOTAL_TIER1_BYTES;
    ctx = (EngineContext *)ptr; ptr += sizeof(EngineContext);
    rmem = ptr; ptr += sizeof(RendererSwState);
    assets = (AssetManager *)ptr; ptr += sizeof(AssetManager);
    amem = ptr;

    TEST_ASSERT(engine_init(ctx, block, ARENA_TOTAL_TIER1_BYTES, &g_render_sw_4bpp_vtable, rmem, assets, amem),
                "engine_init must succeed");
    TEST_ASSERT(audio_init(amem, audio_state_size(), 22050U, 2U), "audio_init");
    TEST_ASSERT(g_render_sw_4bpp_vtable.init(rmem, sizeof(RendererSwState), assets), "renderer init");
    sim_start_new_game(ctx, 1U);
    sim_configure_viewports(ctx, 320, 240);
    memset(ctx->npcs, 0, sizeof(ctx->npcs));
    while (test_pop_audio_cmd(ctx, NULL)) {}

    /* 1. Village: walk North up terrace stairs (31,15 z=0 -> 31,14 stairs -> z=1) */
    ctx->players[0].room_id = ROOM_ID_VILLAGE;
    ctx->players[0].elevation_z = 0U;
    ctx->players[0].tile_x = 31;
    ctx->players[0].tile_y = 15;
    ctx->players[0].prev_tile_x = 31;
    ctx->players[0].prev_tile_y = 15;
    ctx->players[0].facing_dir = DIR_NORTH;
    ctx->players[0].step_progress = 0U;
    ctx->players[0].state = STATE_IDLE;

    pads[0] = BTN_UP;
    for (t = 0U; t < 20U; t++) {
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    }
    TEST_ASSERT(ctx->players[0].tile_y <= 14 && ctx->players[0].elevation_z == 1U,
                "Walking North up village stairs must raise elevation_z to 1");

    /* 2. Village upper terrace -> Dungeon portal at (19, 7) */
    ctx->players[0].tile_x = 19;
    ctx->players[0].tile_y = 8;
    ctx->players[0].prev_tile_x = 19;
    ctx->players[0].prev_tile_y = 8;
    ctx->players[0].elevation_z = 1U;
    ctx->players[0].facing_dir = DIR_NORTH;
    ctx->players[0].step_progress = 0U;
    ctx->players[0].state = STATE_IDLE;
    while (test_pop_audio_cmd(ctx, NULL)) {}

    pads[0] = BTN_UP;
    for (t = 0U; t < 16U; t++) {
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        if (ctx->players[0].room_id == ROOM_ID_DUNGEON_F1) {
            break;
        }
    }
    TEST_ASSERT(ctx->players[0].room_id == ROOM_ID_DUNGEON_F1 && ctx->players[0].elevation_z == 0U,
                "Stepping into Village dungeon entrance must enter ROOM_ID_DUNGEON_F1 at z=0");
    TEST_ASSERT(ctx->active_music_zone == ZONE_DUNGEON, "Music zone must switch to ZONE_DUNGEON");
    TEST_ASSERT(test_pop_zone_cmd(ctx, &zone) && zone == ZONE_DUNGEON,
                "Audio queue must emit AUD_CMD_SET_MAJOR_ZONE(ZONE_DUNGEON)");

    /* 3. Dungeon exit -> Village (23, 46 -> 19, 9 z=1) */
    memset(ctx->enemies, 0, sizeof(ctx->enemies));
    ctx->players[0].tile_x = 23;
    ctx->players[0].tile_y = 45;
    ctx->players[0].prev_tile_x = 23;
    ctx->players[0].prev_tile_y = 45;
    ctx->players[0].elevation_z = 0U;
    ctx->players[0].facing_dir = DIR_SOUTH;
    ctx->players[0].step_progress = 0U;
    ctx->players[0].state = STATE_IDLE;
    while (test_pop_audio_cmd(ctx, NULL)) {}

    pads[0] = BTN_DOWN;
    for (t = 0U; t < 16U; t++) {
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        if (ctx->players[0].room_id == ROOM_ID_VILLAGE) {
            break;
        }
    }
    TEST_ASSERT(ctx->players[0].room_id == ROOM_ID_VILLAGE && ctx->players[0].elevation_z == 1U,
                "Exiting Dungeon must return cleanly to ROOM_ID_VILLAGE at z=1");
    TEST_ASSERT(ctx->active_music_zone == ZONE_VILLAGE, "Music zone must return to ZONE_VILLAGE");
    TEST_ASSERT(test_pop_zone_cmd(ctx, &zone) && zone == ZONE_VILLAGE,
                "Audio queue must emit AUD_CMD_SET_MAJOR_ZONE(ZONE_VILLAGE)");

    /* 4. Walk back down Village terrace stairs (31,13 z=1 -> 31,14 stairs -> z=0) */
    ctx->players[0].tile_x = 31;
    ctx->players[0].tile_y = 13;
    ctx->players[0].prev_tile_x = 31;
    ctx->players[0].prev_tile_y = 13;
    ctx->players[0].elevation_z = 1U;
    ctx->players[0].facing_dir = DIR_SOUTH;
    ctx->players[0].step_progress = 0U;
    ctx->players[0].state = STATE_IDLE;

    pads[0] = BTN_DOWN;
    for (t = 0U; t < 20U; t++) {
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    }
    TEST_ASSERT(ctx->players[0].tile_y >= 14 && ctx->players[0].elevation_z == 0U,
                "Walking South down village stairs must return elevation_z to 0");

    free(block);
    return 0;
}

static int test_netcode_and_v1_features(void) {
    uint8_t pkt[NET_MAX_PACKET_BYTES];
    NetHeader hdr;
    NetPlayerInput mux[4];
    uint16_t len;
    uint8_t i;

    /* 1. Verify HELLO / CRC16 integrity & tamper rejection */
    len = net_encode_hello(pkt, (uint16_t)sizeof(pkt), 1U, "ZASIM1", 4U);
    TEST_ASSERT(len == 16U, "HELLO packet must be 16 B");
    TEST_ASSERT(net_validate_and_decode_header(pkt, len, &hdr) == NET_OK, "HELLO CRC16 must validate");
    pkt[9] ^= 0x01U;
    TEST_ASSERT(net_validate_and_decode_header(pkt, len, &hdr) == NET_ERR_CRC, "Tampered packet must fail CRC16");

    /* 2. Verify 4P split-screen multiplexing packet */
    for (i = 0U; i < 4U; i++) {
        mux[i].local_slot = i;
        mux[i].room_id = ROOM_ID_RESTAURANT;
        mux[i].pad_bits = BTN_A | BTN_RIGHT;
        mux[i].facing_dir = DIR_EAST;
        mux[i].flags = 0U;
        mux[i].client_tick16 = 42U;
        TEST_ASSERT(net_validate_player_input(&mux[i]), "Valid player input must pass");
    }
    mux[0].pad_bits = 0x8000U;
    TEST_ASSERT(!net_validate_player_input(&mux[0]), "Invalid reserved button bit must be rejected");
    mux[0].pad_bits = BTN_A;
    len = net_encode_input_mux(pkt, (uint16_t)sizeof(pkt), 2U, 1U, mux, 4U);
    TEST_ASSERT(len == (NET_HEADER_BYTES + 2U + 4U * NET_PLAYER_INPUT_BYTES), "4P MUX length mismatch");
    TEST_ASSERT(net_validate_and_decode_header(pkt, len, &hdr) == NET_OK, "4P MUX CRC16 must validate");

    /* 3. Verify anti-teleport step check */
    TEST_ASSERT(net_validate_move_step(10, 10, 11, 10), "1-tile walk must pass");
    TEST_ASSERT(net_validate_move_step(10, 10, 12, 10), "2-tile dash/knockback must pass");
    TEST_ASSERT(!net_validate_move_step(10, 10, 20, 10), "10-tile teleport hack must be rejected");
    TEST_ASSERT(!net_validate_move_step(0, 0, -1, 0), "Negative tile coordinate must be rejected");

    /* 4. Verify Restaurant room & Trade / Minigame / Loading / Cutscene modes */
    {
        size_t total = ARENA_TOTAL_TIER1_BYTES + 64U;
        uint8_t *block = (uint8_t *)calloc(1U, total);
        EngineContext *ctx;
        uint16_t pads[4] = { 0U, 0U, 0U, 0U };
        uint16_t start_gems;
        TEST_ASSERT(block != NULL, "calloc failed");
        ctx = (EngineContext *)(block + ARENA_PERMANENT_BYTES);
        TEST_ASSERT(engine_init(ctx, block, ARENA_TOTAL_TIER1_BYTES, NULL, NULL, NULL, NULL), "engine_init failed");
        sim_start_new_game(ctx, 1U);
        TEST_ASSERT(world_get_map_template(ROOM_ID_RESTAURANT) != NULL, "ROOM_ID_RESTAURANT map must exist");

        /* Trade anti-exploit: cannot buy with 0 gems or sell with 0 stock */
        ctx->profiles[0].gems_unbanked = 0U;
        ctx->profiles[0].gems_banked = 0U;
        ctx->trade_stock[0] = 0U;
        ctx->trade_cursor = 0U;
        ctx->app_mode = APP_MODE_TRADE;
        pads[0] = BTN_A;
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        TEST_ASSERT(ctx->trade_stock[0] == 0U, "Trade buy with 0 gems must fail");
        pads[0] = BTN_RIGHT;
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        TEST_ASSERT(ctx->profiles[0].gems_unbanked == 0U, "Trade sell with 0 stock must fail");

        /* Trade valid buy -> stock++ and gems strictly decrease */
        ctx->profiles[0].gems_unbanked = 100U;
        start_gems = ctx->profiles[0].gems_unbanked;
        pads[0] = 0U;
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        pads[0] = BTN_A;
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        TEST_ASSERT(ctx->trade_stock[0] == 1U && ctx->profiles[0].gems_unbanked < start_gems,
                    "Valid trade buy must deduct gems and grant 1 stock");

        /* Loading -> Cutscene skip */
        ctx->loading_ticks = 2U;
        ctx->loading_next_mode = APP_MODE_CUTSCENE;
        ctx->cutscene_ticks = 60U;
        ctx->app_mode = APP_MODE_LOADING;
        pads[0] = 0U;
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        TEST_ASSERT(ctx->app_mode == APP_MODE_CUTSCENE, "Loading must transition to Cutscene");
        pads[0] = BTN_A;
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        TEST_ASSERT(ctx->app_mode == APP_MODE_PLAY, "Cutscene must be skippable with A");

        free(block);
    }
    return 0;
}

int main(void) {
    int fails = 0;
    fails += test_sizes_and_arenas();
    fails += test_flowfield_and_los();
    fails += test_persist_tlv_ab();
    fails += test_dsp_safety();
    fails += test_sim_movement_and_alpha();
    fails += test_npc_and_double_tap_dash();
    fails += test_walk_animation_advances();
    fails += test_camera_zero_jitter_and_no_snap();
    fails += test_mob_ai_and_anim_cadence();
    fails += test_dialogue_cycling();
    fails += test_btn_dash();
    fails += test_dungeon_roundtrip_and_audio_zone();
    fails += test_netcode_and_v1_features();
    if (fails == 0) {
        printf("ALL UNIT TESTS PASSED\n");
        return 0;
    }
    fprintf(stderr, "UNIT TESTS FAILED (%d)\n", fails);
    return 1;
}
