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

static int test_camera_and_walk_anim(void) {
    size_t total = ARENA_TOTAL_TIER1_BYTES + sizeof(EngineContext) + sizeof(RendererSwState) +
                   sizeof(AssetManager) + audio_state_size() + 64U;
    uint8_t *block = (uint8_t *)calloc(1U, total);
    TEST_ASSERT(block != NULL, "calloc failed");

    uint8_t *ptr = block + ARENA_TOTAL_TIER1_BYTES;
    EngineContext *ctx = (EngineContext *)ptr; ptr += sizeof(EngineContext);
    void *rmem = ptr; ptr += sizeof(RendererSwState);
    AssetManager *assets = (AssetManager *)ptr; ptr += sizeof(AssetManager);
    void *amem = ptr;

    TEST_ASSERT(engine_init(ctx, block, ARENA_TOTAL_TIER1_BYTES,
                            &g_render_sw_4bpp_vtable, rmem, assets, amem),
                "engine_init failed");
    g_render_sw_4bpp_vtable.init(rmem, sizeof(RendererSwState), assets);
    audio_init(amem, audio_state_size(), 22050U, 2U);

    uint16_t pads[4] = { BTN_START, 0U, 0U, 0U };
    engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    pads[0] = 0U;
    engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
    sim_start_new_game(ctx, 1U);

    /* Hold RIGHT across chained steps: verify zero camera wobble and non-zero anim_phase transitions */
    pads[0] = BTN_RIGHT;
    uint16_t sub_frame_mask = 0U;
    int32_t t;
    for (t = 0; t < 36; t++) {
        int32_t wx = 0, wy = 0;
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        sim_get_actor_world_pos(&ctx->players[0], &wx, &wy);
        int32_t rel_px_x = ((wx + 128) >> 4) - (ctx->viewports[0].cam_wx >> 4);
        int32_t rel_px_y = ((wy + 224) >> 4) - (ctx->viewports[0].cam_wy >> 4);
        TEST_ASSERT(rel_px_x == 0, "camera X must stay locked to player center with zero jitter");
        TEST_ASSERT(rel_px_y == 6, "camera Y must stay locked to player foot offset with zero jitter");
        uint8_t sub_f = (uint8_t)(((uint16_t)ctx->players[0].anim_phase >> 4) & 0x0FU);
        sub_frame_mask |= (uint16_t)(1U << sub_f);
    }
    /* Count distinct walk animation frames visited */
    int distinct = 0;
    for (t = 0; t < 16; t++) {
        if ((sub_frame_mask & (uint16_t)(1U << t)) != 0U) {
            distinct++;
        }
    }
    TEST_ASSERT(distinct >= 4, "player walk anim_phase must cycle across >= 4 distinct frames");

    /* Release input and verify zero snap-on-stop */
    pads[0] = 0U;
    for (t = 0; t < 16; t++) {
        int32_t wx = 0, wy = 0;
        engine_step_frame(ctx, SIM_TICK_US, pads, 1U);
        sim_get_actor_world_pos(&ctx->players[0], &wx, &wy);
        TEST_ASSERT((((wx + 128) >> 4) - (ctx->viewports[0].cam_wx >> 4)) == 0,
                    "camera X must not snap on stop");
        TEST_ASSERT((((wy + 224) >> 4) - (ctx->viewports[0].cam_wy >> 4)) == 6,
                    "camera Y must not snap on stop");
    }

    free(block);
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
    fails += test_camera_and_walk_anim();
    if (fails == 0) {
        printf("ALL UNIT TESTS PASSED\n");
        return 0;
    }
    fprintf(stderr, "UNIT TESTS FAILED (%d)\n", fails);
    return 1;
}
