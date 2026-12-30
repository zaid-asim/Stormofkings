#include "mod_sim.h"
#include "mod_flowfield.h"
#include "world_maps.h"
#include "npc_data.h"
#include "../hal/hal.h"
#include "../input/mod_input.h"
#include "../persist/mod_persist.h"
#include "../audio/mod_audio.h"
#include <string.h>

/* Actor flag bits */
#define AFLAG_ACTIVE       (1U << 0)
#define AFLAG_FACE_LOCK    (1U << 1)
#define AFLAG_SHIELD       (1U << 2)
#define AFLAG_ALERT        (1U << 3)
#define AFLAG_ACTION_FIRED (1U << 4)
#define AFLAG_ENRAGED      (1U << 5)
#define AFLAG_HIDDEN       (1U << 6)

/* Direction vectors: N, E, S, W */
static const int16_t k_dir_dx[4] = { 0, 1, 0, -1 };
static const int16_t k_dir_dy[4] = { -1, 0, 1, 0 };

/* Upgrade costs (Tiers 2 / 3 / 4) */
static const uint16_t k_upgrade_costs[4] = { 0U, 150U, 450U, 1200U };

/* Save slot names */
static const char k_slot_a[] = "save_a.bin";
static const char k_slot_b[] = "save_b.bin";

/* Gym Guardian names (5 bosses) */
static const char *const k_boss_names[5] = {
    "Stone Warden",
    "Twin Sand Serpents",
    "Clockwork Automaton",
    "Hollow Sentinel",
    "Obsidian Champion"
};

/* Default player names */
static const char *const k_default_names[MAX_LOCAL_PLAYERS] = {
    "Zaid", "Asim", "Aria", "Kael"
};

/* Return-destination sentinels stored in menu_cursor during customization */
#define CUSTOM_RET_MENU  1U
#define CUSTOM_RET_PLAY  254U
#define CUSTOM_RET_TITLE 255U

/* =========================================================================
 * Pure C99 Integer Helpers (zero mutable globals, zero library leaks)
 * ========================================================================= */
static int16_t sim_abs_i16(int16_t v) {
    return (v < 0) ? (int16_t)(-v) : v;
}

static uint16_t sim_manhattan(int16_t x0, int16_t y0, int16_t x1, int16_t y1) {
    return (uint16_t)((uint32_t)sim_abs_i16((int16_t)(x0 - x1)) +
                      (uint32_t)sim_abs_i16((int16_t)(y0 - y1)));
}

static uint32_t sim_hash_u32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7FEB352DU;
    x ^= x >> 15;
    x *= 0x846CA68BU;
    x ^= x >> 16;
    return x;
}

static uint8_t sim_opposite_dir(uint8_t d) {
    return (uint8_t)((d + 2U) & 3U);
}

static void sim_copy_str(char *dst, size_t cap, const char *src) {
    size_t i = 0U;
    if (dst == NULL || cap == 0U) {
        return;
    }
    if (src != NULL) {
        while (i + 1U < cap && src[i] != '\0') {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

static char sim_lower_ascii(char c) {
    if (c >= 'A' && c <= 'Z') {
        return (char)(c + ('a' - 'A'));
    }
    return c;
}

static bool sim_str_contains_ci(const char *hay, const char *needle) {
    size_t i;
    if (hay == NULL || needle == NULL || needle[0] == '\0') {
        return false;
    }
    for (i = 0U; hay[i] != '\0'; i++) {
        size_t j = 0U;
        while (hay[i + j] != '\0' && needle[j] != '\0' &&
               sim_lower_ascii(hay[i + j]) == sim_lower_ascii(needle[j])) {
            j++;
        }
        if (needle[j] == '\0') {
            return true;
        }
    }
    return false;
}

static void sim_append_u32(char *dst, size_t cap, uint32_t val) {
    size_t len = 0U;
    char tmp[12];
    size_t t = 0U;
    if (dst == NULL || cap == 0U) {
        return;
    }
    while (len < cap && dst[len] != '\0') {
        len++;
    }
    if (val == 0U) {
        tmp[t++] = '0';
    } else {
        while (val > 0U && t < sizeof(tmp)) {
            tmp[t++] = (char)('0' + (val % 10U));
            val /= 10U;
        }
    }
    while (t > 0U && len + 1U < cap) {
        dst[len++] = tmp[--t];
    }
    dst[len] = '\0';
}

static void sim_append_str(char *dst, size_t cap, const char *src) {
    size_t len = 0U;
    size_t i = 0U;
    if (dst == NULL || cap == 0U || src == NULL) {
        return;
    }
    while (len < cap && dst[len] != '\0') {
        len++;
    }
    while (len + 1U < cap && src[i] != '\0') {
        dst[len++] = src[i++];
    }
    dst[len] = '\0';
}

static uint8_t sim_ai_state(const Actor *a) {
    return (uint8_t)(a->ai_state_and_kind & 0x07U);
}

static uint8_t sim_ai_subtype(const Actor *a) {
    return (uint8_t)((a->ai_state_and_kind >> 3) & 0x1FU);
}

static void sim_set_ai(Actor *a, uint8_t ai_state, uint8_t subtype) {
    a->ai_state_and_kind = (uint8_t)((ai_state & 0x07U) | ((subtype & 0x1FU) << 3));
}

static void sim_set_ai_state(Actor *a, uint8_t ai_state) {
    uint8_t sub = sim_ai_subtype(a);
    sim_set_ai(a, ai_state, sub);
}

static uint8_t sim_combo_step(const Actor *a) {
    return (uint8_t)(a->combo_step_and_queued & 0x03U);
}

static uint8_t sim_combo_queued(const Actor *a) {
    return (uint8_t)((a->combo_step_and_queued >> 2) & 0x03U);
}

static void sim_set_combo(Actor *a, uint8_t step, uint8_t queued) {
    a->combo_step_and_queued = (uint8_t)((step & 0x03U) | ((queued & 0x03U) << 2));
}

static void sim_emit_audio(
    EngineContext *ctx,
    uint8_t cmd_type,
    uint8_t id,
    uint8_t param_a,
    uint8_t param_b,
    uint16_t extra
) {
    AudioCmd cmd;
    cmd.cmd_type = cmd_type;
    cmd.id       = id;
    cmd.param_a  = param_a;
    cmd.param_b  = param_b;
    cmd.extra    = extra;
    cmd.reserved = 0U;
    audio_push_cmd(ctx, cmd);
}

static uint8_t sim_pan_for_player(const EngineContext *ctx, uint8_t player_idx) {
    if (ctx->local_players <= 1U) {
        return 128U;
    }
    if (ctx->local_players == 2U) {
        return (player_idx == 0U) ? 72U : 184U;
    }
    if (ctx->local_players == 3U) {
        if (player_idx == 0U) { return 72U; }
        if (player_idx == 1U) { return 184U; }
        return 128U;
    }
    return ((player_idx & 1U) == 0U) ? 72U : 184U;
}

static const RomMapTemplate *sim_room_map(const EngineContext *ctx, uint8_t room_id) {
    if (room_id >= MAX_ACTIVE_ROOMS) {
        return NULL;
    }
    return world_get_map_template(ctx->rooms[room_id].template_id);
}

static bool sim_tile_has_prop(
    const RomMapTemplate *map,
    const RoomInstance *room,
    int16_t x,
    int16_t y,
    uint16_t prop
) {
    uint16_t idx;
    uint16_t tid;
    if (map == NULL || map->cells == NULL || room == NULL) {
        return false;
    }
    if (x < 0 || y < 0 || x >= (int16_t)map->width || y >= (int16_t)map->height) {
        return false;
    }
    idx = (uint16_t)((uint16_t)y * (uint16_t)map->width + (uint16_t)x);
    tid = map->cells[idx].base_tile_id;
    if (tid >= TILE_MAT_COUNT) {
        return false;
    }
    if (room_is_dug(room, idx) && (g_tile_defs[tid].prop_flags & TMAT_DIGGABLE) != 0U) {
        return false;
    }
    return (g_tile_defs[tid].prop_flags & prop) != 0U;
}

static uint16_t sim_effective_tile_id(
    const RomMapTemplate *map,
    const RoomInstance *room,
    int16_t x,
    int16_t y
) {
    uint16_t idx;
    uint16_t tid;
    if (map == NULL || map->cells == NULL || room == NULL) {
        return TILE_VOID;
    }
    if (x < 0 || y < 0 || x >= (int16_t)map->width || y >= (int16_t)map->height) {
        return TILE_VOID;
    }
    idx = (uint16_t)((uint16_t)y * (uint16_t)map->width + (uint16_t)x);
    tid = map->cells[idx].base_tile_id;
    if (tid >= TILE_MAT_COUNT) {
        return TILE_VOID;
    }
    if (room_is_dug(room, idx) && (g_tile_defs[tid].prop_flags & TMAT_DIGGABLE) != 0U) {
        return TILE_DUNG_FLOOR;
    }
    return tid;
}

static uint8_t sim_find_chest_index(const RomMapTemplate *map, int16_t x, int16_t y) {
    uint8_t chest_idx = 0U;
    uint16_t wy;
    uint16_t wx;
    if (map == NULL || map->cells == NULL) {
        return 0xFFU;
    }
    for (wy = 0U; wy < map->height; wy++) {
        for (wx = 0U; wx < map->width; wx++) {
            uint16_t idx = (uint16_t)(wy * map->width + wx);
            uint16_t tid = map->cells[idx].base_tile_id;
            if (tid < TILE_MAT_COUNT && (g_tile_defs[tid].prop_flags & TMAT_CHEST) != 0U) {
                if ((int16_t)wx == x && (int16_t)wy == y) {
                    return chest_idx;
                }
                if (chest_idx < 254U) {
                    chest_idx++;
                }
            }
        }
    }
    return 0xFFU;
}

static void sim_spawn_particle(
    EngineContext *ctx,
    uint8_t room_id,
    uint8_t kind,
    int32_t wx,
    int32_t wy,
    int16_t vx,
    int16_t vy,
    uint8_t ttl
) {
    uint8_t i;
    uint8_t slot = 0U;
    for (i = 0U; i < MAX_PARTICLES; i++) {
        if (ctx->particles[i].active == 0U) {
            slot = i;
            break;
        }
        if (ctx->particles[i].ttl < ctx->particles[slot].ttl) {
            slot = i;
        }
    }
    ctx->particles[slot].active  = 1U;
    ctx->particles[slot].room_id = room_id;
    ctx->particles[slot].kind    = kind;
    ctx->particles[slot].ttl     = ttl;
    ctx->particles[slot].wx      = wx;
    ctx->particles[slot].wy      = wy;
    ctx->particles[slot].vx      = vx;
    ctx->particles[slot].vy      = vy;
}

static void sim_burst_particles(
    EngineContext *ctx,
    uint8_t room_id,
    uint8_t kind,
    int16_t tile_x,
    int16_t tile_y,
    uint8_t count
) {
    uint8_t i;
    int32_t wx = (int32_t)tile_x * TILE_UNITS + (TILE_UNITS / 2);
    int32_t wy = (int32_t)tile_y * TILE_UNITS + (TILE_UNITS / 2);
    for (i = 0U; i < count; i++) {
        uint32_t h = sim_hash_u32(ctx->sim_tick_count * 17U + (uint32_t)i * 31U +
                                  (uint32_t)tile_x * 13U + (uint32_t)tile_y * 7U);
        int16_t vx = (int16_t)((int32_t)(h & 0x3FU) - 32);
        int16_t vy = (int16_t)((int32_t)((h >> 6) & 0x3FU) - 44);
        uint8_t ttl = (uint8_t)(12U + (h >> 12) % 14U);
        sim_spawn_particle(ctx, room_id, kind, wx, wy, vx, vy, ttl);
    }
}

static void sim_spawn_loot(
    EngineContext *ctx,
    uint8_t room_id,
    uint8_t z,
    uint8_t kind,
    int16_t tile_x,
    int16_t tile_y,
    uint16_t value
) {
    uint8_t i;
    uint8_t slot = 0U;
    for (i = 0U; i < MAX_LOOT_PILES; i++) {
        if (ctx->loot[i].active == 0U) {
            slot = i;
            break;
        }
    }
    ctx->loot[slot].active      = 1U;
    ctx->loot[slot].room_id     = room_id;
    ctx->loot[slot].elevation_z = z;
    ctx->loot[slot].kind        = kind;
    ctx->loot[slot].tile_x      = tile_x;
    ctx->loot[slot].tile_y      = tile_y;
    ctx->loot[slot].value       = value;
    ctx->loot[slot].bob_timer   = 0U;
}

static void sim_add_gems(EngineContext *ctx, uint8_t player_idx, uint16_t amount) {
    PlayerProfile *prof = &ctx->profiles[player_idx];
    const RomMapTemplate *map = sim_room_map(ctx, ctx->players[player_idx].room_id);
    if (map != NULL && map->is_dungeon != 0U) {
        uint32_t total = (uint32_t)prof->gems_unbanked + (uint32_t)amount;
        prof->gems_unbanked = (total > 65000U) ? 65000U : (uint16_t)total;
    } else {
        uint32_t total = (uint32_t)prof->gems_banked + (uint32_t)amount;
        prof->gems_banked = (total > 65000U) ? 65000U : (uint16_t)total;
    }
    ctx->save_dirty = 1U;
}

static void sim_add_gems_sat(EngineContext *ctx, uint8_t player_idx, uint16_t amount) {
    PlayerProfile *prof = &ctx->profiles[player_idx];
    uint32_t sum = (uint32_t)prof->gems_unbanked + (uint32_t)amount;
    prof->gems_unbanked = (sum > 65000U) ? 65000U : (uint16_t)sum;
    ctx->save_dirty = 1U;
}

static bool sim_spend_gems(EngineContext *ctx, uint8_t player_idx, uint16_t cost) {
    PlayerProfile *prof = &ctx->profiles[player_idx];
    uint32_t avail = (uint32_t)prof->gems_banked + (uint32_t)prof->gems_unbanked;
    if (avail < (uint32_t)cost) {
        return false;
    }
    if (prof->gems_banked >= cost) {
        prof->gems_banked = (uint16_t)(prof->gems_banked - cost);
    } else {
        uint16_t rem = (uint16_t)(cost - prof->gems_banked);
        prof->gems_banked = 0U;
        prof->gems_unbanked = (uint16_t)(prof->gems_unbanked - rem);
    }
    ctx->save_dirty = 1U;
    return true;
}

static uint16_t sim_scale_gem_by_floor(uint16_t base_gems, uint8_t floor_num) {
    uint32_t bonus_pct;
    if (floor_num <= 1U) {
        return base_gems;
    }
    bonus_pct = (uint32_t)(floor_num - 1U) * 15U;
    if (bonus_pct > 150U) {
        bonus_pct = 150U;
    }
    return (uint16_t)(((uint32_t)base_gems * (100U + bonus_pct)) / 100U);
}

static void sim_save_active_profiles(EngineContext *ctx) {
    size_t saved_offset = ctx->scratch_arena.offset;
    uint8_t *buf = (uint8_t *)arena_alloc(&ctx->scratch_arena, 4096U, 4U);
    if (buf != NULL) {
        ctx->profiles[0].generation_id++;
        (void)persist_save_profile_ab(&ctx->profiles[0], k_slot_a, k_slot_b, buf, 4096U);
    }
    ctx->scratch_arena.offset = saved_offset;
    ctx->save_dirty = 0U;
}

static void sim_load_primary_profile(EngineContext *ctx) {
    size_t saved_offset = ctx->scratch_arena.offset;
    uint8_t *buf = (uint8_t *)arena_alloc(&ctx->scratch_arena, 4096U, 4U);
    if (buf != NULL) {
        PlayerProfile loaded;
        memset(&loaded, 0, sizeof(loaded));
        if (persist_load_profile_ab(&loaded, k_slot_a, k_slot_b, buf, 4096U)) {
            if (loaded.max_hp >= 12U && loaded.max_hp <= 24U &&
                loaded.sword_tier >= 1U && loaded.sword_tier <= 4U &&
                loaded.pickaxe_tier >= 1U && loaded.pickaxe_tier <= 4U) {
                ctx->profiles[0] = loaded;
            }
        }
    }
    ctx->scratch_arena.offset = saved_offset;
}

static uint8_t sim_held_dir_from_input(const PlayerInputState *st) {
    uint16_t pad = st->curr_pad;
    bool u = (pad & BTN_UP) != 0U;
    bool d = (pad & BTN_DOWN) != 0U;
    bool l = (pad & BTN_LEFT) != 0U;
    bool r = (pad & BTN_RIGHT) != 0U;
    uint8_t cnt = (uint8_t)((u ? 1U : 0U) + (d ? 1U : 0U) + (l ? 1U : 0U) + (r ? 1U : 0U));
    if (cnt == 0U) {
        return DIR_NONE;
    }
    if (st->last_axis_dir < 4U) {
        if (st->last_axis_dir == DIR_NORTH && u) { return DIR_NORTH; }
        if (st->last_axis_dir == DIR_SOUTH && d) { return DIR_SOUTH; }
        if (st->last_axis_dir == DIR_WEST && l)  { return DIR_WEST; }
        if (st->last_axis_dir == DIR_EAST && r)  { return DIR_EAST; }
    }
    if (u) { return DIR_NORTH; }
    if (d) { return DIR_SOUTH; }
    if (l) { return DIR_WEST; }
    return DIR_EAST;
}

static uint8_t sim_dir_toward(int16_t sx, int16_t sy, int16_t tx, int16_t ty) {
    int16_t dx = (int16_t)(tx - sx);
    int16_t dy = (int16_t)(ty - sy);
    if (sim_abs_i16(dx) >= sim_abs_i16(dy)) {
        return (dx >= 0) ? DIR_EAST : DIR_WEST;
    }
    return (dy >= 0) ? DIR_SOUTH : DIR_NORTH;
}

static bool sim_find_nearest_walkable(
    const EngineContext *ctx,
    uint8_t room_id,
    int16_t cx,
    int16_t cy,
    uint8_t z,
    int16_t *out_x,
    int16_t *out_y
) {
    const RomMapTemplate *map = sim_room_map(ctx, room_id);
    int16_t r;
    if (map == NULL) {
        return false;
    }
    if (cx < 0) { cx = 0; }
    if (cy < 0) { cy = 0; }
    if (cx >= (int16_t)map->width)  { cx = (int16_t)(map->width - 1U); }
    if (cy >= (int16_t)map->height) { cy = (int16_t)(map->height - 1U); }

    if (!sim_check_tile_collision(ctx, room_id, cx, cy, z)) {
        *out_x = cx;
        *out_y = cy;
        return true;
    }
    for (r = 1; r <= 6; r++) {
        int16_t dy;
        for (dy = (int16_t)(-r); dy <= r; dy++) {
            int16_t dx;
            for (dx = (int16_t)(-r); dx <= r; dx++) {
                int16_t tx = (int16_t)(cx + dx);
                int16_t ty = (int16_t)(cy + dy);
                if (!sim_check_tile_collision(ctx, room_id, tx, ty, z)) {
                    *out_x = tx;
                    *out_y = ty;
                    return true;
                }
            }
        }
    }
    *out_x = (int16_t)map->spawn_x;
    *out_y = (int16_t)map->spawn_y;
    return false;
}

static bool sim_tile_blocked_by_actor(
    const EngineContext *ctx,
    const Actor *mover,
    uint8_t room_id,
    int16_t x,
    int16_t y,
    uint8_t z
) {
    uint8_t i;
    /* Villagers (ACTOR_NPC) and players are always pass-through so doorways,
     * bridges, stairs, and 1-tile tunnels are never blocked. */
    if (mover->kind == ACTOR_STALKER ||
        mover->kind == ACTOR_MOB || mover->kind == ACTOR_BOSS) {
        for (i = 0U; i < MAX_ENEMIES; i++) {
            const Actor *e = &ctx->enemies[i];
            if ((e->actor_flags & AFLAG_ACTIVE) == 0U || e == mover) {
                continue;
            }
            if (e->room_id == room_id && e->elevation_z == z &&
                e->tile_x == x && e->tile_y == y) {
                return true;
            }
        }
    }
    return false;
}

static void sim_init_room_instance(EngineContext *ctx, uint8_t room_id) {
    RoomInstance *r = &ctx->rooms[room_id];
    const RomMapTemplate *map = world_get_map_template(room_id);
    memset(r, 0, sizeof(*r));
    r->room_id     = room_id;
    r->template_id = room_id;
    r->day_stamp   = ctx->day_number;
    if (map != NULL) {
        r->width         = map->width;
        r->height        = map->height;
        r->default_space = map->default_space;
        r->instance_flags = (uint8_t)(1U | ((map->is_dungeon != 0U) ? 4U : 0U));
    }
}

static void sim_init_default_profile(PlayerProfile *prof, uint8_t slot) {
    uint8_t i;
    memset(prof, 0, sizeof(*prof));
    sim_copy_str(prof->name, sizeof(prof->name), k_default_names[slot % MAX_LOCAL_PLAYERS]);
    prof->profile_uuid          = 0x5A410001U + (uint32_t)slot;
    prof->generation_id         = 1U;
    prof->gems_banked           = 50U;
    prof->gems_unbanked         = 0U;
    prof->max_hp                = 12U;
    prof->sword_tier            = 1U;
    prof->pickaxe_tier          = 1U;
    prof->armor_tier            = 1U;
    prof->active_soup           = 0U;
    prof->soup_charges          = 0U;
    prof->heart_shards          = 0U;
    prof->gym_rank              = 0U;
    prof->dialogue_tick_enabled = 0U;
    for (i = 0U; i < MAX_NAMED_NPCS; i++) {
        prof->npc_friendship[i] = 1U;
    }
    prof->custom.body_archetype = (uint8_t)(slot & 1U);
    prof->custom.skin_tone      = (uint8_t)(slot % 6U);
    prof->custom.hair_style     = (uint8_t)(slot % 12U);
    prof->custom.hair_color     = (uint8_t)((slot * 2U) % 8U);
    prof->custom.tunic_palette  = (uint8_t)((slot * 3U) % 16U);
    prof->custom.boots_accent   = (uint8_t)(slot % 8U);
    prof->custom.cloak_style    = (uint8_t)(slot % 6U);
    prof->custom.reserved_flags = 0U;
}

static void sim_spawn_player_actor(EngineContext *ctx, uint8_t idx, uint8_t room_id,
                                   int16_t x, int16_t y, uint8_t z, uint8_t dir) {
    Actor *p = &ctx->players[idx];
    memset(p, 0, sizeof(*p));
    p->entity_id     = (uint16_t)(1U + idx);
    p->kind          = ACTOR_PLAYER;
    p->room_id       = room_id;
    p->elevation_z   = z;
    p->facing_dir    = dir;
    p->tile_x        = x;
    p->tile_y        = y;
    p->prev_tile_x   = x;
    p->prev_tile_y   = y;
    p->buffered_dir  = DIR_NONE;
    p->revive_target = 0xFFU;
    p->owner_id      = idx;
    p->hp            = ctx->profiles[idx].max_hp;
    p->max_hp        = ctx->profiles[idx].max_hp;
    p->palette_id    = ctx->profiles[idx].custom.tunic_palette;
    p->state         = STATE_IDLE;
    p->actor_flags   = AFLAG_ACTIVE;
}

static void sim_sync_npc_to_schedule(EngineContext *ctx, uint8_t npc_id, bool snap) {
    const NpcDef *def = npc_get_def(npc_id);
    Actor *a = &ctx->npcs[npc_id];
    const ScheduleEntry *chosen = NULL;
    uint8_t s;
    if (def == NULL) {
        a->actor_flags = 0U;
        return;
    }
    if (def->schedule != NULL && def->schedule_count > 0U) {
        chosen = &def->schedule[0];
        for (s = 0U; s < def->schedule_count; s++) {
            if (def->schedule[s].start_minute <= ctx->world_minute) {
                chosen = &def->schedule[s];
            }
        }
    }
    a->entity_id  = (uint16_t)(100U + npc_id);
    a->kind       = ACTOR_NPC;
    a->palette_id = def->look.tunic_palette;
    a->owner_id   = 0xFFU;
    a->actor_flags = AFLAG_ACTIVE;
    if (a->max_hp == 0U) {
        a->max_hp = 12U;
        a->hp     = 12U;
    }
    if (chosen != NULL) {
        uint8_t dst_room = chosen->room_id;
        if (dst_room >= MAX_ACTIVE_ROOMS) {
            dst_room = def->home_room;
        }
        if (dst_room >= MAX_ACTIVE_ROOMS) {
            dst_room = ROOM_ID_VILLAGE;
        }
        if (snap || a->room_id != dst_room) {
            a->room_id     = dst_room;
            a->tile_x      = (int16_t)chosen->target_x;
            a->tile_y      = (int16_t)chosen->target_y;
            a->prev_tile_x = a->tile_x;
            a->prev_tile_y = a->tile_y;
            a->facing_dir  = (chosen->facing_dir < 4U) ? chosen->facing_dir : DIR_SOUTH;
            a->step_progress = 0U;
            a->target_x    = a->tile_x;
            a->target_y    = a->tile_y;
        } else {
            a->target_x = (int16_t)chosen->target_x;
            a->target_y = (int16_t)chosen->target_y;
            if (a->tile_x == a->target_x && a->tile_y == a->target_y && a->step_progress == 0U) {
                a->facing_dir = (chosen->facing_dir < 4U) ? chosen->facing_dir : DIR_SOUTH;
            }
        }
        sim_set_ai(a, AI_SCHEDULE, def->category);
    } else if (snap) {
        const RomMapTemplate *map = sim_room_map(ctx, ROOM_ID_VILLAGE);
        a->room_id     = ROOM_ID_VILLAGE;
        a->tile_x      = (int16_t)((map != NULL ? map->spawn_x : 8U) + (npc_id % 5U));
        a->tile_y      = (int16_t)((map != NULL ? map->spawn_y : 8U) + (npc_id / 8U));
        a->prev_tile_x = a->tile_x;
        a->prev_tile_y = a->tile_y;
        a->facing_dir  = DIR_SOUTH;
        sim_set_ai(a, AI_SCHEDULE, def->category);
    }
}

static void sim_spawn_gym_boss(EngineContext *ctx) {
    uint8_t i;
    uint8_t slot = 0xFFU;
    uint8_t boss_idx;
    uint8_t party = 0U;
    uint32_t base_hp;
    uint32_t scaled_hp;
    const RomMapTemplate *map = sim_room_map(ctx, ROOM_ID_GYM);
    if (map == NULL) {
        return;
    }
    for (i = 0U; i < MAX_ENEMIES; i++) {
        if ((ctx->enemies[i].actor_flags & AFLAG_ACTIVE) != 0U &&
            ctx->enemies[i].room_id == ROOM_ID_GYM &&
            ctx->enemies[i].kind == ACTOR_BOSS) {
            return; /* Already active */
        }
        if ((ctx->enemies[i].actor_flags & AFLAG_ACTIVE) == 0U && slot == 0xFFU) {
            slot = i;
        }
    }
    if (slot == 0xFFU) {
        slot = 0U;
    }
    for (i = 0U; i < ctx->local_players; i++) {
        if (ctx->players[i].room_id == ROOM_ID_GYM) {
            party++;
        }
    }
    if (party == 0U) {
        party = 1U;
    }
    boss_idx = (uint8_t)(ctx->profiles[0].gym_rank % 5U);
    base_hp = (uint32_t)(24U + (uint32_t)boss_idx * 10U);
    /* Exact 1 + 0.45 * (party - 1) in integer math */
    scaled_hp = base_hp + (base_hp * 9U * (uint32_t)(party - 1U)) / 20U;
    if (scaled_hp > 200U) {
        scaled_hp = 200U;
    }
    Actor *b = &ctx->enemies[slot];
    memset(b, 0, sizeof(*b));
    b->entity_id   = (uint16_t)(500U + slot);
    b->kind        = ACTOR_BOSS;
    b->room_id     = ROOM_ID_GYM;
    b->elevation_z = map->spawn_z;
    b->tile_x      = (int16_t)(map->width / 2U);
    b->tile_y      = (int16_t)(map->height / 3U);
    b->prev_tile_x = b->tile_x;
    b->prev_tile_y = b->tile_y;
    b->facing_dir  = DIR_SOUTH;
    b->hp          = (uint8_t)scaled_hp;
    b->max_hp      = (uint8_t)scaled_hp;
    b->state       = STATE_IDLE;
    b->state_timer = 90U;
    b->palette_id  = (uint8_t)(10U + boss_idx);
    b->actor_flags = AFLAG_ACTIVE;
    b->owner_id    = 0xFFU;
    b->revive_target = 0xFFU;
    sim_set_ai(b, AI_HUNT, boss_idx);
}

static void sim_update_music_bed(EngineContext *ctx) {
    uint8_t best_zone = ZONE_VILLAGE;
    uint8_t best_space = SPACE_OUTDOOR;
    uint8_t i;
    int32_t best_prio = -1;

    for (i = 0U; i < ctx->local_players; i++) {
        uint8_t rid = ctx->players[i].room_id;
        const RomMapTemplate *map = sim_room_map(ctx, rid);
        if (map == NULL) {
            continue;
        }
        int32_t prio = 0;
        if (map->default_zone == ZONE_TEMPLE)  { prio = 1; }
        if (map->default_zone == ZONE_DUNGEON) { prio = 2; }
        if (map->default_zone == ZONE_GYM)     { prio = 3; }
        if (prio > best_prio) {
            best_prio  = prio;
            best_zone  = map->default_zone;
            best_space = map->default_space;
        }
    }

    if (ctx->music_hysteresis_ticks > 0U) {
        ctx->music_hysteresis_ticks--;
        if (best_space != ctx->active_music_space && best_zone == ctx->active_music_zone) {
            ctx->active_music_space = best_space;
            sim_emit_audio(ctx, AUD_CMD_SET_ACOUSTIC_SPACE, best_space, 0U, 0U, 0U);
        }
        return;
    }

    if (best_zone != ctx->active_music_zone) {
        ctx->active_music_zone  = best_zone;
        ctx->active_music_space = best_space;
        ctx->music_hysteresis_ticks = 240U; /* 4-second hysteresis lock */
        sim_emit_audio(ctx, AUD_CMD_SET_MAJOR_ZONE, best_zone, best_space, 0U, 0U);
    } else if (best_space != ctx->active_music_space) {
        ctx->active_music_space = best_space;
        sim_emit_audio(ctx, AUD_CMD_SET_ACOUSTIC_SPACE, best_space, 0U, 0U, 0U);
    }
}

static void sim_update_fog_for_player(EngineContext *ctx, uint8_t player_idx) {
    Actor *p = &ctx->players[player_idx];
    const RomMapTemplate *map = sim_room_map(ctx, p->room_id);
    RoomInstance *room;
    int16_t radius;
    int16_t dy;
    int16_t dx;
    if (map == NULL || map->is_dungeon == 0U) {
        return;
    }
    room = &ctx->rooms[p->room_id];
    radius = (int16_t)TORCH_RADIUS_BASE_TILES;
    for (dy = (int16_t)(-radius); dy <= radius; dy++) {
        int16_t ty = (int16_t)(p->tile_y + dy);
        if (ty < 0 || ty >= (int16_t)map->height) {
            continue;
        }
        for (dx = (int16_t)(-radius); dx <= radius; dx++) {
            int16_t tx = (int16_t)(p->tile_x + dx);
            if (tx < 0 || tx >= (int16_t)map->width) {
                continue;
            }
            if ((int32_t)dx * (int32_t)dx + (int32_t)dy * (int32_t)dy <=
                (int32_t)radius * (int32_t)radius) {
                uint16_t idx = (uint16_t)((uint16_t)ty * (uint16_t)map->width + (uint16_t)tx);
                if (idx < (uint16_t)(sizeof(room->explored) * 8U)) {
                    room_set_explored(room, idx);
                }
            }
        }
    }
}

static void sim_damage_player(EngineContext *ctx, uint8_t player_idx, uint8_t raw_dmg,
                              int16_t src_x, int16_t src_y, bool is_stalker) {
    Actor *p = &ctx->players[player_idx];
    PlayerProfile *prof = &ctx->profiles[player_idx];
    uint8_t dmg = raw_dmg;
    uint8_t armor_red;

    if ((p->actor_flags & AFLAG_ACTIVE) == 0U || p->state == STATE_DOWNED ||
        p->state == STATE_FAINTED || p->invuln_ticks > 0U) {
        return;
    }

    /* Armor trims minor mob dmg; Stalkers stay intimidating but fair */
    armor_red = (uint8_t)(prof->armor_tier - 1U);
    if (prof->active_soup == 3U && prof->soup_charges > 0U) {
        armor_red = (uint8_t)(armor_red + 1U);
        prof->soup_charges--;
        if (prof->soup_charges == 0U) {
            prof->active_soup = 0U;
        }
    }
    if (is_stalker) {
        if (dmg > 2U && armor_red >= 2U) {
            dmg = (uint8_t)(dmg - 1U);
        }
    } else if (armor_red > 0U) {
        dmg = (dmg > armor_red) ? (uint8_t)(dmg - armor_red) : 1U;
    }

    p->invuln_ticks    = POST_HIT_IFRAMES_TICKS;
    p->hit_flash_ticks = HIT_FLASH_TICKS;
    p->hitstop_ticks   = HITSTOP_TICKS_DEFAULT;
    ctx->av_sync.impact_flash = 96U;
    ctx->viewports[player_idx].shake_ticks = 4U;
    ctx->viewports[player_idx].shake_mag   = is_stalker ? 2U : 1U;

    /* 1-tile knockback onto valid walkable tile */
    {
        uint8_t kb_dir = (src_x == p->tile_x && src_y == p->tile_y)
            ? sim_opposite_dir(p->facing_dir)
            : sim_dir_toward(src_x, src_y, p->tile_x, p->tile_y);
        uint8_t k;
        for (k = 0U; k < 4U; k++) {
            uint8_t try_dir = (uint8_t)((kb_dir + k) & 3U);
            int16_t kx = (int16_t)(p->tile_x + k_dir_dx[try_dir]);
            int16_t ky = (int16_t)(p->tile_y + k_dir_dy[try_dir]);
            if (!sim_check_tile_collision(ctx, p->room_id, kx, ky, p->elevation_z)) {
                p->prev_tile_x   = p->tile_x;
                p->prev_tile_y   = p->tile_y;
                p->tile_x        = kx;
                p->tile_y        = ky;
                p->step_progress = STEP_MAX;
                p->step_speed    = STEP_SPEED_DASH;
                break;
            }
        }
    }

    if (p->hp > dmg) {
        p->hp = (uint8_t)(p->hp - dmg);
        sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_PLAYER_HURT,
                       sim_pan_for_player(ctx, player_idx), 220U, 0U);
        sim_burst_particles(ctx, p->room_id, 1U, p->tile_x, p->tile_y, 5U);
    } else {
        uint8_t i;
        p->hp = 0U;
        if (p->room_id == ROOM_ID_GYM) {
            /* Zero loot risk in Village Gym: reset cleanly to lobby */
            const RomMapTemplate *map = sim_room_map(ctx, ROOM_ID_GYM);
            p->hp = p->max_hp;
            p->state = STATE_IDLE;
            if (map != NULL) {
                p->tile_x = (int16_t)map->spawn_x;
                p->tile_y = (int16_t)map->spawn_y;
                p->prev_tile_x = p->tile_x;
                p->prev_tile_y = p->tile_y;
                p->step_progress = 0U;
            }
            sim_open_dialogue(ctx, "Defeated in the Gym. Try again.");
            return;
        }
        p->state           = STATE_DOWNED;
        p->state_timer     = DOWNED_FORFEIT_TICKS; /* 5.0 seconds */
        p->revive_progress = 0U;
        p->step_progress   = 0U;
        sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_DOWNED_PULSE,
                       sim_pan_for_player(ctx, player_idx), 240U, 0U);

        /* Clear Stalker aggro on downed player */
        for (i = 0U; i < MAX_ENEMIES; i++) {
            Actor *e = &ctx->enemies[i];
            if ((e->actor_flags & AFLAG_ACTIVE) != 0U && e->kind == ACTOR_STALKER &&
                e->room_id == p->room_id && e->owner_id == player_idx) {
                e->owner_id = 0xFFU;
                sim_set_ai_state(e, AI_PATROL);
                e->state_timer = 0U;
            }
        }
    }
}

static void sim_open_chest_at(EngineContext *ctx, uint8_t player_idx, int16_t cx, int16_t cy) {
    Actor *p = &ctx->players[player_idx];
    const RomMapTemplate *map = sim_room_map(ctx, p->room_id);
    RoomInstance *room = &ctx->rooms[p->room_id];
    uint8_t chest_idx = sim_find_chest_index(map, cx, cy);
    uint16_t reward;
    char msg[64];

    if (chest_idx == 0xFFU || room_is_chest_open(room, chest_idx)) {
        return;
    }
    room_set_chest_open(room, chest_idx);
    reward = sim_scale_gem_by_floor((uint16_t)(40U + (sim_hash_u32(chest_idx + ctx->day_number) % 36U)),
                                    (map != NULL && map->is_dungeon != 0U) ? 1U : 1U);
    sim_add_gems(ctx, player_idx, reward);
    sim_burst_particles(ctx, p->room_id, 1U, cx, cy, 8U);
    sim_emit_audio(ctx, AUD_CMD_TRIGGER_FANFARE, 1U, 0U, 0U, 0U);
    sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP,
                   sim_pan_for_player(ctx, player_idx), 220U, 0U);

    sim_copy_str(msg, sizeof(msg), "Found ");
    sim_append_u32(msg, sizeof(msg), reward);
    sim_append_str(msg, sizeof(msg), " Gems!");
    if ((sim_hash_u32((uint32_t)chest_idx * 7U + ctx->day_number) & 3U) == 0U) {
        ctx->profiles[player_idx].heart_shards++;
        if (ctx->profiles[player_idx].heart_shards >= 4U && ctx->profiles[player_idx].max_hp < 24U) {
            ctx->profiles[player_idx].heart_shards = 0U;
            ctx->profiles[player_idx].max_hp = (uint8_t)(ctx->profiles[player_idx].max_hp + 2U);
            p->max_hp = ctx->profiles[player_idx].max_hp;
            p->hp = p->max_hp;
            sim_append_str(msg, sizeof(msg), " +1 Heart!");
        } else {
            sim_append_str(msg, sizeof(msg), " +Heart Shard!");
        }
    }
    sim_open_dialogue(ctx, msg);
}

static const char *sim_next_npc_dialogue_line(Actor *n, uint8_t npc_id, const NpcDef *def) {
    uint8_t count = npc_get_dialogue_count(npc_id);
    const char *line = NULL;
    if (count > 0U) {
        uint8_t cursor = (uint8_t)(n->combo_step_and_queued % count);
        line = npc_get_dialogue_line(npc_id, cursor);
        n->combo_step_and_queued = (uint8_t)((cursor + 1U) % count);
    }
    if (line == NULL) {
        line = (def->line_default != NULL) ? def->line_default : "Quiet winds today.";
    }
    return line;
}

static bool sim_try_interact_tile_or_npc(EngineContext *ctx, uint8_t player_idx) {
    Actor *p = &ctx->players[player_idx];
    const RomMapTemplate *map = sim_room_map(ctx, p->room_id);
    RoomInstance *room = &ctx->rooms[p->room_id];
    int16_t fx = (int16_t)(p->tile_x + k_dir_dx[p->facing_dir]);
    int16_t fy = (int16_t)(p->tile_y + k_dir_dy[p->facing_dir]);
    uint8_t i;

    /* Check NPC directly in front or standing on same tile */
    for (i = 0U; i < MAX_TOTAL_NPCS; i++) {
        Actor *n = &ctx->npcs[i];
        if ((n->actor_flags & AFLAG_ACTIVE) == 0U || n->room_id != p->room_id) {
            continue;
        }
        if ((n->tile_x == fx && n->tile_y == fy) ||
            (n->tile_x == p->tile_x && n->tile_y == p->tile_y)) {
            const NpcDef *def = npc_get_def(i);
            n->facing_dir = sim_opposite_dir(p->facing_dir);
            if (def == NULL) {
                continue;
            }
            if (sim_str_contains_ci(def->name, "Bram")) {
                ctx->shop_kind       = 1U;
                ctx->shop_cursor     = 0U;
                ctx->shop_player_idx = player_idx;
                ctx->app_mode        = APP_MODE_SHOP;
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
                return true;
            }
            if (sim_str_contains_ci(def->name, "Martha") || sim_str_contains_ci(def->name, "Tara")) {
                ctx->shop_kind       = 2U;
                ctx->shop_cursor     = 0U;
                ctx->shop_player_idx = player_idx;
                ctx->app_mode        = APP_MODE_SHOP;
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
                return true;
            }
            if (sim_str_contains_ci(def->name, "Vael")) {
                ctx->shop_kind       = 3U;
                ctx->shop_cursor     = 0U;
                ctx->shop_player_idx = player_idx;
                ctx->app_mode        = APP_MODE_SHOP;
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
                return true;
            }
            if (sim_str_contains_ci(def->name, "Lina")) {
                ctx->custom_player_idx = player_idx;
                ctx->custom_field = 0U;
                ctx->menu_cursor = CUSTOM_RET_PLAY;
                ctx->app_mode = APP_MODE_CUSTOMIZE;
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
                return true;
            }
            sim_open_dialogue(ctx, sim_next_npc_dialogue_line(n, i, def));
            return true;
        }
    }

    /* Check interactive tile directly ahead */
    if (map != NULL) {
        uint16_t ftid = sim_effective_tile_id(map, room, fx, fy);
        if (sim_tile_has_prop(map, room, fx, fy, TMAT_CHEST)) {
            if (p->room_id == ROOM_ID_HOME) {
                PlayerProfile *prof = &ctx->profiles[player_idx];
                char smsg[96];
                if (prof->gems_unbanked > 0U) {
                    uint32_t total = (uint32_t)prof->gems_banked + (uint32_t)prof->gems_unbanked;
                    prof->gems_banked = (total > 65000U) ? 65000U : (uint16_t)total;
                    prof->gems_unbanked = 0U;
                    ctx->save_dirty = 1U;
                    sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, sim_pan_for_player(ctx, player_idx), 220U, 0U);
                    sim_copy_str(smsg, sizeof(smsg), "Stored in your chest! Vault: ");
                } else {
                    sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
                    sim_copy_str(smsg, sizeof(smsg), "Personal Chest Vault: ");
                }
                sim_append_u32(smsg, sizeof(smsg), prof->gems_banked);
                sim_append_str(smsg, sizeof(smsg), " Gems.");
                sim_open_dialogue(ctx, smsg);
                return true;
            }
            sim_open_chest_at(ctx, player_idx, fx, fy);
            return true;
        }
        if (ftid == TILE_BARREL) {
            uint8_t k;
            p->actor_flags |= AFLAG_HIDDEN;
            for (k = 0U; k < MAX_ENEMIES; k++) {
                Actor *en = &ctx->enemies[k];
                if ((en->actor_flags & AFLAG_ACTIVE) != 0U && en->kind == ACTOR_STALKER &&
                    en->owner_id == player_idx) {
                    en->owner_id = 0xFFU;
                    sim_set_ai_state(en, AI_PATROL);
                }
            }
            ctx->barrel_cursor     = 0U;
            ctx->barrel_player_idx = player_idx;
            ctx->barrel_anim_timer = 18U;
            ctx->barrel_anim_dir   = 1U;
            ctx->barrel_tx         = fx;
            ctx->barrel_ty         = fy;
            ctx->app_mode          = APP_MODE_BARREL;
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
            return true;
        }
        if (ftid == TILE_BARN) {
            sim_open_dialogue(ctx, "A warm timber storehouse stocked with grain sacks and crates.");
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
            return true;
        }
        if (ftid == TILE_SIGNPOST) {
            if (p->room_id == ROOM_ID_VILLAGE) {
                if (ctx->quest_kind == 0U) {
                    static const uint8_t k_qgoal[3] = { 5U, 3U, 2U };
                    static const uint16_t k_qrew[3] = { 60U, 80U, 50U };
                    uint8_t qk = (uint8_t)((sim_hash_u32(ctx->sim_tick_count + 11U) % 3U) + 1U);
                    ctx->quest_kind     = qk;
                    ctx->quest_progress = 0U;
                    ctx->quest_goal     = k_qgoal[qk - 1U];
                    ctx->quest_reward   = k_qrew[qk - 1U];
                    if (qk == 1U) {
                        sim_open_dialogue(ctx, "Task: Dig 5 dungeon rocks! Reward: 60 Gems.");
                    } else if (qk == 2U) {
                        sim_open_dialogue(ctx, "Task: Defeat 3 dungeon mobs! Reward: 80 Gems.");
                    } else {
                        sim_open_dialogue(ctx, "Task: Catch 2 river fish! Reward: 50 Gems.");
                    }
                } else {
                    char qmsg[96];
                    sim_copy_str(qmsg, sizeof(qmsg), (ctx->quest_kind == 1U) ? "Quest Dig: " :
                                 ((ctx->quest_kind == 2U) ? "Quest Slay: " : "Quest Fish: "));
                    sim_append_u32(qmsg, sizeof(qmsg), ctx->quest_progress);
                    sim_append_str(qmsg, sizeof(qmsg), "/");
                    sim_append_u32(qmsg, sizeof(qmsg), ctx->quest_goal);
                    sim_append_str(qmsg, sizeof(qmsg), "  (Reward ");
                    sim_append_u32(qmsg, sizeof(qmsg), ctx->quest_reward);
                    sim_append_str(qmsg, sizeof(qmsg), "G)");
                    sim_open_dialogue(ctx, qmsg);
                }
            } else if (p->room_id == ROOM_ID_GYM) {
                if (fx < 10) {
                    p->hp = p->max_hp;
                    ctx->gym_fight_ticks = 0U;
                    sim_spawn_gym_boss(ctx);
                    sim_open_dialogue(ctx, "Left Arena: Boss fight booked! HP full & timer set.");
                } else if (fx > 13) {
                    uint8_t pi;
                    for (pi = 0U; pi < ctx->local_players; pi++) {
                        ctx->players[pi].hp = ctx->players[pi].max_hp;
                    }
                    if (ctx->local_players >= 2U) {
                        sim_open_dialogue(ctx, "Right Arena: PvP Sparring LIVE! First to 3 KOs wins.");
                    } else {
                        sim_open_dialogue(ctx, "Right Arena: Set 2-4 Players in Menu for PvP Arena!");
                    }
                } else {
                    sim_open_dialogue(ctx, "Gym Lobby: Left = Boss Fight | Right = Multiplayer PvP.");
                }
            } else if (p->room_id == ROOM_ID_COMMUNITY) {
                ctx->hub_kind = 1U;
                ctx->hub_cursor = 0U;
                ctx->shop_player_idx = player_idx;
                ctx->app_mode = APP_MODE_HUB_MENU;
            } else if (p->room_id == ROOM_ID_RESTAURANT) {
                ctx->hub_kind = 2U;
                ctx->hub_cursor = 0U;
                ctx->shop_player_idx = player_idx;
                ctx->app_mode = APP_MODE_HUB_MENU;
            } else {
                sim_open_dialogue(ctx, "Carved stone sign: Explore carefully and watch for Stalkers.");
            }
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
            return true;
        }
        if (ftid == TILE_BED) {
            p->hp = p->max_hp;
            sim_save_active_profiles(ctx);
            ctx->house_shop_cursor = 0U;
            ctx->shop_player_idx = player_idx;
            ctx->app_mode = APP_MODE_HOUSE_SHOP;
            sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, sim_pan_for_player(ctx, player_idx), 180U, 0U);
            return true;
        }
        if (ftid == TILE_WAGON) {
            ctx->shop_kind       = 4U;
            ctx->shop_cursor     = 0U;
            ctx->shop_player_idx = player_idx;
            ctx->app_mode        = APP_MODE_SHOP;
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
            return true;
        }
        if (ftid == TILE_WATER && p->room_id == ROOM_ID_VILLAGE) {
            ctx->fish_player_idx = player_idx;
            ctx->fish_state      = 1U;
            ctx->fish_timer      = (uint16_t)(55U + (sim_hash_u32(ctx->sim_tick_count + 17U) % 55U));
            ctx->fish_rarity     = 0U;
            ctx->app_mode        = APP_MODE_FISHING;
            sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_FOOTSTEP, sim_pan_for_player(ctx, player_idx), 140U, 0U);
            return true;
        }
        if (sim_tile_has_prop(map, room, fx, fy, TMAT_MIRROR) ||
            sim_tile_has_prop(map, room, fx, fy, TMAT_SHOP_TAILOR)) {
            ctx->custom_player_idx = player_idx;
            ctx->custom_field = 0U;
            ctx->menu_cursor = CUSTOM_RET_PLAY;
            ctx->app_mode = APP_MODE_CUSTOMIZE;
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
            return true;
        }
        if (sim_tile_has_prop(map, room, fx, fy, TMAT_SOUP_POT)) {
            ctx->shop_kind       = 2U;
            ctx->shop_cursor     = 0U;
            ctx->shop_player_idx = player_idx;
            ctx->app_mode        = APP_MODE_SHOP;
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
            return true;
        }
        if (sim_tile_has_prop(map, room, fx, fy, TMAT_FORGE) ||
            sim_tile_has_prop(map, room, fx, fy, TMAT_SHOP_SMITH)) {
            ctx->shop_kind       = 1U;
            ctx->shop_cursor     = 0U;
            ctx->shop_player_idx = player_idx;
            ctx->app_mode        = APP_MODE_SHOP;
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
            return true;
        }
    }
    return false;
}

static bool sim_coord_in_sword_arc(
    int16_t px,
    int16_t py,
    int16_t dx,
    int16_t dy,
    int16_t tx,
    int16_t ty,
    bool is_spin,
    bool is_thrust
) {
    /* Player's own tile: always hit enemies lunging on top of the player */
    if (tx == px && ty == py) {
        return true;
    }
    if (is_spin) {
        if (sim_abs_i16((int16_t)(tx - px)) <= 1 &&
            sim_abs_i16((int16_t)(ty - py)) <= 1) {
            return true;
        }
    }
    /* True 1x3 front arc: center, front-left, front-right */
    if ((tx == (int16_t)(px + dx) && ty == (int16_t)(py + dy)) ||
        (tx == (int16_t)(px + dx - dy) && ty == (int16_t)(py + dy + dx)) ||
        (tx == (int16_t)(px + dx + dy) && ty == (int16_t)(py + dy - dx))) {
        return true;
    }
    if (is_thrust) {
        if (tx == (int16_t)(px + dx * 2) && ty == (int16_t)(py + dy * 2)) {
            return true;
        }
    }
    return false;
}

static bool sim_enemy_in_front_arc(const EngineContext *ctx, const Actor *p) {
    int16_t dx = k_dir_dx[p->facing_dir];
    int16_t dy = k_dir_dy[p->facing_dir];
    uint8_t i;
    for (i = 0U; i < MAX_ENEMIES; i++) {
        const Actor *e = &ctx->enemies[i];
        bool is_bat;
        if ((e->actor_flags & AFLAG_ACTIVE) == 0U || e->room_id != p->room_id ||
            e->kind == ACTOR_MINER) {
            continue;
        }
        is_bat = (e->kind == ACTOR_MOB && sim_ai_subtype(e) == MOB_BAT);
        if (e->elevation_z != p->elevation_z && !is_bat) {
            continue;
        }
        if (sim_coord_in_sword_arc(p->tile_x, p->tile_y, dx, dy,
                                   e->tile_x, e->tile_y, false, false)) {
            return true;
        }
        if (e->step_progress > 0U &&
            sim_coord_in_sword_arc(p->tile_x, p->tile_y, dx, dy,
                                   e->prev_tile_x, e->prev_tile_y, false, false)) {
            return true;
        }
    }
    return false;
}

static void sim_try_sword_hit_enemies(EngineContext *ctx, uint8_t player_idx, uint8_t combo_step) {
    Actor *p = &ctx->players[player_idx];
    const PlayerProfile *prof = &ctx->profiles[player_idx];
    uint8_t base_dmg = (uint8_t)(1U + prof->sword_tier); /* 2, 3, 4, 5 */
    uint8_t dmg = (combo_step == 3U) ? (uint8_t)(((uint32_t)base_dmg * 9U) / 5U) : base_dmg;
    if (ctx->anvil_buff_ticks > 0U && dmg < 250U) {
        dmg = (uint8_t)(dmg + 1U);
    }
    bool is_spin = (combo_step == 3U && prof->sword_tier >= 3U);
    bool is_thrust = (combo_step == 3U && prof->sword_tier < 3U) ||
                     (combo_step == 3U && prof->sword_tier == 4U && p->hp >= p->max_hp);
    int16_t dx = k_dir_dx[p->facing_dir];
    int16_t dy = k_dir_dy[p->facing_dir];
    uint8_t i;
    bool hit_any = false;
    bool hit_stalker = false;

    for (i = 0U; i < MAX_ENEMIES; i++) {
        Actor *e = &ctx->enemies[i];
        bool in_arc;
        bool is_bat;
        if ((e->actor_flags & AFLAG_ACTIVE) == 0U || e->room_id != p->room_id ||
            e->kind == ACTOR_MINER) {
            continue;
        }
        is_bat = (e->kind == ACTOR_MOB && sim_ai_subtype(e) == MOB_BAT);
        if (e->elevation_z != p->elevation_z && !is_bat) {
            continue;
        }
        in_arc = sim_coord_in_sword_arc(p->tile_x, p->tile_y, dx, dy,
                                        e->tile_x, e->tile_y, is_spin, is_thrust);
        if (!in_arc && e->step_progress > 0U) {
            in_arc = sim_coord_in_sword_arc(p->tile_x, p->tile_y, dx, dy,
                                            e->prev_tile_x, e->prev_tile_y, is_spin, is_thrust);
        }
        if (!in_arc) {
            continue;
        }

        /* Bone Guard frontal Hit 1 block with brief telegraph/spark */
        if (e->kind == ACTOR_MOB && sim_ai_subtype(e) == MOB_BONE_GUARD &&
            combo_step == 1U && (e->actor_flags & AFLAG_SHIELD) != 0U &&
            e->facing_dir == sim_opposite_dir(p->facing_dir)) {
            e->actor_flags     = (uint8_t)(e->actor_flags & ~(AFLAG_SHIELD | AFLAG_ENRAGED));
            e->hit_flash_ticks = HIT_FLASH_TICKS;
            e->state           = STATE_IDLE;
            e->state_timer     = 15U;
            e->noise_cooldown  = 120U; /* 2.0 s before raising shield again */
            e->dash_cooldown   = 24U;
            p->hitstop_ticks   = HITSTOP_TICKS_DEFAULT;
            sim_burst_particles(ctx, e->room_id, 1U, e->tile_x, e->tile_y, 6U);
            sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_DIG_UNBREAKABLE,
                           sim_pan_for_player(ctx, player_idx), 200U, 0U);
            continue;
        }

        hit_any = true;
        if (e->kind == ACTOR_STALKER) {
            hit_stalker = true;
        }
        e->hit_flash_ticks = HIT_FLASH_TICKS;
        e->hitstop_ticks   = HITSTOP_TICKS_DEFAULT;
        p->hitstop_ticks   = HITSTOP_TICKS_DEFAULT;
        ctx->av_sync.impact_flash = 88U;
        ctx->viewports[player_idx].shake_ticks = 4U;
        ctx->viewports[player_idx].shake_mag   = hit_stalker ? 2U : 1U;

        /* Knockback away from player if walkable and unoccupied */
        {
            int16_t kx = (int16_t)(e->tile_x + dx);
            int16_t ky = (int16_t)(e->tile_y + dy);
            if (!sim_check_tile_collision(ctx, e->room_id, kx, ky, e->elevation_z) &&
                !sim_tile_blocked_by_actor(ctx, e, e->room_id, kx, ky, e->elevation_z)) {
                e->prev_tile_x   = e->tile_x;
                e->prev_tile_y   = e->tile_y;
                e->tile_x        = kx;
                e->tile_y        = ky;
                e->step_progress = STEP_MAX;
                e->step_speed    = STEP_SPEED_DASH;
            }
        }

        if (e->kind == ACTOR_STALKER && combo_step == 3U) {
            sim_set_ai_state(e, AI_STUNNED);
            e->state_timer = 45U;
        } else if (e->kind == ACTOR_MOB) {
            uint8_t hit_sub = sim_ai_subtype(e);
            if (hit_sub == MOB_SCARAB) {
                /* Scarab flees briefly after taking damage */
                e->noise_cooldown = 75U;
                e->state_timer    = 0U;
                e->actor_flags   |= AFLAG_ALERT;
            } else if (hit_sub == MOB_BONE_GUARD) {
                /* Stagger cancels any pending lunge telegraph */
                e->actor_flags = (uint8_t)(e->actor_flags & ~AFLAG_ENRAGED);
                e->state_timer = 20U;
                e->state       = STATE_IDLE;
            }
        }

        if (e->hp > dmg) {
            e->hp = (uint8_t)(e->hp - dmg);
        } else {
            uint8_t sub = sim_ai_subtype(e);
            uint16_t gems = 10U;
            if (e->kind == ACTOR_BOSS) {
                char msg[128];
                uint16_t secs = (uint16_t)(ctx->gym_fight_ticks / 60U);
                uint16_t tenths = (uint16_t)(((ctx->gym_fight_ticks % 60U) * 10U) / 60U);
                uint16_t score = (secs < 100U) ? (uint16_t)((100U - secs) * 25U + (uint16_t)sub * 200U) : 250U;
                if ((ctx->village_projects & (1U << 3)) != 0U) {
                    score = (uint16_t)((uint32_t)score + (uint32_t)score / 5U);
                }
                ctx->gym_score = score;
                ctx->boss_medal_mask = (uint8_t)(ctx->boss_medal_mask | (uint8_t)(1U << (sub % 5U)));
                ctx->gym_fight_ticks = 0U;
                sim_add_gems_sat(ctx, player_idx, 100U);
                if (ctx->profiles[player_idx].gym_rank < 4U) {
                    ctx->profiles[player_idx].gym_rank++;
                }
                p->hp = p->max_hp;
                sim_emit_audio(ctx, AUD_CMD_TRIGGER_FANFARE, 3U, 0U, 0U, 0U);
                sim_copy_str(msg, sizeof(msg), k_boss_names[sub % 5U]);
                sim_append_str(msg, sizeof(msg), " KO! ");
                sim_append_u32(msg, sizeof(msg), secs);
                sim_append_str(msg, sizeof(msg), ".");
                sim_append_u32(msg, sizeof(msg), tenths);
                sim_append_str(msg, sizeof(msg), "s Score:");
                sim_append_u32(msg, sizeof(msg), score);
                sim_append_str(msg, sizeof(msg), " HP Full!");
                sim_open_dialogue(ctx, msg);
            } else if (e->kind == ACTOR_STALKER) {
                gems = 60U;
                sim_spawn_loot(ctx, e->room_id, e->elevation_z, 1U, e->tile_x, e->tile_y, gems);
            } else {
                if (sub == MOB_SLIME)      { gems = 8U; }
                else if (sub == MOB_SCARAB){ gems = 12U; }
                else if (sub == MOB_BAT)   { gems = 9U; }
                else                       { gems = 28U; }
                sim_spawn_loot(ctx, e->room_id, e->elevation_z, 0U, e->tile_x, e->tile_y, gems);
                if (sub == MOB_BONE_GUARD &&
                    (sim_hash_u32(ctx->sim_tick_count + i) & 3U) == 0U) {
                    sim_spawn_loot(ctx, e->room_id, e->elevation_z, 2U, e->tile_x, e->tile_y, 1U);
                }
            }
            sim_burst_particles(ctx, e->room_id, 1U, e->tile_x, e->tile_y, 10U);
            e->actor_flags = 0U;
        }
    }

    if (hit_any) {
        uint8_t nrad = (prof->active_soup == 2U) ? 3U : 5U;
        sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_HIT_IMPACT,
                       sim_pan_for_player(ctx, player_idx), 230U, 0U);
        sim_apply_noise(ctx, p->room_id, p->tile_x, p->tile_y, nrad);
    }

    /* Multiplayer Split-Screen PvP Sparring inside Gym Right Arena Wing (x >= 13) */
    if (p->room_id == ROOM_ID_GYM && p->tile_x >= 13 && ctx->local_players >= 2U) {
        uint8_t oi;
        for (oi = 0U; oi < ctx->local_players; oi++) {
            Actor *op = &ctx->players[oi];
            if (oi == player_idx || (op->actor_flags & AFLAG_ACTIVE) == 0U ||
                op->room_id != ROOM_ID_GYM || op->tile_x < 13 || op->invuln_ticks > 0U) {
                continue;
            }
            if (sim_coord_in_sword_arc(p->tile_x, p->tile_y, dx, dy,
                                       op->tile_x, op->tile_y, is_spin, is_thrust)) {
                op->invuln_ticks = 45U;
                op->hit_flash_ticks = HIT_FLASH_TICKS;
                op->hitstop_ticks = HITSTOP_TICKS_DEFAULT;
                p->hitstop_ticks = HITSTOP_TICKS_DEFAULT;
                sim_burst_particles(ctx, ROOM_ID_GYM, 1U, op->tile_x, op->tile_y, 6U);
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_HIT_IMPACT,
                               sim_pan_for_player(ctx, oi), 220U, 0U);
                if (op->hp > dmg) {
                    op->hp = (uint8_t)(op->hp - dmg);
                } else {
                    char pmsg[96];
                    op->hp = op->max_hp;
                    p->hp  = p->max_hp;
                    if (ctx->pvp_wins[player_idx] < 255U) {
                        ctx->pvp_wins[player_idx]++;
                    }
                    sim_emit_audio(ctx, AUD_CMD_TRIGGER_FANFARE, 2U, 0U, 0U, 0U);
                    if (ctx->pvp_wins[player_idx] >= 3U) {
                        sim_copy_str(pmsg, sizeof(pmsg), "Champion! P");
                        sim_append_u32(pmsg, sizeof(pmsg), (uint32_t)(player_idx + 1U));
                        sim_append_str(pmsg, sizeof(pmsg), " won the match 3 wins! Resetting.");
                        ctx->pvp_wins[0] = 0U; ctx->pvp_wins[1] = 0U;
                        ctx->pvp_wins[2] = 0U; ctx->pvp_wins[3] = 0U;
                    } else {
                        sim_copy_str(pmsg, sizeof(pmsg), "Arena KO! P");
                        sim_append_u32(pmsg, sizeof(pmsg), (uint32_t)(player_idx + 1U));
                        sim_append_str(pmsg, sizeof(pmsg), " scores! Wins: ");
                        sim_append_u32(pmsg, sizeof(pmsg), ctx->pvp_wins[player_idx]);
                        sim_append_str(pmsg, sizeof(pmsg), "/3");
                    }
                    sim_open_dialogue(ctx, pmsg);
                }
            }
        }
    }
}

static void sim_execute_dig(EngineContext *ctx, uint8_t player_idx) {
    Actor *p = &ctx->players[player_idx];
    const PlayerProfile *prof = &ctx->profiles[player_idx];
    const RomMapTemplate *map = sim_room_map(ctx, p->room_id);
    RoomInstance *room = &ctx->rooms[p->room_id];
    int16_t tx = (int16_t)(p->tile_x + k_dir_dx[p->facing_dir]);
    int16_t ty = (int16_t)(p->tile_y + k_dir_dy[p->facing_dir]);
    uint16_t idx;
    uint16_t tid;
    const TileMaterialDef *def;
    uint8_t slot = 0xFFU;
    uint8_t i;
    uint8_t nrad;

    if (map == NULL || map->cells == NULL) {
        return;
    }
    if (tx < 0 || ty < 0 || tx >= (int16_t)map->width || ty >= (int16_t)map->height) {
        return;
    }
    if (sim_tile_has_prop(map, room, tx, ty, TMAT_CHEST)) {
        sim_open_chest_at(ctx, player_idx, tx, ty);
        return;
    }
    idx = (uint16_t)((uint16_t)ty * (uint16_t)map->width + (uint16_t)tx);
    tid = map->cells[idx].base_tile_id;
    if (tid >= TILE_MAT_COUNT) {
        return;
    }
    def = &g_tile_defs[tid];
    if ((def->prop_flags & TMAT_DIGGABLE) == 0U || room_is_dug(room, idx)) {
        return;
    }

    if (def->hardness_hits == 255U || prof->pickaxe_tier < def->min_pick_tier) {
        sim_burst_particles(ctx, p->room_id, 1U, tx, ty, 4U);
        sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_DIG_UNBREAKABLE,
                       sim_pan_for_player(ctx, player_idx), 190U, 0U);
        return;
    }

    for (i = 0U; i < MAX_DAMAGED_TILES; i++) {
        if (room->damaged[i].hits_taken > 0U && room->damaged[i].tile_idx == idx) {
            slot = i;
            break;
        }
        if (room->damaged[i].hits_taken == 0U && slot == 0xFFU) {
            slot = i;
        }
    }
    if (slot == 0xFFU) {
        slot = 0U;
        room->damaged[slot].tile_idx   = idx;
        room->damaged[slot].hits_taken = 0U;
    } else if (room->damaged[slot].hits_taken == 0U) {
        room->damaged[slot].tile_idx = idx;
    }

    room->damaged[slot].hits_taken = (uint8_t)(room->damaged[slot].hits_taken + 1U);
    nrad = def->noise_radius;
    if (prof->active_soup == 2U) {
        nrad = (uint8_t)((nrad * 13U) / 20U); /* -35% Whisper-Herb Broth */
    }
    sim_apply_noise(ctx, p->room_id, tx, ty, nrad);

    {
        uint8_t sfx = SFX_DIG_EARTH;
        uint8_t pkind = 2U;
        if (tid == TILE_DUNG_SANDSTONE) { sfx = SFX_DIG_SANDSTONE; pkind = 3U; }
        else if (tid == TILE_DUNG_BASALT) { sfx = SFX_DIG_BASALT; pkind = 4U; }
        else if (tid == TILE_DUNG_OBSIDIAN) { sfx = SFX_DIG_BASALT; pkind = 5U; }
        sim_burst_particles(ctx, p->room_id, pkind, tx, ty, 6U);
        sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, sfx,
                       sim_pan_for_player(ctx, player_idx), 200U, 0U);
    }

    if (room->damaged[slot].hits_taken >= def->hardness_hits) {
        uint16_t gems = sim_scale_gem_by_floor(def->gem_drop_base, 1U);
        bool is_hard_rock = (tid == TILE_DUNG_BASALT || tid == TILE_DUNG_OBSIDIAN);
        bool is_dig_rock = (tid == TILE_DUNG_EARTH || tid == TILE_DUNG_SANDSTONE || is_hard_rock);
        uint32_t dh = sim_hash_u32((ctx->day_number * 2654435761U) ^ ((uint32_t)idx * 2246822519U));
        bool buried_cache = is_dig_rock &&
            (is_hard_rock ? ((dh % 4U) == 0U) : ((dh % 7U) == 0U));

        room_set_dug(room, idx);
        room->damaged[slot].hits_taken = 0U;
        room->damaged[slot].tile_idx   = 0U;
        p->hitstop_ticks = HITSTOP_TICKS_DEFAULT;
        ctx->av_sync.impact_flash = 80U;
        ctx->viewports[player_idx].shake_ticks = 3U;
        ctx->viewports[player_idx].shake_mag   = 1U;
        ctx->save_dirty = 1U;

        if (buried_cache) {
            bool is_relic = (((dh >> 8) % 3U) == 0U);
            if (is_relic) {
                uint16_t relic_val = sim_scale_gem_by_floor(
                    (uint16_t)(45U + ((dh >> 12) % 36U)), 1U);
                sim_spawn_loot(ctx, p->room_id, p->elevation_z, 1U, tx, ty, relic_val);
                sim_burst_particles(ctx, p->room_id, 6U, tx, ty, 10U);
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP,
                               sim_pan_for_player(ctx, player_idx), 230U, 0U);
                sim_open_dialogue(ctx, "Uncovered a buried relic cache!");
            } else {
                uint16_t bonus_gems = (uint16_t)(gems + sim_scale_gem_by_floor(
                    (uint16_t)(18U + ((dh >> 12) % 21U)), 1U));
                sim_spawn_loot(ctx, p->room_id, p->elevation_z, 0U, tx, ty, bonus_gems);
                sim_burst_particles(ctx, p->room_id, 6U, tx, ty, 8U);
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP,
                               sim_pan_for_player(ctx, player_idx), 215U, 0U);
            }
        } else {
            if (gems == 0U) {
                gems = 3U;
            }
            sim_spawn_loot(ctx, p->room_id, p->elevation_z, 0U, tx, ty, gems);
        }
        sim_apply_noise(ctx, p->room_id, tx, ty, (uint8_t)(nrad + 2U));
    }
}

static const BridgeSpan *sim_find_bridge_at(const RomMapTemplate *map, int16_t x, int16_t y) {
    uint8_t i;
    if (map == NULL || map->bridges == NULL || map->bridge_count == 0U) {
        return NULL;
    }
    for (i = 0U; i < map->bridge_count; i++) {
        const BridgeSpan *b = &map->bridges[i];
        if (x >= (int16_t)b->x0 && x <= (int16_t)b->x1 &&
            y >= (int16_t)b->y0 && y <= (int16_t)b->y1) {
            return b;
        }
    }
    return NULL;
}

static void sim_try_start_step(EngineContext *ctx, Actor *a, uint8_t dir, bool is_dash) {
    const RomMapTemplate *map = sim_room_map(ctx, a->room_id);
    RoomInstance *room = &ctx->rooms[a->room_id];
    int16_t nx = (int16_t)(a->tile_x + k_dir_dx[dir]);
    int16_t ny = (int16_t)(a->tile_y + k_dir_dy[dir]);
    uint8_t next_z = a->elevation_z;
    uint8_t speed = is_dash ? STEP_SPEED_DASH : STEP_SPEED_WALK;
    uint16_t tid;
    const BridgeSpan *cur_bridge;
    const BridgeSpan *dst_bridge;

    if (dir >= 4U || map == NULL) {
        return;
    }
    a->facing_dir = dir;

    if (nx < 0 || ny < 0 || nx >= (int16_t)map->width || ny >= (int16_t)map->height) {
        return;
    }

    /* Handle bridge deck entry/exit elevation transition cleanly (N/S ramps ONLY — no sideways railing drop!) */
    cur_bridge = sim_find_bridge_at(map, a->tile_x, a->tile_y);
    dst_bridge = sim_find_bridge_at(map, nx, ny);
    if (dst_bridge != NULL && cur_bridge == NULL && a->elevation_z != dst_bridge->upper_z) {
        if (dir == DIR_NORTH || dir == DIR_SOUTH) {
            if (!sim_check_tile_collision(ctx, a->room_id, nx, ny, dst_bridge->upper_z)) {
                next_z = dst_bridge->upper_z;
            }
        }
    } else if (cur_bridge != NULL && dst_bridge == NULL && a->elevation_z == cur_bridge->upper_z) {
        if (dir == DIR_EAST || dir == DIR_WEST) {
            return; /* Block walking sideways through the bridge railing! */
        }
        if (!sim_check_tile_collision(ctx, a->room_id, nx, ny, cur_bridge->lower_z)) {
            next_z = cur_bridge->lower_z;
        }
    }

    if (sim_check_tile_collision(ctx, a->room_id, nx, ny, next_z)) {
        return;
    }
    if (sim_tile_blocked_by_actor(ctx, a, a->room_id, nx, ny, next_z)) {
        return;
    }

    /* Handle two-way stairs elevation change cleanly on step launch */
    tid = sim_effective_tile_id(map, room, nx, ny);
    if (tid < TILE_MAT_COUNT) {
        const TileMaterialDef *def = &g_tile_defs[tid];
        uint16_t idx = (uint16_t)((uint16_t)ny * (uint16_t)map->width + (uint16_t)nx);
        uint8_t tile_z = (uint8_t)(map->cells[idx].flags & TILE_FLAG_ELEV_MASK);

        if ((def->prop_flags & TMAT_STAIRS_UP) != 0U && tile_z < 3U) {
            if (a->elevation_z == tile_z &&
                (def->stair_dir == DIR_NONE || def->stair_dir == dir)) {
                next_z = (uint8_t)(tile_z + 1U);
                speed  = STEP_SPEED_STAIRS;
            } else if (a->elevation_z == (uint8_t)(tile_z + 1U) &&
                       (def->stair_dir == DIR_NONE || def->stair_dir == sim_opposite_dir(dir))) {
                next_z = tile_z;
                speed  = STEP_SPEED_STAIRS;
            }
        } else if ((def->prop_flags & TMAT_STAIRS_DOWN) != 0U && tile_z > 0U) {
            if (a->elevation_z == tile_z &&
                (def->stair_dir == DIR_NONE || def->stair_dir == dir)) {
                next_z = (uint8_t)(tile_z - 1U);
                speed  = STEP_SPEED_STAIRS;
            } else if (a->elevation_z == (uint8_t)(tile_z - 1U) &&
                       (def->stair_dir == DIR_NONE || def->stair_dir == sim_opposite_dir(dir))) {
                next_z = tile_z;
                speed  = STEP_SPEED_STAIRS;
            }
        }
    }

    /* Immediate destination reservation */
    a->prev_tile_x   = a->tile_x;
    a->prev_tile_y   = a->tile_y;
    a->tile_x        = nx;
    a->tile_y        = ny;
    a->elevation_z   = next_z;
    a->step_progress = STEP_MAX;
    a->step_speed    = speed;
    a->state         = is_dash ? STATE_DASH : STATE_WALK;

    if (a->kind == ACTOR_PLAYER) {
        a->actor_flags = (uint8_t)(a->actor_flags & ~AFLAG_HIDDEN);
        if (is_dash) {
            uint8_t cd = 14U;
            if (ctx->profiles[a->owner_id].active_soup == 4U) {
                cd = (uint8_t)(cd - 6U); /* Swift-Ginger Tea */
            }
            a->dash_cooldown = cd;
            sim_burst_particles(ctx, a->room_id, 0U, a->prev_tile_x, a->prev_tile_y, 3U);
            sim_apply_noise(ctx, a->room_id, nx, ny, 3U);
        }
        sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_FOOTSTEP,
                       sim_pan_for_player(ctx, a->owner_id), is_dash ? 180U : 90U, 0U);
    }
}

static void sim_check_player_portal(EngineContext *ctx, uint8_t player_idx) {
    Actor *p = &ctx->players[player_idx];
    const RomMapTemplate *map = sim_room_map(ctx, p->room_id);
    const RoomInstance *room;
    uint8_t i;
    if (map == NULL || map->portals == NULL) {
        return;
    }
    for (i = 0U; i < map->portal_count; i++) {
        const MapPortal *pt = &map->portals[i];
        if ((int16_t)pt->src_x == p->tile_x && (int16_t)pt->src_y == p->tile_y) {
            sim_enter_room(ctx, player_idx, pt->dst_room_id,
                           (int16_t)pt->dst_x, (int16_t)pt->dst_y,
                           pt->dst_z, pt->dst_dir, pt->is_major_zone != 0U);
            return;
        }
    }
    /* Support 2-tile-wide TILE_DOOR_DUNGEON_EXIT gates if only one half is registered */
    room = &ctx->rooms[p->room_id];
    if (sim_effective_tile_id(map, room, p->tile_x, p->tile_y) == TILE_DOOR_DUNGEON_EXIT) {
        for (i = 0U; i < map->portal_count; i++) {
            const MapPortal *pt = &map->portals[i];
            int16_t dx = (int16_t)((int16_t)pt->src_x - p->tile_x);
            if ((int16_t)pt->src_y == p->tile_y && (dx == -1 || dx == 1) &&
                sim_effective_tile_id(map, room, (int16_t)pt->src_x, (int16_t)pt->src_y) == TILE_DOOR_DUNGEON_EXIT) {
                sim_enter_room(ctx, player_idx, pt->dst_room_id,
                               (int16_t)pt->dst_x, (int16_t)pt->dst_y,
                               pt->dst_z, pt->dst_dir, pt->is_major_zone != 0U);
                return;
            }
        }
    }
}

static void sim_update_player(EngineContext *ctx, uint8_t idx) {
    Actor *p = &ctx->players[idx];
    PlayerInputState *in = &ctx->inputs[idx];
    PlayerProfile *prof = &ctx->profiles[idx];
    uint8_t held_dir;

    if ((p->actor_flags & AFLAG_ACTIVE) == 0U) {
        return;
    }

    if (p->invuln_ticks > 0U)    { p->invuln_ticks--; }
    if (p->hit_flash_ticks > 0U) { p->hit_flash_ticks--; }
    if (p->dash_cooldown > 0U)   { p->dash_cooldown--; }
    if (p->noise_cooldown > 0U)  { p->noise_cooldown--; }

    if (p->hitstop_ticks > 0U) {
        p->hitstop_ticks--;
        return;
    }

    p->anim_ticks++;

    /* Automatic passive health regeneration (+2 HP = 1 full heart; faster in Barrel & upgraded Bed!) */
    if (p->hp > 0U && p->hp < p->max_hp &&
        p->state != STATE_DOWNED && p->state != STATE_FAINTED) {
        uint32_t regen_period = ((p->actor_flags & AFLAG_HIDDEN) != 0U) ? 180U :
                                ((p->room_id == ROOM_ID_DUNGEON_F1) ? 540U : 300U);
        uint32_t bed_bonus = (uint32_t)ctx->house_bed_tier * 45U;
        if (regen_period > bed_bonus + 120U) {
            regen_period -= bed_bonus;
        } else if (regen_period > 120U) {
            regen_period = 120U;
        }
        if ((p->anim_ticks % regen_period) == 0U) {
            uint8_t next_hp = (uint8_t)(p->hp + 2U);
            p->hp = (next_hp > p->max_hp) ? p->max_hp : next_hp;
        }
    }

    /* Downed state handling */
    if (p->state == STATE_DOWNED) {
        if (p->state_timer > 0U) {
            p->state_timer--;
            if (p->state_timer == 0U) {
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_FORFEIT_READY,
                               sim_pan_for_player(ctx, idx), 220U, 0U);
            }
        } else if (input_is_held(in, BTN_B)) {
            /* Forfeit: drop unbanked loot & wake safely in village */
            if (prof->gems_unbanked > 0U) {
                sim_spawn_loot(ctx, p->room_id, p->elevation_z, 3U,
                               p->tile_x, p->tile_y, prof->gems_unbanked);
                prof->gems_unbanked = 0U;
            }
            p->hp = p->max_hp;
            p->state = STATE_IDLE;
            {
                const RomMapTemplate *vmap = sim_room_map(ctx, ROOM_ID_VILLAGE);
                sim_enter_room(ctx, idx, ROOM_ID_VILLAGE,
                               (int16_t)(vmap != NULL ? vmap->spawn_x : 8U),
                               (int16_t)(vmap != NULL ? vmap->spawn_y : 8U),
                               0U, DIR_SOUTH, true);
            }
            sim_open_dialogue(ctx, "You awaken safely in the village.");
        }
        return;
    }

    /* Advance active step interpolation */
    if (p->step_progress > 0U) {
        if (p->state == STATE_WALK || p->state == STATE_DASH || p->state == STATE_DODGE) {
            uint8_t anim_step = (p->state == STATE_DASH || p->state == STATE_DODGE) ? 12U : 8U;
            p->anim_phase = (uint8_t)(p->anim_phase + anim_step);
        }
        held_dir = sim_held_dir_from_input(in);
        if (held_dir < 4U && p->step_progress <= (uint8_t)(p->step_speed * INPUT_BUFFER_TICKS)) {
            p->buffered_dir = held_dir; /* 4-frame input buffer */
        }
        if (p->step_progress <= p->step_speed) {
            p->step_progress = 0U;
            sim_check_player_portal(ctx, idx);
            if (p->state == STATE_WALK || p->state == STATE_DASH || p->state == STATE_DODGE) {
                p->state = STATE_IDLE;
            }
        } else {
            p->step_progress = (uint8_t)(p->step_progress - p->step_speed);
        }
        if (p->step_progress > 0U) {
            return;
        }
    }

    /* Active action states: Combo, Dig, Dodge, Drink Soup */
    if (p->state == STATE_COMBO_1 || p->state == STATE_COMBO_2 || p->state == STATE_COMBO_3) {
        uint8_t step = sim_combo_step(p);
        uint16_t dur = (step == 1U) ? COMBO_1_TICKS :
                       ((step == 2U) ? COMBO_2_TICKS : COMBO_3_TICKS);
        if (p->state_timer > 0U) {
            p->state_timer--;
        }
        p->anim_phase = (uint8_t)(((uint32_t)(dur - p->state_timer) * 255U) / dur);

        if (input_just_pressed(in, BTN_A) && step < 3U && p->anim_phase >= 110U) {
            sim_set_combo(p, step, (uint8_t)(step + 1U));
        }
        if (p->anim_phase >= COMBO_ACTIVE_PHASE_START &&
            p->anim_phase <= COMBO_ACTIVE_PHASE_END &&
            (p->actor_flags & AFLAG_ACTION_FIRED) == 0U) {
            p->actor_flags |= AFLAG_ACTION_FIRED;
            sim_try_sword_hit_enemies(ctx, idx, step);
        }
        if (p->state_timer == 0U) {
            uint8_t queued = sim_combo_queued(p);
            p->actor_flags = (uint8_t)(p->actor_flags & ~AFLAG_ACTION_FIRED);
            if (queued >= 2U && queued <= 3U) {
                uint16_t ndur = (queued == 2U) ? COMBO_2_TICKS : COMBO_3_TICKS;
                p->state       = (uint8_t)(STATE_COMBO_1 + (queued - 1U));
                p->state_timer = ndur;
                p->anim_phase  = 0U;
                sim_set_combo(p, queued, 0U);
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX,
                               (queued == 2U) ? SFX_SWORD_2 : SFX_SWORD_3,
                               sim_pan_for_player(ctx, idx), 210U, 0U);
            } else {
                p->state = STATE_IDLE;
                sim_set_combo(p, 0U, 0U);
            }
        }
        return;
    }

    if (p->state == STATE_DIG) {
        uint16_t dur = DIG_TICKS;
        if (prof->pickaxe_tier > 1U) {
            uint16_t red = (uint16_t)((prof->pickaxe_tier - 1U) * 2U);
            dur = (dur > red + 8U) ? (uint16_t)(dur - red) : 8U;
        }
        if (prof->active_soup == 1U && dur > 8U) {
            dur = (uint16_t)((dur * 3U) / 4U); /* +25% Spiced Root Soup */
        }
        if (p->state_timer > 0U) {
            p->state_timer--;
        }
        p->anim_phase = (uint8_t)(((uint32_t)(dur - p->state_timer) * 255U) / dur);
        if (p->anim_phase >= 96U && (p->actor_flags & AFLAG_ACTION_FIRED) == 0U) {
            p->actor_flags |= AFLAG_ACTION_FIRED;
            sim_execute_dig(ctx, idx);
        }
        if (p->state_timer == 0U) {
            p->actor_flags = (uint8_t)(p->actor_flags & ~AFLAG_ACTION_FIRED);
            p->state = STATE_IDLE;
        }
        return;
    }

    if (p->state == STATE_DRINK_SOUP) {
        if (p->state_timer > 0U) {
            p->state_timer--;
        }
        if (p->state_timer == 0U) {
            p->state = STATE_IDLE;
        }
        return;
    }

    /* Check revive adjacent downed teammate when holding A */
    if (input_is_held(in, BTN_A)) {
        uint8_t t;
        for (t = 0U; t < ctx->local_players; t++) {
            Actor *ally = &ctx->players[t];
            if (t == idx || (ally->actor_flags & AFLAG_ACTIVE) == 0U ||
                ally->room_id != p->room_id || ally->state != STATE_DOWNED) {
                continue;
            }
            if (sim_manhattan(p->tile_x, p->tile_y, ally->tile_x, ally->tile_y) <= 1U) {
                p->state = STATE_REVIVING;
                ally->revive_progress++;
                if (ally->revive_progress >= REVIVE_CHANNEL_TICKS) {
                    ally->state           = STATE_IDLE;
                    ally->hp              = 6U; /* 3 Hearts */
                    ally->invuln_ticks    = POST_HIT_IFRAMES_TICKS;
                    ally->revive_progress = 0U;
                    p->state              = STATE_IDLE;
                    sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_REVIVE_COMPLETE,
                                   sim_pan_for_player(ctx, t), 240U, 0U);
                    sim_burst_particles(ctx, ally->room_id, 6U, ally->tile_x, ally->tile_y, 8U);
                }
                return;
            }
        }
    }
    if (p->state == STATE_REVIVING) {
        p->state = STATE_IDLE;
    }

    /* A button: Sword Combo 1 immediately if enemy in front, else Interact OR Sword Combo 1 */
    if (input_just_pressed(in, BTN_A)) {
        if (sim_enemy_in_front_arc(ctx, p) || !sim_try_interact_tile_or_npc(ctx, idx)) {
            p->state       = STATE_COMBO_1;
            p->state_timer = COMBO_1_TICKS;
            p->anim_phase  = 0U;
            p->actor_flags = (uint8_t)(p->actor_flags & ~AFLAG_ACTION_FIRED);
            sim_set_combo(p, 1U, 0U);
            sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_SWORD_1,
                           sim_pan_for_player(ctx, idx), 210U, 0U);
        }
        return;
    }

    /* B button: Gym Dodge Roll OR Pickaxe Dig */
    if (input_just_pressed(in, BTN_B)) {
        if (p->room_id == ROOM_ID_GYM) {
            if (p->dash_cooldown == 0U) {
                uint8_t rdir = sim_held_dir_from_input(in);
                if (rdir >= 4U) {
                    rdir = p->facing_dir;
                }
                sim_try_start_step(ctx, p, rdir, true);
                p->state         = STATE_DODGE;
                p->invuln_ticks  = DODGE_IFRAMES_TICKS;
                p->dash_cooldown = DODGE_COOLDOWN_TICKS;
            }
        } else {
            uint16_t dur = DIG_TICKS;
            if (prof->pickaxe_tier > 1U) {
                uint16_t red = (uint16_t)((prof->pickaxe_tier - 1U) * 2U);
                dur = (dur > red + 8U) ? (uint16_t)(dur - red) : 8U;
            }
            if (prof->active_soup == 1U && dur > 8U) {
                dur = (uint16_t)((dur * 3U) / 4U);
            }
            p->state       = STATE_DIG;
            p->state_timer = dur;
            p->anim_phase  = 0U;
            p->actor_flags = (uint8_t)(p->actor_flags & ~AFLAG_ACTION_FIRED);
        }
        return;
    }

    /* Dedicated BTN_DASH: crisp 1-tile Dash (Village & Dungeon) or Dodge Roll (Gym) */
    if ((input_is_held(in, BTN_DASH) || input_just_pressed(in, BTN_DASH)) && p->dash_cooldown == 0U) {
        uint8_t ddir = sim_held_dir_from_input(in);
        if (ddir >= 4U && input_just_pressed(in, BTN_DASH)) {
            ddir = p->facing_dir;
        }
        if (ddir < 4U) {
            in->triggered_dash_dir = DIR_NONE;
            p->buffered_dir        = DIR_NONE;
            p->tap_turn_ticks      = 0U;
            sim_try_start_step(ctx, p, ddir, true);
            if (p->step_progress > 0U) {
                if (p->room_id == ROOM_ID_GYM) {
                    p->state         = STATE_DODGE;
                    p->invuln_ticks  = DODGE_IFRAMES_TICKS;
                    p->dash_cooldown = DODGE_COOLDOWN_TICKS;
                }
                return;
            }
        }
    }

    /* Double-tap dungeon dash */
    if (in->triggered_dash_dir < 4U && p->dash_cooldown == 0U && p->room_id != ROOM_ID_GYM) {
        uint8_t ddir = in->triggered_dash_dir;
        in->triggered_dash_dir = DIR_NONE;
        p->buffered_dir = DIR_NONE;
        sim_try_start_step(ctx, p, ddir, true);
        if (p->step_progress > 0U) {
            return;
        }
    }

    /* Consume 4-frame buffered dir immediately on arrival */
    if (p->buffered_dir < 4U) {
        uint8_t bdir = p->buffered_dir;
        p->buffered_dir = DIR_NONE;
        sim_try_start_step(ctx, p, bdir, false);
        if (p->state == STATE_IDLE) {
            p->anim_phase = 0U;
        }
        return;
    }

    /* Standard directional movement with tap-to-turn (< 3 ticks) */
    held_dir = sim_held_dir_from_input(in);
    if (held_dir < 4U) {
        if (held_dir != p->facing_dir) {
            p->facing_dir     = held_dir;
            p->tap_turn_ticks = 1U;
            p->anim_phase     = 0U;
            return;
        }
        if (p->tap_turn_ticks > 0U && p->tap_turn_ticks < TAP_TO_TURN_TICKS) {
            p->tap_turn_ticks++;
            p->anim_phase = 0U;
            return;
        }
        p->tap_turn_ticks = 0U;
        sim_try_start_step(ctx, p, held_dir, false);
        if (p->state == STATE_IDLE) {
            p->anim_phase = 0U;
        }
    } else {
        p->tap_turn_ticks = 0U;
        p->anim_phase     = 0U;
    }
}

static uint8_t sim_enemy_anim_rate(const Actor *e, bool is_moving) {
    if (e->kind == ACTOR_STALKER) {
        uint8_t st = sim_ai_state(e);
        if (st == AI_STUNNED) { return 0U; }
        if (!is_moving)       { return 1U; } /* slow ominous breathing */
        if (st == AI_HUNT)    { return 7U; }
        if (st == AI_INVESTIGATE) { return 5U; }
        return 4U; /* patrol */
    }
    if (e->kind == ACTOR_BOSS) {
        if (e->state == STATE_DASH) { return 8U; }
        return is_moving ? 4U : 2U;
    }
    /* Minor dungeon mobs: distinct idle breathing vs walking vs fleeing/lunging */
    {
        uint8_t sub = sim_ai_subtype(e);
        if (sub == MOB_SLIME) {
            return is_moving ? 6U : 2U;
        }
        if (sub == MOB_SCARAB) {
            if (!is_moving) { return 2U; }
            return (e->noise_cooldown > 0U) ? 9U : 7U;
        }
        if (sub == MOB_BAT) {
            return is_moving ? 8U : 4U;
        }
        /* MOB_BONE_GUARD */
        if (e->state == STATE_DASH)              { return 8U; }
        if ((e->actor_flags & AFLAG_ENRAGED) != 0U) { return 3U; } /* lunge telegraph */
        return is_moving ? 4U : 2U;
    }
}

static bool sim_mob_can_enter(
    const EngineContext *ctx,
    const Actor *e,
    const RomMapTemplate *map,
    const RoomInstance *room,
    uint8_t dir,
    bool is_bat
) {
    int16_t nx;
    int16_t ny;
    if (dir >= 4U || map == NULL) {
        return false;
    }
    nx = (int16_t)(e->tile_x + k_dir_dx[dir]);
    ny = (int16_t)(e->tile_y + k_dir_dy[dir]);
    if (nx < 0 || ny < 0 || nx >= (int16_t)map->width || ny >= (int16_t)map->height) {
        return false;
    }
    if (is_bat) {
        return !sim_tile_has_prop(map, room, nx, ny, TMAT_WALL_TALL);
    }
    if (sim_check_tile_collision(ctx, e->room_id, nx, ny, e->elevation_z)) {
        return false;
    }
    return !sim_tile_blocked_by_actor(ctx, e, e->room_id, nx, ny, e->elevation_z);
}

static uint8_t sim_pick_walkable_dir(
    const EngineContext *ctx,
    const Actor *e,
    const RomMapTemplate *map,
    const RoomInstance *room,
    uint8_t preferred_dir,
    uint8_t turn_bias,
    bool is_bat
) {
    uint8_t left  = (uint8_t)((preferred_dir + 3U) & 3U);
    uint8_t right = (uint8_t)((preferred_dir + 1U) & 3U);
    uint8_t back  = sim_opposite_dir(preferred_dir);
    uint8_t order[4];
    uint8_t k;

    order[0] = preferred_dir;
    if ((turn_bias & 1U) == 0U) {
        order[1] = left;
        order[2] = right;
    } else {
        order[1] = right;
        order[2] = left;
    }
    order[3] = back;

    for (k = 0U; k < 4U; k++) {
        if (sim_mob_can_enter(ctx, e, map, room, order[k], is_bat)) {
            return order[k];
        }
    }
    return DIR_NONE;
}

static void sim_update_enemies(EngineContext *ctx) {
    uint8_t i;
    uint8_t target_tension = 0U;

    /* Scratch arena holds sequential BFS flow-field buffer (12 KB <= 16 KB) */
    size_t base_scratch = ctx->scratch_arena.offset;
    uint8_t  *dist_map  = (uint8_t *)arena_alloc(&ctx->scratch_arena, MAX_MAP_CELLS, 4U);
    uint16_t *bfs_queue = (uint16_t *)arena_alloc(&ctx->scratch_arena,
                                                  (size_t)MAX_MAP_CELLS * sizeof(uint16_t), 4U);

    for (i = 0U; i < MAX_ENEMIES; i++) {
        Actor *e = &ctx->enemies[i];
        const RomMapTemplate *map;
        RoomInstance *room;

        if ((e->actor_flags & AFLAG_ACTIVE) == 0U) {
            continue;
        }
        if (e->hit_flash_ticks > 0U) { e->hit_flash_ticks--; }
        if (e->hitstop_ticks > 0U) {
            e->hitstop_ticks--;
            continue;
        }
        e->anim_ticks++;
        if (e->dash_cooldown > 0U) { e->dash_cooldown--; }
        if (e->noise_cooldown > 0U) {
            e->noise_cooldown--;
            if (e->noise_cooldown == 0U && e->kind == ACTOR_MOB) {
                uint8_t msub = sim_ai_subtype(e);
                if (msub == MOB_BONE_GUARD) {
                    e->actor_flags |= AFLAG_SHIELD; /* Raise shield again after recovery */
                } else if (msub == MOB_SCARAB) {
                    e->actor_flags = (uint8_t)(e->actor_flags & ~AFLAG_ALERT);
                }
            }
        }

        map  = sim_room_map(ctx, e->room_id);
        room = &ctx->rooms[e->room_id];
        if (map == NULL) {
            continue;
        }

        if (e->step_progress > 0U) {
            uint8_t rate = sim_enemy_anim_rate(e, true);
            e->anim_phase = (uint8_t)(e->anim_phase + rate);
            if (e->step_progress <= e->step_speed) {
                e->step_progress = 0U;
                if (e->state == STATE_WALK || e->state == STATE_DASH) {
                    e->state = STATE_IDLE;
                }
            } else {
                e->step_progress = (uint8_t)(e->step_progress - e->step_speed);
            }
        } else {
            uint8_t idle_rate = sim_enemy_anim_rate(e, false);
            e->anim_phase = (uint8_t)(e->anim_phase + idle_rate);
        }

        /* Skip AI and BFS work for rooms with zero active players */
        {
            uint8_t p_idx;
            bool room_occupied = false;
            for (p_idx = 0U; p_idx < ctx->local_players; p_idx++) {
                const Actor *pl = &ctx->players[p_idx];
                if ((pl->actor_flags & AFLAG_ACTIVE) != 0U && pl->room_id == e->room_id) {
                    room_occupied = true;
                    break;
                }
            }
            if (!room_occupied) {
                continue;
            }
        }

        /* INDEPENDENT DUNGEON NPC MINER: wanders & digs walls (NO gems, NO chests, NO combat!) */
        if (e->kind == ACTOR_MINER) {
            if (e->step_progress == 0U && (ctx->sim_tick_count % 28U) == ((uint32_t)i * 7U % 28U)) {
                uint8_t d;
                bool dug = false;
                for (d = 0U; d < 4U; d++) {
                    int16_t dx_t = (int16_t)(e->tile_x + k_dir_dx[d]);
                    int16_t dy_t = (int16_t)(e->tile_y + k_dir_dy[d]);
                    if (sim_tile_has_prop(map, room, dx_t, dy_t, TMAT_DIGGABLE) &&
                        !sim_tile_has_prop(map, room, dx_t, dy_t, TMAT_CHEST)) {
                        uint16_t tidx = (uint16_t)((uint16_t)dy_t * (uint16_t)map->width + (uint16_t)dx_t);
                        e->facing_dir = d;
                        room_set_dug(room, tidx);
                        sim_burst_particles(ctx, e->room_id, 2U, dx_t, dy_t, 3U);
                        dug = true;
                        break;
                    }
                }
                if (!dug) {
                    uint8_t md = (uint8_t)(sim_hash_u32(ctx->sim_tick_count + (uint32_t)i * 19U) & 3U);
                    sim_try_start_step(ctx, e, md, false);
                }
            }
            continue;
        }

        /* Damage any living unhidden player on same tile/elevation */
        {
            uint8_t p_idx;
            for (p_idx = 0U; p_idx < ctx->local_players; p_idx++) {
                Actor *pl = &ctx->players[p_idx];
                if ((pl->actor_flags & AFLAG_ACTIVE) == 0U ||
                    (pl->actor_flags & AFLAG_HIDDEN) != 0U ||
                    pl->state == STATE_DOWNED ||
                    pl->room_id != e->room_id || pl->elevation_z != e->elevation_z) {
                    continue;
                }
                if (pl->tile_x == e->tile_x && pl->tile_y == e->tile_y) {
                    uint8_t dmg = 1U; /* Half-heart minor mob damage */
                    bool is_stalker = (e->kind == ACTOR_STALKER);
                    if (is_stalker) {
                        dmg = 4U; /* 2 Hearts Stalker hit (3 hits to down at 6 hearts) */
                    } else if (e->kind == ACTOR_BOSS) {
                        dmg = 2U; /* 1 Heart Gym Boss hit */
                    } else if (sim_ai_subtype(e) == MOB_BONE_GUARD) {
                        dmg = 2U; /* 1 Heart Bone Guard hit */
                    }
                    sim_damage_player(ctx, p_idx, dmg, e->prev_tile_x, e->prev_tile_y, is_stalker);
                }
            }
        }

        if (e->step_progress > 0U) {
            continue;
        }

        /* STALKER AI (Hunter / Trapper / Lurker) */
        if (e->kind == ACTOR_STALKER) {
            uint8_t sub = sim_ai_subtype(e);
            uint8_t st  = sim_ai_state(e);
            uint8_t best_p = 0xFFU;
            uint16_t best_d = 0xFFFFU;
            uint8_t p_idx;
            bool sees_player = false;
            uint8_t los_range = (sub == STALKER_LURKER) ? 5U : 7U;

            if (st == AI_STUNNED) {
                if (e->state_timer > 0U) {
                    e->state_timer--;
                } else {
                    sim_set_ai_state(e, AI_PATROL);
                }
                continue;
            }

            /* Find closest living unhidden player in LOS */
            for (p_idx = 0U; p_idx < ctx->local_players; p_idx++) {
                Actor *pl = &ctx->players[p_idx];
                uint16_t d;
                if ((pl->actor_flags & AFLAG_ACTIVE) == 0U ||
                    (pl->actor_flags & AFLAG_HIDDEN) != 0U ||
                    pl->state == STATE_DOWNED ||
                    pl->room_id != e->room_id || pl->elevation_z != e->elevation_z) {
                    continue;
                }
                d = sim_manhattan(e->tile_x, e->tile_y, pl->tile_x, pl->tile_y);
                if (d < best_d) {
                    best_d = d;
                    best_p = p_idx;
                }
                if (d <= (uint16_t)los_range &&
                    room_check_los(map, room, g_tile_defs, e->tile_x, e->tile_y,
                                   pl->tile_x, pl->tile_y, e->elevation_z, los_range)) {
                    sees_player = true;
                    best_p = p_idx;
                    best_d = d;
                }
            }

            /* Tension telemetry for continuous audio layering */
            if (best_p != 0xFFU) {
                uint8_t t = 0U;
                if (st == AI_HUNT || sees_player) {
                    t = (best_d <= 4U) ? 255U : (uint8_t)(220U - (best_d > 12U ? 40U : best_d * 3U));
                } else if (st == AI_INVESTIGATE) {
                    t = (best_d <= 6U) ? 145U : 95U;
                } else if (best_d <= 10U) {
                    t = (uint8_t)(80U - best_d * 6U);
                }
                if (t > target_tension) {
                    target_tension = t;
                }
            }

            if (sees_player && best_p != 0xFFU) {
                Actor *pl = &ctx->players[best_p];
                if (st != AI_HUNT) {
                    sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_STALKER_ALERT,
                                   sim_pan_for_player(ctx, best_p), 230U, 0U);
                }
                sim_set_ai_state(e, AI_HUNT);
                e->owner_id    = best_p;
                e->state_timer = 360U; /* 6.0 s LOS memory */
                if (sub == STALKER_TRAPPER) {
                    /* Mandatory 4-tile ahead flanking offset */
                    int16_t gx = (int16_t)(pl->tile_x + k_dir_dx[pl->facing_dir] * 4);
                    int16_t gy = (int16_t)(pl->tile_y + k_dir_dy[pl->facing_dir] * 4);
                    sim_find_nearest_walkable(ctx, e->room_id, gx, gy, e->elevation_z,
                                              &e->target_x, &e->target_y);
                } else {
                    e->target_x = pl->tile_x;
                    e->target_y = pl->tile_y;
                }
                st = AI_HUNT;
            } else if (st == AI_HUNT) {
                if (e->state_timer > 0U) {
                    e->state_timer--;
                } else {
                    sim_set_ai_state(e, AI_INVESTIGATE);
                    e->state_timer = 90U;
                    st = AI_INVESTIGATE;
                }
            }

            /* Respond to active noise pulse */
            if (st != AI_HUNT && ctx->noise_timer > 0U && ctx->noise_room_id == e->room_id) {
                uint16_t nd = sim_manhattan(e->tile_x, e->tile_y, ctx->noise_x, ctx->noise_y);
                if (nd <= (uint16_t)(ctx->noise_radius + (sub == STALKER_HUNTER ? 3U : 0U))) {
                    sim_set_ai_state(e, AI_INVESTIGATE);
                    e->target_x    = ctx->noise_x;
                    e->target_y    = ctx->noise_y;
                    e->state_timer = 90U;
                    st = AI_INVESTIGATE;
                }
            }

            /* Pick speed & next step via sequential BFS flow-field */
            {
                uint8_t speed = STEP_SPEED_PATROL;
                uint8_t dir = DIR_NONE;
                if (st == AI_HUNT)        { speed = STEP_SPEED_HUNT; }
                else if (st == AI_INVESTIGATE) { speed = STEP_SPEED_INVESTIGATE; }

                if (st == AI_INVESTIGATE && e->tile_x == e->target_x && e->tile_y == e->target_y) {
                    e->facing_dir = (uint8_t)((e->facing_dir + 1U) & 3U);
                    if (e->state_timer > 0U) {
                        e->state_timer--;
                    } else {
                        sim_set_ai_state(e, AI_PATROL);
                    }
                    continue;
                }

                if (st == AI_PATROL && (e->tile_x == e->target_x && e->tile_y == e->target_y)) {
                    if (e->state_timer > 0U) {
                        e->state_timer--;
                        continue;
                    }
                    uint32_t h = sim_hash_u32(ctx->sim_tick_count + (uint32_t)i * 97U);
                    int16_t rx = (int16_t)((uint32_t)e->tile_x + (h % 9U) - 4U);
                    int16_t ry = (int16_t)((uint32_t)e->tile_y + ((h >> 4) % 9U) - 4U);
                    sim_find_nearest_walkable(ctx, e->room_id, rx, ry, e->elevation_z,
                                              &e->target_x, &e->target_y);
                    e->state_timer = 18U; /* brief ominous pause at patrol waypoint */
                    continue;
                }

                if (dist_map != NULL && bfs_queue != NULL &&
                    room_rebuild_flow_field(map, room, g_tile_defs,
                                            e->target_x, e->target_y, e->elevation_z,
                                            dist_map, bfs_queue, (uint16_t)MAX_MAP_CELLS)) {
                    dir = room_flow_next_dir(map, room, dist_map, e->tile_x, e->tile_y);
                }
                if (dir >= 4U) {
                    dir = sim_dir_toward(e->tile_x, e->tile_y, e->target_x, e->target_y);
                }
                sim_try_start_step(ctx, e, dir, false);
                if (e->step_progress > 0U) {
                    e->step_speed = speed;
                }
            }
            continue;
        }

        /* GYM BOSS AI */
        if (e->kind == ACTOR_BOSS) {
            uint8_t best_p = 0xFFU;
            uint16_t best_d = 0xFFFFU;
            uint8_t p_idx;
            for (p_idx = 0U; p_idx < ctx->local_players; p_idx++) {
                Actor *pl = &ctx->players[p_idx];
                if ((pl->actor_flags & AFLAG_ACTIVE) != 0U && pl->room_id == e->room_id) {
                    uint16_t d = sim_manhattan(e->tile_x, e->tile_y, pl->tile_x, pl->tile_y);
                    if (d < best_d) {
                        best_d = d;
                        best_p = p_idx;
                    }
                }
            }
            if (best_p != 0xFFU) {
                Actor *pl = &ctx->players[best_p];
                uint8_t dir = sim_dir_toward(e->tile_x, e->tile_y, pl->tile_x, pl->tile_y);
                bool lunge = (e->state_timer == 0U && best_d <= 4U);
                if (e->state_timer > 0U) {
                    e->state_timer--;
                } else {
                    e->state_timer = 120U;
                }
                sim_try_start_step(ctx, e, dir, lunge);
                if (!lunge) {
                    e->step_speed = (e->hp * 2U <= e->max_hp) ? STEP_SPEED_INVESTIGATE : STEP_SPEED_PATROL;
                }
            }
            continue;
        }

        /* MINOR DUNGEON MOBS */
        {
            uint8_t sub = sim_ai_subtype(e);
            uint8_t best_p = 0xFFU;
            uint16_t best_d = 0xFFFFU;
            uint8_t p_idx;
            uint32_t h = sim_hash_u32(ctx->sim_tick_count + (uint32_t)i * 23U);
            uint8_t turn_bias = (uint8_t)((h >> 2) & 1U);

            for (p_idx = 0U; p_idx < ctx->local_players; p_idx++) {
                Actor *pl = &ctx->players[p_idx];
                if ((pl->actor_flags & AFLAG_ACTIVE) != 0U && pl->state != STATE_DOWNED &&
                    pl->room_id == e->room_id && pl->elevation_z == e->elevation_z) {
                    uint16_t d = sim_manhattan(e->tile_x, e->tile_y, pl->tile_x, pl->tile_y);
                    if (d < best_d) {
                        best_d = d;
                        best_p = p_idx;
                    }
                }
            }

            if (sub == MOB_SLIME) {
                /* Calm wander with pause ticks between hops; hops toward nearby player on same z */
                if (e->state_timer > 0U) {
                    e->state_timer--;
                    continue;
                }
                {
                    uint8_t want_dir;
                    uint8_t dir;
                    bool chasing = (best_p != 0xFFU && best_d <= 5U);
                    if (chasing) {
                        want_dir = sim_dir_toward(e->tile_x, e->tile_y,
                                                  ctx->players[best_p].tile_x,
                                                  ctx->players[best_p].tile_y);
                    } else if ((h & 3U) == 0U) {
                        want_dir = (uint8_t)((h >> 4) & 3U);
                    } else {
                        want_dir = (e->facing_dir < 4U) ? e->facing_dir : DIR_SOUTH;
                    }
                    dir = sim_pick_walkable_dir(ctx, e, map, room, want_dir, turn_bias, false);
                    if (dir < 4U) {
                        sim_try_start_step(ctx, e, dir, false);
                        if (e->step_progress > 0U) {
                            e->step_speed = 12U; /* 20t calm hop */
                            e->state_timer = chasing ? (uint16_t)(12U + (h & 7U))
                                                     : (uint16_t)(26U + (h % 19U));
                        }
                    } else {
                        e->state_timer = 18U;
                    }
                }
            } else if (sub == MOB_SCARAB) {
                /* Fast tunnel skitter along walkable corridors; flees briefly after taking damage */
                bool fleeing = (e->noise_cooldown > 0U);
                uint8_t want_dir = (e->facing_dir < 4U) ? e->facing_dir : (uint8_t)(h & 3U);
                uint8_t dir;
                if (!fleeing && e->state_timer > 0U) {
                    e->state_timer--;
                    continue;
                }
                if (fleeing && best_p != 0xFFU) {
                    uint8_t toward = sim_dir_toward(e->tile_x, e->tile_y,
                                                    ctx->players[best_p].tile_x,
                                                    ctx->players[best_p].tile_y);
                    want_dir = sim_opposite_dir(toward);
                } else if (best_p != 0xFFU && best_d <= 5U) {
                    want_dir = sim_dir_toward(e->tile_x, e->tile_y,
                                              ctx->players[best_p].tile_x,
                                              ctx->players[best_p].tile_y);
                } else if (!sim_mob_can_enter(ctx, e, map, room, want_dir, false) ||
                           (h & 7U) == 0U) {
                    want_dir = (uint8_t)((h >> 4) & 3U);
                }
                dir = sim_pick_walkable_dir(ctx, e, map, room, want_dir, turn_bias, false);
                if (dir < 4U) {
                    sim_try_start_step(ctx, e, dir, false);
                    if (e->step_progress > 0U) {
                        e->step_speed = fleeing ? 24U : 18U; /* 10t flee, ~13t skitter */
                        e->state_timer = fleeing ? 0U : (uint16_t)(6U + (h & 7U));
                    }
                } else {
                    e->state_timer = 10U;
                }
            } else if (sub == MOB_BAT) {
                /* Swoops in short 3-tile bursts ignoring z=0 floor gaps, then pauses cleanly */
                if (e->state_timer > 0U) {
                    e->state_timer--;
                    continue;
                }
                if (e->revive_progress == 0U) {
                    /* Start a fresh 3-tile swoop burst */
                    uint8_t want_dir;
                    uint8_t dir;
                    if (best_p != 0xFFU && best_d <= 5U) {
                        want_dir = sim_dir_toward(e->tile_x, e->tile_y,
                                                  ctx->players[best_p].tile_x,
                                                  ctx->players[best_p].tile_y);
                    } else {
                        want_dir = (uint8_t)(h & 3U);
                    }
                    dir = sim_pick_walkable_dir(ctx, e, map, room, want_dir, turn_bias, true);
                    if (dir >= 4U) {
                        e->state_timer = 24U;
                        continue;
                    }
                    e->facing_dir      = dir;
                    e->revive_progress = 3U; /* 3-tile burst */
                }
                {
                    uint8_t dir = (e->facing_dir < 4U) ? e->facing_dir : DIR_SOUTH;
                    int16_t nx = (int16_t)(e->tile_x + k_dir_dx[dir]);
                    int16_t ny = (int16_t)(e->tile_y + k_dir_dy[dir]);
                    if (nx >= 0 && ny >= 0 && nx < (int16_t)map->width && ny < (int16_t)map->height &&
                        !sim_tile_has_prop(map, room, nx, ny, TMAT_WALL_TALL)) {
                        e->prev_tile_x   = e->tile_x;
                        e->prev_tile_y   = e->tile_y;
                        e->tile_x        = nx;
                        e->tile_y        = ny;
                        e->state         = STATE_WALK;
                        e->step_progress = STEP_MAX;
                        e->step_speed    = 20U; /* 12t swoop */
                        e->revive_progress--;
                        if (e->revive_progress == 0U) {
                            e->state_timer = 36U; /* 0.6 s pause between swoops */
                        }
                    } else {
                        /* Blocked by tall wall or map edge: end burst and pause */
                        e->revive_progress = 0U;
                        e->state_timer     = 28U;
                    }
                }
            } else {
                /* MOB_BONE_GUARD: patrols vaults, faces target, telegraphs & lunges cleanly */
                if ((e->actor_flags & AFLAG_ENRAGED) != 0U) {
                    /* Active lunge telegraph countdown */
                    if (e->state_timer > 0U) {
                        e->state_timer--;
                        continue;
                    }
                    e->actor_flags = (uint8_t)(e->actor_flags & ~AFLAG_ENRAGED);
                    {
                        uint8_t ldir = (e->facing_dir < 4U) ? e->facing_dir : DIR_SOUTH;
                        if (sim_mob_can_enter(ctx, e, map, room, ldir, false)) {
                            sim_try_start_step(ctx, e, ldir, true);
                            if (e->step_progress > 0U) {
                                e->step_speed = 30U; /* crisp 8t lunge */
                                e->state      = STATE_DASH;
                                sim_burst_particles(ctx, e->room_id, 0U,
                                                    e->prev_tile_x, e->prev_tile_y, 3U);
                            }
                        }
                    }
                    e->dash_cooldown = 75U; /* 1.25 s before next lunge */
                    e->state_timer   = 18U; /* brief recovery after lunge */
                    continue;
                }
                if (e->state_timer > 0U) {
                    if (best_p != 0xFFU && best_d <= 5U) {
                        e->facing_dir = sim_dir_toward(e->tile_x, e->tile_y,
                                                       ctx->players[best_p].tile_x,
                                                       ctx->players[best_p].tile_y);
                    }
                    e->state_timer--;
                    continue;
                }
                if (best_p != 0xFFU && best_d <= 5U) {
                    uint8_t want_dir = sim_dir_toward(e->tile_x, e->tile_y,
                                                      ctx->players[best_p].tile_x,
                                                      ctx->players[best_p].tile_y);
                    e->facing_dir = want_dir;
                    if (best_d <= 3U && e->dash_cooldown == 0U) {
                        /* Enter lunge telegraph with spark cue */
                        e->actor_flags |= AFLAG_ENRAGED;
                        e->state_timer  = 24U; /* 0.4 s readable windup */
                        e->state        = STATE_IDLE;
                        sim_burst_particles(ctx, e->room_id, 1U, e->tile_x, e->tile_y, 3U);
                        continue;
                    }
                    {
                        uint8_t dir = sim_pick_walkable_dir(ctx, e, map, room, want_dir, turn_bias, false);
                        if (dir < 4U) {
                            sim_try_start_step(ctx, e, dir, false);
                            if (e->step_progress > 0U) {
                                e->step_speed  = 14U; /* steady armored advance */
                                e->state_timer = 12U;
                            }
                        } else {
                            e->state_timer = 14U;
                        }
                    }
                } else {
                    /* Calm vault patrol */
                    uint8_t want_dir = ((h & 3U) == 0U) ? (uint8_t)((h >> 4) & 3U)
                                                        : ((e->facing_dir < 4U) ? e->facing_dir : DIR_SOUTH);
                    uint8_t dir = sim_pick_walkable_dir(ctx, e, map, room, want_dir, turn_bias, false);
                    if (dir < 4U) {
                        sim_try_start_step(ctx, e, dir, false);
                        if (e->step_progress > 0U) {
                            e->step_speed  = 12U;
                            e->state_timer = (uint16_t)(24U + (h % 19U));
                        }
                    } else {
                        e->state_timer = 20U;
                    }
                }
            }
        }
    }

    ctx->scratch_arena.offset = base_scratch;

    /* Smooth slew of stalker tension audio parameter */
    if (ctx->stalker_tension < target_tension) {
        uint8_t diff = (uint8_t)(target_tension - ctx->stalker_tension);
        ctx->stalker_tension = (uint8_t)(ctx->stalker_tension + (diff > 4U ? 4U : diff));
    } else if (ctx->stalker_tension > target_tension) {
        uint8_t diff = (uint8_t)(ctx->stalker_tension - target_tension);
        ctx->stalker_tension = (uint8_t)(ctx->stalker_tension - (diff > 3U ? 3U : diff));
    }
    if ((ctx->sim_tick_count & 3U) == 0U) {
        sim_emit_audio(ctx, AUD_CMD_SET_TENSION, ctx->stalker_tension, 0U, 0U, 0U);
    }
}

static void sim_update_npcs(EngineContext *ctx) {
    uint8_t i;
    bool refresh_sched = ((ctx->sim_tick_count % 30U) == 0U);

    for (i = 0U; i < MAX_TOTAL_NPCS; i++) {
        Actor *n = &ctx->npcs[i];
        NpcRuntime *rt = &ctx->npcs_rt[i];

        if (rt->yield_timer > 0U) { rt->yield_timer--; }
        if (rt->alert_timer > 0U) { rt->alert_timer--; }

        if ((n->actor_flags & AFLAG_ACTIVE) == 0U) {
            continue;
        }
        n->anim_ticks++;
        if (n->step_progress > 0U) {
            n->state = STATE_WALK;
            n->anim_phase = (uint8_t)(n->anim_phase + 6U);
            if (n->step_progress <= n->step_speed) {
                n->step_progress = 0U;
                if (n->tile_x == n->target_x && n->tile_y == n->target_y) {
                    n->state = STATE_IDLE;
                    n->anim_phase = 0U;
                }
            } else {
                n->step_progress = (uint8_t)(n->step_progress - n->step_speed);
            }
            continue;
        }

        if (refresh_sched) {
            sim_sync_npc_to_schedule(ctx, i, false);
        }
        if (n->tile_x != n->target_x || n->tile_y != n->target_y) {
            uint8_t dir = sim_dir_toward(n->tile_x, n->tile_y, n->target_x, n->target_y);
            sim_try_start_step(ctx, n, dir, false);
            n->step_speed = STEP_SPEED_PATROL;
        } else {
            /* Gentle living idle breathing & natural head-turning */
            uint8_t pi;
            bool looked = false;
            n->state = STATE_IDLE;
            n->anim_phase = (uint8_t)(n->anim_phase + 2U);
            for (pi = 0U; pi < ctx->local_players; pi++) {
                const Actor *pl = &ctx->players[pi];
                if ((pl->actor_flags & AFLAG_ACTIVE) != 0U && pl->room_id == n->room_id &&
                    sim_manhattan(n->tile_x, n->tile_y, pl->tile_x, pl->tile_y) <= 3U) {
                    n->facing_dir = sim_dir_toward(n->tile_x, n->tile_y, pl->tile_x, pl->tile_y);
                    looked = true;
                    break;
                }
            }
            /* Active daily Village errands: stroll between Market, Forge, Soup, River, Barns & Hall */
            if (!looked && n->room_id == ROOM_ID_VILLAGE && i >= 4U &&
                ((ctx->sim_tick_count + (uint32_t)i * 89U) % 240U) == 0U) {
                static const struct { int16_t x; int16_t y; } k_errands[8] = {
                    { 31, 22 }, { 28, 25 }, { 34, 25 }, { 22, 22 },
                    { 38, 22 }, { 31, 29 }, { 25, 29 }, { 37, 29 }
                };
                uint32_t pick = sim_hash_u32(ctx->sim_tick_count + (uint32_t)i * 53U) & 7U;
                n->target_x = k_errands[pick].x;
                n->target_y = k_errands[pick].y;
            } else if (!looked && ((ctx->sim_tick_count + (uint32_t)i * 41U) % 150U) == 0U) {
                n->facing_dir = (uint8_t)(sim_hash_u32(ctx->sim_tick_count + (uint32_t)i * 29U) & 3U);
            }
        }
    }
}

static void sim_update_world_entities(EngineContext *ctx) {
    uint8_t i;
    uint8_t p_idx;

    /* Traps check against Stalkers */
    for (i = 0U; i < MAX_TRAPS; i++) {
        TrapEntry *tr = &ctx->traps[i];
        if (tr->active == 0U) {
            continue;
        }
        if (tr->ttl_ticks == 0U) {
            tr->active = 0U;
            continue;
        }
        tr->ttl_ticks--;
        for (p_idx = 0U; p_idx < MAX_ENEMIES; p_idx++) {
            Actor *e = &ctx->enemies[p_idx];
            if ((e->actor_flags & AFLAG_ACTIVE) != 0U && e->kind == ACTOR_STALKER &&
                e->room_id == tr->room_id && e->tile_x == tr->tile_x && e->tile_y == tr->tile_y) {
                sim_set_ai_state(e, AI_STUNNED);
                e->state_timer = 180U; /* 3-second stun */
                tr->active = 0U;
                sim_burst_particles(ctx, e->room_id, 1U, e->tile_x, e->tile_y, 6U);
                break;
            }
        }
    }

    /* Loot pickup */
    for (i = 0U; i < MAX_LOOT_PILES; i++) {
        LootPile *lp = &ctx->loot[i];
        if (lp->active == 0U) {
            continue;
        }
        lp->bob_timer++;
        for (p_idx = 0U; p_idx < ctx->local_players; p_idx++) {
            Actor *pl = &ctx->players[p_idx];
            if ((pl->actor_flags & AFLAG_ACTIVE) == 0U || pl->state == STATE_DOWNED ||
                pl->room_id != lp->room_id) {
                continue;
            }
            if (pl->tile_x == lp->tile_x && pl->tile_y == lp->tile_y) {
                if (lp->kind == 1U) {
                    if (ctx->relic_count < 99U) {
                        ctx->relic_count++;
                    }
                    sim_add_gems(ctx, p_idx, lp->value);
                    sim_open_dialogue(ctx, "Found a Relic! Bring 3 to the Arcane Shrine.");
                } else if (lp->kind == 2U) {
                    ctx->profiles[p_idx].heart_shards++;
                    if (ctx->profiles[p_idx].heart_shards >= 4U &&
                        ctx->profiles[p_idx].max_hp < 24U) {
                        ctx->profiles[p_idx].heart_shards = 0U;
                        ctx->profiles[p_idx].max_hp = (uint8_t)(ctx->profiles[p_idx].max_hp + 2U);
                        pl->max_hp = ctx->profiles[p_idx].max_hp;
                        pl->hp = pl->max_hp;
                    }
                } else {
                    sim_add_gems(ctx, p_idx, lp->value);
                }
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP,
                               sim_pan_for_player(ctx, p_idx), 180U, 0U);
                lp->active = 0U;
                break;
            }
        }
    }

    /* Particles */
    for (i = 0U; i < MAX_PARTICLES; i++) {
        ParticleEntry *pt = &ctx->particles[i];
        if (pt->active == 0U) {
            continue;
        }
        if (pt->ttl == 0U) {
            pt->active = 0U;
            continue;
        }
        pt->ttl--;
        pt->wx += (int32_t)pt->vx;
        pt->wy += (int32_t)pt->vy;
        pt->vy = (int16_t)(pt->vy + 3);
    }
}

static void sim_update_day_clock(EngineContext *ctx) {
    /* Exact 10-min Day/Night clock (zero floats):
     * Morning+Afternoon 06:00-17:59: +2 min / 75 ticks (27,000t = 7.5 min)
     * Dusk              18:00-21:59: +2 min / 45 ticks ( 5,400t = 1.5 min)
     * Night             22:00-00:00: +1 min / 30 ticks ( 3,600t = 1.0 min) */
    ctx->clock_sub_ticks++;
    if (ctx->world_minute < DUSK_START_MINUTE) {
        if (ctx->clock_sub_ticks >= 75U) {
            ctx->clock_sub_ticks = 0U;
            ctx->world_minute = (uint16_t)(ctx->world_minute + 2U);
        }
    } else if (ctx->world_minute < NIGHT_START_MINUTE) {
        if (ctx->clock_sub_ticks >= 45U) {
            ctx->clock_sub_ticks = 0U;
            ctx->world_minute = (uint16_t)(ctx->world_minute + 2U);
        }
    } else {
        if (ctx->clock_sub_ticks >= 30U) {
            ctx->clock_sub_ticks = 0U;
            ctx->world_minute = (uint16_t)(ctx->world_minute + 1U);
        }
    }

    if (ctx->world_minute >= DUSK_START_MINUTE && (ctx->bell_rung_mask & 1U) == 0U) {
        ctx->bell_rung_mask |= 1U;
        sim_emit_audio(ctx, AUD_CMD_SET_TIME_PHASE, 1U, 0U, 0U, 0U);
        sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_BELL_TOLL, 128U, 200U, 0U);
    }
    if (ctx->world_minute >= NIGHT_START_MINUTE && (ctx->bell_rung_mask & 2U) == 0U) {
        ctx->bell_rung_mask |= 2U;
        sim_emit_audio(ctx, AUD_CMD_SET_TIME_PHASE, 2U, 0U, 0U, 0U);
        sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_BELL_TOLL, 128U, 220U, 0U);
    }
    if (ctx->world_minute >= DAY_END_MINUTE) {
        sim_trigger_midnight_rollover(ctx);
    }
}

static void sim_scan_ambience(EngineContext *ctx) {
    const Actor *p = &ctx->players[0];
    const RomMapTemplate *map = sim_room_map(ctx, p->room_id);
    const RoomInstance *room = &ctx->rooms[p->room_id];
    uint16_t min_water = 11U, min_forge = 11U, min_hearth = 11U;
    uint8_t water_pan = 128U, forge_pan = 128U, hearth_pan = 128U;
    int16_t dy, dx;
    uint8_t vol;

    if (map == NULL) {
        return;
    }

    if (map->is_dungeon != 0U) {
        sim_emit_audio(ctx, AUD_CMD_UPDATE_AMBIENCE, AMB_CAVERN, 175U, 128U, 0U);
        sim_emit_audio(ctx, AUD_CMD_UPDATE_AMBIENCE, AMB_BREEZE, 0U, 128U, 0U);
        sim_emit_audio(ctx, AUD_CMD_UPDATE_AMBIENCE, AMB_CRICKET, 0U, 128U, 0U);
        sim_emit_audio(ctx, AUD_CMD_UPDATE_AMBIENCE, AMB_RIVER, 0U, 128U, 0U);
        sim_emit_audio(ctx, AUD_CMD_UPDATE_AMBIENCE, AMB_FORGE, 0U, 128U, 0U);
        return;
    }

    for (dy = -10; dy <= 10; dy++) {
        int16_t ty = (int16_t)(p->tile_y + dy);
        for (dx = -10; dx <= 10; dx++) {
            int16_t tx = (int16_t)(p->tile_x + dx);
            uint16_t d = sim_manhattan(p->tile_x, p->tile_y, tx, ty);
            uint8_t pan;
            if (d > 10U) {
                continue;
            }
            pan = (uint8_t)(128 + dx * 10);
            if (sim_tile_has_prop(map, room, tx, ty, TMAT_WATER) && d < min_water) {
                min_water = d;
                water_pan = pan;
            }
            if (sim_tile_has_prop(map, room, tx, ty, TMAT_FORGE) && d < min_forge) {
                min_forge = d;
                forge_pan = pan;
            }
            if ((sim_tile_has_prop(map, room, tx, ty, TMAT_SOUP_POT) ||
                 sim_tile_has_prop(map, room, tx, ty, TMAT_TORCH)) && d < min_hearth) {
                min_hearth = d;
                hearth_pan = pan;
            }
        }
    }

    vol = (min_water <= 10U) ? (uint8_t)((11U - min_water) * 20U) : 0U;
    sim_emit_audio(ctx, AUD_CMD_UPDATE_AMBIENCE, AMB_RIVER, vol, water_pan, 0U);
    vol = (min_forge <= 10U) ? (uint8_t)((11U - min_forge) * 21U) : 0U;
    sim_emit_audio(ctx, AUD_CMD_UPDATE_AMBIENCE, AMB_FORGE, vol, forge_pan, 0U);
    vol = (min_hearth <= 10U) ? (uint8_t)((11U - min_hearth) * 18U) : 0U;
    sim_emit_audio(ctx, AUD_CMD_UPDATE_AMBIENCE, AMB_HEARTH, vol, hearth_pan, 0U);
    sim_emit_audio(ctx, AUD_CMD_UPDATE_AMBIENCE, AMB_CAVERN, 0U, 128U, 0U);

    if (ctx->world_minute >= NIGHT_START_MINUTE) {
        sim_emit_audio(ctx, AUD_CMD_UPDATE_AMBIENCE, AMB_CRICKET, 140U, 128U, 0U);
        sim_emit_audio(ctx, AUD_CMD_UPDATE_AMBIENCE, AMB_BREEZE, 40U, 128U, 0U);
    } else {
        sim_emit_audio(ctx, AUD_CMD_UPDATE_AMBIENCE, AMB_BREEZE, 110U, 128U, 0U);
        sim_emit_audio(ctx, AUD_CMD_UPDATE_AMBIENCE, AMB_CRICKET, 0U, 128U, 0U);
    }
}

static void sim_cycle_custom_field(PlayerCustomization *c, uint8_t field, int8_t delta) {
    uint8_t *ptr = NULL;
    uint8_t mod = 1U;
    switch (field) {
        case 0U: ptr = &c->body_archetype; mod = 2U;  break;
        case 1U: ptr = &c->skin_tone;      mod = 6U;  break;
        case 2U: ptr = &c->hair_style;     mod = 12U; break;
        case 3U: ptr = &c->hair_color;     mod = 8U;  break;
        case 4U: ptr = &c->tunic_palette;  mod = 16U; break;
        case 5U: ptr = &c->boots_accent;   mod = 8U;  break;
        case 6U: ptr = &c->cloak_style;    mod = 6U;  break;
        default: return;
    }
    if (delta >= 0) {
        *ptr = (uint8_t)((*ptr + 1U) % mod);
    } else {
        *ptr = (uint8_t)((*ptr + mod - 1U) % mod);
    }
}

static void sim_tick_title(EngineContext *ctx) {
    PlayerInputState *in = &ctx->inputs[0];
    if (input_just_pressed(in, BTN_UP)) {
        ctx->title_cursor = (uint8_t)((ctx->title_cursor + 2U) % 3U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
    } else if (input_just_pressed(in, BTN_DOWN)) {
        ctx->title_cursor = (uint8_t)((ctx->title_cursor + 1U) % 3U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
    } else if (ctx->title_cursor == 2U &&
               (input_just_pressed(in, BTN_LEFT) || input_just_pressed(in, BTN_RIGHT))) {
        uint8_t next = input_just_pressed(in, BTN_RIGHT) ?
            (uint8_t)((ctx->local_players % MAX_LOCAL_PLAYERS) + 1U) :
            (uint8_t)(((ctx->local_players + MAX_LOCAL_PLAYERS - 2U) % MAX_LOCAL_PLAYERS) + 1U);
        engine_set_local_players(ctx, next);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
    } else if (input_just_pressed(in, BTN_A) || input_just_pressed(in, BTN_START)) {
        if (ctx->title_cursor == 0U) {
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
            sim_start_new_game(ctx, ctx->local_players);
            ctx->cutscene_id = 1U;
            ctx->cutscene_ticks = 180U;
            ctx->loading_ticks = 24U;
            ctx->loading_next_mode = APP_MODE_CUTSCENE;
            ctx->app_mode = APP_MODE_LOADING;
        } else if (ctx->title_cursor == 1U) {
            ctx->custom_player_idx = 0U;
            ctx->custom_field = 0U;
            ctx->menu_cursor = CUSTOM_RET_TITLE;
            ctx->app_mode = APP_MODE_CUSTOMIZE;
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
        } else {
            uint8_t next = (uint8_t)((ctx->local_players % MAX_LOCAL_PLAYERS) + 1U);
            engine_set_local_players(ctx, next);
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        }
    }
    sim_update_npcs(ctx);
}

static void sim_tick_customize(EngineContext *ctx) {
    PlayerInputState *in = &ctx->inputs[0];
    uint8_t pidx = (ctx->custom_player_idx < MAX_LOCAL_PLAYERS) ? ctx->custom_player_idx : 0U;
    if (input_just_pressed(in, BTN_UP)) {
        ctx->custom_field = (uint8_t)((ctx->custom_field + 6U) % 7U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
    } else if (input_just_pressed(in, BTN_DOWN)) {
        ctx->custom_field = (uint8_t)((ctx->custom_field + 1U) % 7U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
    } else if (input_just_pressed(in, BTN_LEFT)) {
        sim_cycle_custom_field(&ctx->profiles[pidx].custom, ctx->custom_field, -1);
        ctx->players[pidx].palette_id = ctx->profiles[pidx].custom.tunic_palette;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
    } else if (input_just_pressed(in, BTN_RIGHT)) {
        sim_cycle_custom_field(&ctx->profiles[pidx].custom, ctx->custom_field, 1);
        ctx->players[pidx].palette_id = ctx->profiles[pidx].custom.tunic_palette;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
    } else if (input_just_pressed(in, BTN_SELECT)) {
        ctx->custom_player_idx = (uint8_t)((ctx->custom_player_idx + 1U) % ctx->local_players);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
    } else if (input_just_pressed(in, BTN_A) || input_just_pressed(in, BTN_B) ||
               input_just_pressed(in, BTN_START)) {
        sim_save_active_profiles(ctx);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
        if (ctx->menu_cursor == CUSTOM_RET_TITLE) {
            ctx->app_mode = APP_MODE_TITLE;
        } else if (ctx->menu_cursor == CUSTOM_RET_MENU) {
            ctx->app_mode = APP_MODE_MENU;
        } else {
            ctx->app_mode = APP_MODE_PLAY;
            ctx->menu_cursor = 0U;
        }
    }
}

static void sim_tick_menu(EngineContext *ctx) {
    PlayerInputState *in = &ctx->inputs[0];
    if (input_just_pressed(in, BTN_UP)) {
        ctx->menu_cursor = (uint8_t)((ctx->menu_cursor + 4U) % 5U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
    } else if (input_just_pressed(in, BTN_DOWN)) {
        ctx->menu_cursor = (uint8_t)((ctx->menu_cursor + 1U) % 5U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
    } else if (ctx->menu_cursor == 2U &&
               (input_just_pressed(in, BTN_LEFT) || input_just_pressed(in, BTN_RIGHT))) {
        uint8_t next = input_just_pressed(in, BTN_RIGHT) ?
            (uint8_t)((ctx->local_players % MAX_LOCAL_PLAYERS) + 1U) :
            (uint8_t)(((ctx->local_players + MAX_LOCAL_PLAYERS - 2U) % MAX_LOCAL_PLAYERS) + 1U);
        engine_set_local_players(ctx, next);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
    } else if (input_just_pressed(in, BTN_B) || input_just_pressed(in, BTN_START)) {
        ctx->app_mode = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
    } else if (input_just_pressed(in, BTN_A)) {
        if (ctx->menu_cursor == 0U) {
            ctx->app_mode = APP_MODE_PLAY;
        } else if (ctx->menu_cursor == 1U) {
            ctx->custom_player_idx = 0U;
            ctx->custom_field = 0U;
            ctx->menu_cursor = CUSTOM_RET_MENU;
            ctx->app_mode = APP_MODE_CUSTOMIZE;
        } else if (ctx->menu_cursor == 2U) {
            uint8_t next = (uint8_t)((ctx->local_players % MAX_LOCAL_PLAYERS) + 1U);
            engine_set_local_players(ctx, next);
        } else if (ctx->menu_cursor == 3U) {
            uint8_t dst = (ctx->players[0].room_id == ROOM_ID_DUNGEON_F1) ?
                          ROOM_ID_VILLAGE : ROOM_ID_DUNGEON_F1;
            const RomMapTemplate *dmap = sim_room_map(ctx, dst);
            uint8_t i;
            for (i = 0U; i < ctx->local_players; i++) {
                sim_enter_room(ctx, i, dst,
                               (int16_t)(dmap != NULL ? dmap->spawn_x + (i & 1U) : 8U),
                               (int16_t)(dmap != NULL ? dmap->spawn_y + (i >> 1) : 8U),
                               dmap != NULL ? dmap->spawn_z : 0U,
                               DIR_SOUTH, true);
            }
            ctx->app_mode = APP_MODE_PLAY;
        } else if (ctx->menu_cursor == 4U) {
            sim_save_active_profiles(ctx);
            ctx->app_mode = APP_MODE_PLAY;
            sim_open_dialogue(ctx, "Progress saved.");
        }
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
    }
}

static uint8_t sim_shop_item_count(uint8_t shop_kind) {
    if (shop_kind == 1U) { return 5U; } /* Smith: Sword, Pickaxe, Armor, Anvil Game, Leave */
    if (shop_kind == 2U) { return 5U; } /* Soup: 4 soups + Leave */
    if (shop_kind == 3U) { return 4U; } /* Arcane Shrine: +Max Heart, Full Elixir, 3 Relics, Leave */
    return 4U;                          /* Wagon: Travel Tonic, Flask, Caravan Trade, Leave */
}

static void sim_tick_shop(EngineContext *ctx) {
    PlayerInputState *in = &ctx->inputs[0];
    uint8_t pidx = (ctx->shop_player_idx < ctx->local_players) ? ctx->shop_player_idx : 0U;
    PlayerProfile *prof = &ctx->profiles[pidx];
    Actor *p = &ctx->players[pidx];
    uint8_t count = sim_shop_item_count(ctx->shop_kind);

    if (input_just_pressed(in, BTN_UP)) {
        ctx->shop_cursor = (uint8_t)((ctx->shop_cursor + count - 1U) % count);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        return;
    }
    if (input_just_pressed(in, BTN_DOWN)) {
        ctx->shop_cursor = (uint8_t)((ctx->shop_cursor + 1U) % count);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        return;
    }
    if (input_just_pressed(in, BTN_B) || input_just_pressed(in, BTN_START)) {
        ctx->app_mode = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
        return;
    }
    if (!input_just_pressed(in, BTN_A)) {
        return;
    }

    if (ctx->shop_cursor == (uint8_t)(count - 1U)) {
        ctx->app_mode = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
        return;
    }

    if (ctx->shop_kind == 1U) {
        /* Bram's Blacksmith */
        if (ctx->shop_cursor == 0U) {
            if (prof->sword_tier >= 4U) {
                sim_open_dialogue(ctx, "Sword is already masterwork tier!");
            } else {
                uint16_t cost = k_upgrade_costs[prof->sword_tier];
                if (sim_spend_gems(ctx, pidx, cost)) {
                    prof->sword_tier++;
                    ctx->save_dirty = 1U;
                    sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 220U, 0U);
                    sim_open_dialogue(ctx, "Bram tempered your sword blade!");
                } else {
                    sim_open_dialogue(ctx, "Need more gems for that upgrade.");
                }
            }
        } else if (ctx->shop_cursor == 1U) {
            if (prof->pickaxe_tier >= 4U) {
                sim_open_dialogue(ctx, "Pickaxe is already masterwork tier!");
            } else {
                uint16_t cost = k_upgrade_costs[prof->pickaxe_tier];
                if (sim_spend_gems(ctx, pidx, cost)) {
                    prof->pickaxe_tier++;
                    ctx->save_dirty = 1U;
                    sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 220U, 0U);
                    sim_open_dialogue(ctx, "Bram reinforced your pickaxe head!");
                } else {
                    sim_open_dialogue(ctx, "Need more gems for that upgrade.");
                }
            }
        } else if (ctx->shop_cursor == 2U) {
            if (prof->armor_tier >= 4U) {
                sim_open_dialogue(ctx, "Armor is already masterwork tier!");
            } else {
                uint16_t cost = k_upgrade_costs[prof->armor_tier];
                if (sim_spend_gems(ctx, pidx, cost)) {
                    prof->armor_tier++;
                    ctx->save_dirty = 1U;
                    sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 220U, 0U);
                    sim_open_dialogue(ctx, "Bram fitted stronger armor plates!");
                } else {
                    sim_open_dialogue(ctx, "Need more gems for that upgrade.");
                }
            }
        } else if (ctx->shop_cursor == 3U) {
            ctx->mini_kind = 1U;
            ctx->mini_phase = 0U;
            ctx->mini_score = 0U;
            ctx->mini_cursor = 0U;
            ctx->mini_target = 128U;
            ctx->app_mode = APP_MODE_MINIGAME;
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
        }
    } else if (ctx->shop_kind == 2U) {
        /* Martha's Soup Pavilion */
        static const uint16_t k_soup_costs[4] = { 25U, 30U, 35U, 25U };
        static const char *const k_soup_msgs[4] = {
            "Spiced Root Soup! Dig speed up.",
            "Whisper-Herb Broth! Quieter steps.",
            "Hearty Grain Stew! Extra armor.",
            "Swift-Ginger Tea! Faster dash."
        };
        uint8_t sidx = ctx->shop_cursor;
        if (sidx < 4U) {
            if (sim_spend_gems(ctx, pidx, k_soup_costs[sidx])) {
                prof->active_soup  = (uint8_t)(sidx + 1U);
                prof->soup_charges = 3U;
                p->hp = (uint8_t)((p->hp + 4U > p->max_hp) ? p->max_hp : (p->hp + 4U));
                ctx->save_dirty = 1U;
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 200U, 0U);
                sim_open_dialogue(ctx, k_soup_msgs[sidx]);
            } else {
                sim_open_dialogue(ctx, "Not enough gems for warm soup.");
            }
        }
    } else if (ctx->shop_kind == 3U) {
        /* Elder Vael / Arcane Shop */
        if (ctx->shop_cursor == 0U) {
            if (prof->max_hp >= 24U) {
                sim_open_dialogue(ctx, "Your vitality is already at its peak.");
            } else if (sim_spend_gems(ctx, pidx, 120U)) {
                prof->max_hp = (uint8_t)(prof->max_hp + 2U);
                p->max_hp    = prof->max_hp;
                p->hp        = p->max_hp;
                ctx->save_dirty = 1U;
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 230U, 0U);
                sim_open_dialogue(ctx, "Gained +1 Max Heart Container!");
            } else {
                sim_open_dialogue(ctx, "Need 120 gems for a Heart Vessel.");
            }
        } else if (ctx->shop_cursor == 1U) {
            if (sim_spend_gems(ctx, pidx, 40U)) {
                p->hp = p->max_hp;
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 210U, 0U);
                sim_open_dialogue(ctx, "Full Elixir restored every heart.");
            } else {
                sim_open_dialogue(ctx, "Need 40 gems for the Full Elixir.");
            }
        } else if (ctx->shop_cursor == 2U) {
            if (ctx->relic_count >= 3U) {
                ctx->relic_count = (uint8_t)(ctx->relic_count - 3U);
                if (prof->max_hp < 24U) {
                    prof->max_hp = (uint8_t)(prof->max_hp + 2U);
                    p->max_hp = prof->max_hp;
                }
                p->hp = p->max_hp;
                sim_add_gems(ctx, pidx, 100U);
                ctx->save_dirty = 1U;
                sim_emit_audio(ctx, AUD_CMD_TRIGGER_FANFARE, 3U, 0U, 0U, 0U);
                sim_open_dialogue(ctx, "3 Relics offered! +1 Max Heart & +100 Gems!");
            } else {
                char rmsg[64];
                sim_copy_str(rmsg, sizeof(rmsg), "Relics held: ");
                sim_append_u32(rmsg, sizeof(rmsg), ctx->relic_count);
                sim_append_str(rmsg, sizeof(rmsg), "/3. Dig dungeon vaults!");
                sim_open_dialogue(ctx, rmsg);
            }
        }
    } else {
        /* Traveling Merchant Wagon (portable tonics & export-import trade!) */
        if (ctx->shop_cursor == 0U) {
            if (ctx->tonic_count >= 9U) {
                sim_open_dialogue(ctx, "Tonic pouch is full (9/9)!");
            } else if (sim_spend_gems(ctx, pidx, 12U)) {
                ctx->tonic_count++;
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 200U, 0U);
                sim_open_dialogue(ctx, "Bought Travel Tonic (12G)! Use in barrels.");
            } else {
                sim_open_dialogue(ctx, "Need 12 gems for Travel Tonic.");
            }
        } else if (ctx->shop_cursor == 1U) {
            if (sim_spend_gems(ctx, pidx, 25U)) {
                p->hp = p->max_hp;
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 215U, 0U);
                sim_open_dialogue(ctx, "Road Flask: all hearts restored!");
            } else {
                sim_open_dialogue(ctx, "Need 25 gems for Road Flask.");
            }
        } else if (ctx->shop_cursor == 2U) {
            ctx->trade_cursor = 0U;
            ctx->shop_player_idx = pidx;
            ctx->app_mode = APP_MODE_TRADE;
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
            return;
        }
    }
    ctx->app_mode = APP_MODE_PLAY;
}

static void sim_advance_quest(EngineContext *ctx, uint8_t pidx) {
    if (ctx->quest_kind == 0U || ctx->quest_goal == 0U) {
        return;
    }
    if (ctx->quest_progress < ctx->quest_goal) {
        ctx->quest_progress++;
    }
    if (ctx->quest_progress >= ctx->quest_goal) {
        uint16_t reward = ctx->quest_reward;
        uint8_t qk = ctx->quest_kind;
        ctx->quest_kind = 0U;
        ctx->quest_progress = 0U;
        ctx->quest_goal = 0U;
        ctx->quest_reward = 0U;
        ctx->quest_completed_mask |= (uint32_t)(1U << (qk & 31U));
        if (reward > 0U) {
            sim_add_gems_sat(ctx, pidx, reward);
        }
        ctx->save_dirty = 1U;
        sim_emit_audio(ctx, AUD_CMD_TRIGGER_FANFARE, 1U, 0U, 0U, 0U);
    }
}

static void sim_tick_fishing(EngineContext *ctx) {
    PlayerInputState *in = &ctx->inputs[0];
    uint8_t pidx = (ctx->fish_player_idx < ctx->local_players) ? ctx->fish_player_idx : 0U;

    if (input_just_pressed(in, BTN_B) || input_just_pressed(in, BTN_START)) {
        ctx->fish_state = 0U;
        ctx->app_mode   = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
        return;
    }

    if (ctx->fish_state == 1U) {
        /* Waiting for a bite */
        if (ctx->fish_timer > 0U) {
            ctx->fish_timer--;
        } else {
            uint32_t h = sim_hash_u32(ctx->sim_tick_count * 2654435761U + pidx);
            uint32_t roll = h % 100U;
            ctx->fish_rarity = (roll < 45U) ? 0U :
                               ((roll < 75U) ? 1U :
                                ((roll < 92U) ? 2U : 3U));
            ctx->fish_state  = 2U;
            ctx->fish_timer  = 65U; /* ~1.1 s reaction window */
            sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_STALKER_ALERT, 128U, 190U, 0U);
        }
        if (input_just_pressed(in, BTN_A)) {
            ctx->fish_state = 0U;
            ctx->app_mode   = APP_MODE_PLAY;
            sim_open_dialogue(ctx, "Pulled too early! Wait for the bite.");
        }
    } else if (ctx->fish_state == 2U) {
        /* Bite window active: press A to HOOK and enter multi-tap reel-in! */
        if (input_just_pressed(in, BTN_A)) {
            static const uint8_t  k_taps[4] = { 5U, 7U, 10U, 13U };
            static const uint16_t k_secs[4] = { 600U, 600U, 540U, 480U };
            uint8_t r = (ctx->fish_rarity < 4U) ? ctx->fish_rarity : 0U;
            ctx->fish_state     = 5U; /* REELING! */
            ctx->fish_taps      = 0U;
            ctx->fish_taps_goal = k_taps[r];
            ctx->fish_timer     = k_secs[r];
            sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_UI_CONFIRM, 128U, 200U, 0U);
            return;
        }
        if (ctx->fish_timer > 0U) {
            ctx->fish_timer--;
        } else {
            ctx->fish_state = 0U;
            ctx->app_mode   = APP_MODE_PLAY;
            sim_open_dialogue(ctx, "The fish slipped off the hook.");
        }
    } else if (ctx->fish_state == 5U) {
        /* Multi-tap Reel-In phase: tap A until fish_taps >= fish_taps_goal before timer runs out! */
        if (input_just_pressed(in, BTN_A)) {
            ctx->fish_taps++;
            sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_FOOTSTEP, 128U, 190U, 0U);
            if (ctx->fish_taps >= ctx->fish_taps_goal) {
                static const uint16_t k_fish_gems[4] = { 8U, 18U, 35U, 70U };
                static const char *const k_fish_msg[4] = {
                    "Reeled River Minnow! +8 Gems.",
                    "Reeled Silver Perch! +18 Gems.",
                    "Reeled Golden Carp! +35 Gems.",
                    "Reeled Crown Relic Koi! +70 Gems!"
                };
                uint8_t r = (ctx->fish_rarity < 4U) ? ctx->fish_rarity : 0U;
                sim_add_gems_sat(ctx, pidx, k_fish_gems[r]);
                ctx->museum_fish_mask = (uint8_t)(ctx->museum_fish_mask | (uint8_t)(1U << r));
                if (ctx->quest_kind == 3U) {
                    sim_advance_quest(ctx, pidx);
                }
                ctx->save_dirty = 1U;
                ctx->fish_state = 0U;
                ctx->app_mode   = APP_MODE_PLAY;
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 235U, 0U);
                sim_open_dialogue(ctx, k_fish_msg[r]);
                return;
            }
        }
        if (ctx->fish_timer > 0U) {
            ctx->fish_timer--;
        } else {
            ctx->fish_state = 0U;
            ctx->app_mode   = APP_MODE_PLAY;
            sim_open_dialogue(ctx, "Line snapped! Tap A faster next time.");
        }
    } else {
        ctx->app_mode = APP_MODE_PLAY;
    }
}

static void sim_tick_barrel(EngineContext *ctx) {
    PlayerInputState *in = &ctx->inputs[0];
    uint8_t pidx = (ctx->barrel_player_idx < ctx->local_players) ? ctx->barrel_player_idx : 0U;
    Actor *p = &ctx->players[pidx];

    /* Note: world clock PAUSES inside barrel! Only animation & global 30s heal timer advance. */
    if (ctx->barrel_anim_timer > 0U) {
        ctx->barrel_anim_timer--;
    }
    if (ctx->barrel_heal_cd > 0U) {
        ctx->barrel_heal_cd--;
    }

    if (input_just_pressed(in, BTN_UP)) {
        ctx->barrel_cursor = (uint8_t)((ctx->barrel_cursor + 2U) % 3U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        return;
    }
    if (input_just_pressed(in, BTN_DOWN)) {
        ctx->barrel_cursor = (uint8_t)((ctx->barrel_cursor + 1U) % 3U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        return;
    }
    if (input_just_pressed(in, BTN_B) || input_just_pressed(in, BTN_START)) {
        p->actor_flags = (uint8_t)(p->actor_flags & ~AFLAG_HIDDEN);
        ctx->barrel_anim_timer = 18U;
        ctx->barrel_anim_dir   = 2U;
        ctx->app_mode          = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
        return;
    }
    if (!input_just_pressed(in, BTN_A)) {
        return;
    }

    if (ctx->barrel_cursor == 0U) {
        /* Option 0: Rest for +1 Heart (global 30s / 1800-tick cooldown across ALL barrels) */
        if (ctx->barrel_heal_cd == 0U) {
            if (p->hp < p->max_hp) {
                uint8_t next_hp = (uint8_t)(p->hp + 2U); /* strictly 1 full heart */
                p->hp = (next_hp > p->max_hp) ? p->max_hp : next_hp;
                ctx->barrel_heal_cd = 1800U; /* 30.0 s at 60 Hz across ALL barrels */
                ctx->save_dirty = 1U;
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 210U, 0U);
            } else {
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
            }
        } else {
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
        }
    } else if (ctx->barrel_cursor == 1U) {
        /* Option 1: Drink carried Travel Tonic free, or emergency buy (15G) */
        if (p->hp < p->max_hp && ctx->tonic_count > 0U) {
            uint8_t next_hp = (uint8_t)(p->hp + 6U); /* +3 hearts */
            ctx->tonic_count--;
            p->hp = (next_hp > p->max_hp) ? p->max_hp : next_hp;
            ctx->save_dirty = 1U;
            sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 225U, 0U);
        } else if (p->hp < p->max_hp && sim_spend_gems(ctx, pidx, 15U)) {
            uint8_t next_hp = (uint8_t)(p->hp + 6U); /* +3 hearts */
            p->hp = (next_hp > p->max_hp) ? p->max_hp : next_hp;
            ctx->save_dirty = 1U;
            sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 225U, 0U);
        } else {
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
        }
    } else {
        /* Option 2: Exit barrel with lid-open animation */
        p->actor_flags = (uint8_t)(p->actor_flags & ~AFLAG_HIDDEN);
        ctx->barrel_anim_timer = 18U;
        ctx->barrel_anim_dir   = 2U;
        ctx->app_mode          = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
    }
}

/* Deterministic daily Export-Import Caravan price helper (zero float, zero idle money) */
static uint16_t sim_trade_price(const EngineContext *ctx, uint8_t good_idx, bool is_sell) {
    static const uint16_t k_base[5] = { 18U, 28U, 22U, 42U, 14U };
    uint32_t h;
    int32_t swing;
    uint16_t buy_price;
    if (ctx == NULL || good_idx >= 5U) {
        return 0U;
    }
    h = sim_hash_u32((uint32_t)ctx->day_number * 53U + (uint32_t)good_idx * 19U + 7U);
    swing = (int32_t)(h % 13U) - 5; /* -5 .. +7 */
    if ((int32_t)k_base[good_idx] + swing < 8) {
        buy_price = 8U;
    } else {
        buy_price = (uint16_t)((int32_t)k_base[good_idx] + swing);
    }
    if (is_sell) {
        /* Sell rate reflects daily regional demand; Market upgrade adds +2G capped at buy_price - 1U */
        uint16_t sell_price = (buy_price > 2U) ? (uint16_t)(buy_price - 2U) : buy_price;
        if ((ctx->village_projects & (1U << 2)) != 0U) {
            uint16_t cap = (buy_price > 1U) ? (uint16_t)(buy_price - 1U) : buy_price;
            sell_price = (uint16_t)(sell_price + 2U);
            if (sell_price > cap) {
                sell_price = cap;
            }
        }
        return sell_price;
    }
    return buy_price;
}

static void sim_tick_trade(EngineContext *ctx) {
    PlayerInputState *in = &ctx->inputs[0];
    uint8_t pidx = (ctx->shop_player_idx < ctx->local_players) ? ctx->shop_player_idx : 0U;
    uint8_t g = ctx->trade_cursor;

    if (input_just_pressed(in, BTN_UP)) {
        ctx->trade_cursor = (uint8_t)((ctx->trade_cursor + 5U) % 6U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        return;
    }
    if (input_just_pressed(in, BTN_DOWN)) {
        ctx->trade_cursor = (uint8_t)((ctx->trade_cursor + 1U) % 6U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        return;
    }
    if (input_just_pressed(in, BTN_B) || input_just_pressed(in, BTN_START)) {
        ctx->app_mode = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
        return;
    }
    if (g == 5U && input_just_pressed(in, BTN_A)) {
        ctx->app_mode = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
        return;
    }
    if (g < 5U && input_just_pressed(in, BTN_A)) {
        /* Buy 1 unit of regional good (max 20 per good, atomic spend-before-grant) */
        uint16_t cost = sim_trade_price(ctx, g, false);
        if (ctx->trade_stock[g] >= 20U) {
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
        } else if (sim_spend_gems(ctx, pidx, cost)) {
            ctx->trade_stock[g]++;
            ctx->save_dirty = 1U;
            sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 195U, 0U);
        } else {
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
        }
    } else if (g < 5U && input_just_pressed(in, BTN_RIGHT)) {
        /* Sell 1 unit of regional good (anti-exploit stock decrement before saturating payout) */
        if (ctx->trade_stock[g] > 0U) {
            uint16_t payout = sim_trade_price(ctx, g, true);
            ctx->trade_stock[g]--;
            sim_add_gems_sat(ctx, pidx, payout);
            sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 215U, 0U);
        } else {
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
        }
    }
}

static void sim_tick_minigame(EngineContext *ctx) {
    PlayerInputState *in = &ctx->inputs[0];
    uint8_t pidx = (ctx->shop_player_idx < ctx->local_players) ? ctx->shop_player_idx : 0U;

    if (input_just_pressed(in, BTN_B) || input_just_pressed(in, BTN_START)) {
        if (ctx->mini_kind == 3U && ctx->wheel_spin_ticks > 0U) {
            return; /* Let paid wheel spin complete before exiting */
        }
        if (ctx->mini_kind == 4U && ctx->sh_score > ctx->shooter_best) {
            ctx->shooter_best = ctx->sh_score;
            ctx->save_dirty = 1U;
        }
        ctx->app_mode = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
        return;
    }

    if (ctx->mini_kind == 1U) {
        /* Blacksmith Anvil Rhythm: hit A when sweeping hammer crosses target band [108..148] */
        ctx->mini_phase = (uint8_t)(ctx->mini_phase + 5U);
        if (input_just_pressed(in, BTN_A)) {
            int32_t diff = (int32_t)ctx->mini_phase - (int32_t)ctx->mini_target;
            if (diff < 0) { diff = -diff; }
            if (diff <= 22) {
                ctx->mini_score++;
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_DIG_UNBREAKABLE, 128U, 225U, 0U);
                if (ctx->mini_score >= 3U) {
                    ctx->anvil_buff_ticks = 3600U; /* 60 s +1 tempered sword DMG */
                    sim_add_gems_sat(ctx, pidx, 30U);
                    ctx->app_mode = APP_MODE_PLAY;
                    sim_emit_audio(ctx, AUD_CMD_TRIGGER_FANFARE, 1U, 0U, 0U, 0U);
                    sim_open_dialogue(ctx, "Master Strike! Blade tempered (+1 DMG, +30 Gems)!");
                }
            } else {
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
                ctx->app_mode = APP_MODE_PLAY;
                sim_open_dialogue(ctx, "Hammer slipped off the anvil. Try again!");
            }
        }
    } else if (ctx->mini_kind == 2U) {
        /* Tavern Dice / Knucklebone Wager (capped fair stakes: 10/25/50G) */
        static const uint16_t k_stakes[3] = { 10U, 25U, 50U };
        if (input_just_pressed(in, BTN_UP)) {
            ctx->mini_cursor = (uint8_t)((ctx->mini_cursor + 2U) % 3U);
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        } else if (input_just_pressed(in, BTN_DOWN)) {
            ctx->mini_cursor = (uint8_t)((ctx->mini_cursor + 1U) % 3U);
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        } else if (input_just_pressed(in, BTN_A)) {
            uint16_t stake = k_stakes[ctx->mini_cursor % 3U];
            if (sim_spend_gems(ctx, pidx, stake)) {
                uint32_t r1 = sim_hash_u32(ctx->sim_tick_count * 131U + 17U);
                uint32_t r2 = sim_hash_u32(ctx->sim_tick_count * 97U + 53U);
                uint8_t player_roll = (uint8_t)((r1 % 6U) + 1U + ((r1 >> 8) % 6U) + 1U);
                uint8_t house_roll  = (uint8_t)((r2 % 6U) + 1U + ((r2 >> 8) % 6U) + 1U);
                char dmsg[96];
                ctx->mini_score = player_roll;
                ctx->mini_target = house_roll;
                sim_copy_str(dmsg, sizeof(dmsg), "You rolled ");
                sim_append_u32(dmsg, sizeof(dmsg), player_roll);
                sim_append_str(dmsg, sizeof(dmsg), " vs ");
                sim_append_u32(dmsg, sizeof(dmsg), house_roll);
                if (player_roll > house_roll) {
                    sim_add_gems_sat(ctx, pidx, (uint16_t)(stake * 2U));
                    sim_append_str(dmsg, sizeof(dmsg), " - YOU WIN!");
                    sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 230U, 0U);
                } else if (player_roll == house_roll) {
                    sim_add_gems_sat(ctx, pidx, stake);
                    sim_append_str(dmsg, sizeof(dmsg), " - TIE (refunded)");
                    sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
                } else {
                    sim_append_str(dmsg, sizeof(dmsg), " - House wins.");
                    sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
                }
                ctx->app_mode = APP_MODE_PLAY;
                sim_open_dialogue(ctx, dmsg);
            } else {
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
                ctx->app_mode = APP_MODE_PLAY;
                sim_open_dialogue(ctx, "Not enough gems for that wager.");
            }
        }
    } else if (ctx->mini_kind == 3U) {
        /* Spin-a-Wheel (wedges 1..8, capped stakes 10/25/50G) */
        static const uint16_t k_wheel_stakes[3] = { 10U, 25U, 50U };
        uint16_t stake = k_wheel_stakes[ctx->wheel_stake_idx % 3U];
        if (ctx->wheel_pick < 1U || ctx->wheel_pick > 8U) {
            ctx->wheel_pick = 1U;
        }
        if (ctx->wheel_spin_ticks > 0U) {
            uint8_t step_div = (ctx->wheel_spin_ticks > 60U) ? 2U :
                               ((ctx->wheel_spin_ticks > 30U) ? 4U : 8U);
            if ((ctx->wheel_spin_ticks % step_div) == 0U) {
                ctx->wheel_pos = (uint8_t)((ctx->wheel_pos + 1U) & 7U);
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
            }
            ctx->wheel_spin_ticks--;
            if (ctx->wheel_spin_ticks == 0U) {
                uint8_t landed = (uint8_t)((ctx->wheel_pos & 7U) + 1U);
                uint8_t pick = ctx->wheel_pick;
                uint8_t diff = (uint8_t)((landed + 8U - pick) % 8U);
                char wmsg[96];
                sim_copy_str(wmsg, sizeof(wmsg), "Wheel landed on ");
                sim_append_u32(wmsg, sizeof(wmsg), landed);
                sim_append_str(wmsg, sizeof(wmsg), " (pick ");
                sim_append_u32(wmsg, sizeof(wmsg), pick);
                sim_append_str(wmsg, sizeof(wmsg), ") - ");
                if (diff == 0U) {
                    uint16_t payout = (uint16_t)(stake * 6U);
                    sim_add_gems_sat(ctx, pidx, payout);
                    sim_append_str(wmsg, sizeof(wmsg), "JACKPOT +");
                    sim_append_u32(wmsg, sizeof(wmsg), payout);
                    sim_append_str(wmsg, sizeof(wmsg), "G!");
                    sim_emit_audio(ctx, AUD_CMD_TRIGGER_FANFARE, 2U, 0U, 0U, 0U);
                } else if (diff == 1U || diff == 7U) {
                    uint16_t payout = (uint16_t)(((uint32_t)stake * 3U) / 2U);
                    sim_add_gems_sat(ctx, pidx, payout);
                    sim_append_str(wmsg, sizeof(wmsg), "NEAR +");
                    sim_append_u32(wmsg, sizeof(wmsg), payout);
                    sim_append_str(wmsg, sizeof(wmsg), "G!");
                    sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP, 128U, 210U, 0U);
                } else {
                    sim_append_str(wmsg, sizeof(wmsg), "House wins.");
                    sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
                }
                ctx->app_mode = APP_MODE_PLAY;
                sim_open_dialogue(ctx, wmsg);
            }
        } else {
            if (input_just_pressed(in, BTN_LEFT)) {
                ctx->wheel_pick = (ctx->wheel_pick <= 1U) ? 8U : (uint8_t)(ctx->wheel_pick - 1U);
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
            } else if (input_just_pressed(in, BTN_RIGHT)) {
                ctx->wheel_pick = (ctx->wheel_pick >= 8U) ? 1U : (uint8_t)(ctx->wheel_pick + 1U);
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
            } else if (input_just_pressed(in, BTN_UP)) {
                ctx->wheel_stake_idx = (uint8_t)((ctx->wheel_stake_idx + 2U) % 3U);
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
            } else if (input_just_pressed(in, BTN_DOWN)) {
                ctx->wheel_stake_idx = (uint8_t)((ctx->wheel_stake_idx + 1U) % 3U);
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
            } else if (input_just_pressed(in, BTN_A)) {
                if (sim_spend_gems(ctx, pidx, stake)) {
                    uint32_t wh = sim_hash_u32(ctx->sim_tick_count * 137U +
                                               (uint32_t)ctx->wheel_pick * 19U + pidx);
                    ctx->wheel_pos = (uint8_t)(wh & 7U);
                    ctx->wheel_spin_ticks = 90U;
                    sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_UI_CONFIRM, 128U, 200U, 0U);
                } else {
                    sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
                    ctx->app_mode = APP_MODE_PLAY;
                    sim_open_dialogue(ctx, "Not enough gems to spin the wheel.");
                }
            }
        }
    } else if (ctx->mini_kind == 4U) {
        /* Sky-Skiff Space Shooter arcade minigame */
        uint8_t espeed = (uint8_t)((ctx->sh_wave > 2U) ? 2U : 1U);
        uint8_t active_enemies = 0U;
        uint8_t ei;

        if (input_is_held(in, BTN_LEFT)) {
            ctx->sh_px = (ctx->sh_px > 15U) ? (uint8_t)(ctx->sh_px - 3U) : 12U;
        }
        if (input_is_held(in, BTN_RIGHT)) {
            ctx->sh_px = (ctx->sh_px < 145U) ? (uint8_t)(ctx->sh_px + 3U) : 148U;
        }

        if (ctx->sh_cd > 0U) {
            ctx->sh_cd--;
        }
        if (input_is_held(in, BTN_A) && ctx->sh_cd == 0U && ctx->sh_by == 0U) {
            ctx->sh_bx = ctx->sh_px;
            ctx->sh_by = 104U;
            ctx->sh_cd = 10U;
            sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_SWORD_1, 128U, 170U, 0U);
        }

        if (ctx->sh_by > 0U) {
            ctx->sh_by = (ctx->sh_by > 5U) ? (uint8_t)(ctx->sh_by - 5U) : 0U;
        }

        for (ei = 0U; ei < 6U; ei++) {
            if (ctx->sh_ey[ei] > 0U) {
                active_enemies++;
            }
        }

        for (ei = 0U; ei < 6U; ei++) {
            if (ctx->sh_ey[ei] == 0U) {
                uint32_t sp = sim_hash_u32(ctx->sim_tick_count * 31U +
                                           (uint32_t)ei * 97U + ctx->sh_score);
                if (active_enemies < 2U || (sp % 28U) == 0U) {
                    ctx->sh_ex[ei] = (uint8_t)(16U + ((sp >> 8) % 129U));
                    ctx->sh_ey[ei] = 8U;
                    active_enemies++;
                }
                continue;
            }

            ctx->sh_ey[ei] = (uint8_t)(ctx->sh_ey[ei] + espeed);

            /* Bolt-enemy collision */
            if (ctx->sh_by > 0U) {
                int16_t bdx = (int16_t)((int16_t)ctx->sh_bx - (int16_t)ctx->sh_ex[ei]);
                int16_t bdy = (int16_t)((int16_t)ctx->sh_by - (int16_t)ctx->sh_ey[ei]);
                if (sim_abs_i16(bdx) <= 9 && sim_abs_i16(bdy) <= 9) {
                    uint32_t rh = sim_hash_u32(ctx->sim_tick_count * 193U +
                                               (uint32_t)ei * 71U + ctx->sh_score);
                    ctx->sh_by = 0U;
                    if (ctx->sh_score <= 65520U) {
                        ctx->sh_score = (uint16_t)(ctx->sh_score + 10U);
                    }
                    ctx->sh_wave = (uint8_t)(1U + (ctx->sh_score / 80U));
                    if (ctx->sh_wave > 99U) {
                        ctx->sh_wave = 99U;
                    }
                    ctx->sh_ex[ei] = (uint8_t)(16U + (rh % 129U));
                    ctx->sh_ey[ei] = 8U;
                    sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_HIT_IMPACT, 128U, 200U, 0U);
                    continue;
                }
            }

            /* Enemy-ship collision or bottom breach */
            {
                int16_t pdx = (int16_t)((int16_t)ctx->sh_px - (int16_t)ctx->sh_ex[ei]);
                int16_t pdy = (int16_t)(104 - (int16_t)ctx->sh_ey[ei]);
                if ((sim_abs_i16(pdx) <= 9 && sim_abs_i16(pdy) <= 9) || ctx->sh_ey[ei] >= 116U) {
                    ctx->sh_ey[ei] = 0U;
                    if (ctx->sh_lives > 0U) {
                        ctx->sh_lives--;
                    }
                    sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_PLAYER_HURT, 128U, 210U, 0U);
                    if (ctx->sh_lives == 0U) {
                        uint16_t prize = (uint16_t)(ctx->sh_score / 10U);
                        char smsg[96];
                        if (prize > 60U) {
                            prize = 60U;
                        }
                        if (ctx->sh_score > ctx->shooter_best) {
                            ctx->shooter_best = ctx->sh_score;
                            ctx->save_dirty = 1U;
                        }
                        if (prize > 0U) {
                            sim_add_gems_sat(ctx, pidx, prize);
                        }
                        sim_copy_str(smsg, sizeof(smsg), "Sky-Skiff Over! Score:");
                        sim_append_u32(smsg, sizeof(smsg), ctx->sh_score);
                        sim_append_str(smsg, sizeof(smsg), " Best:");
                        sim_append_u32(smsg, sizeof(smsg), ctx->shooter_best);
                        sim_append_str(smsg, sizeof(smsg), " (+");
                        sim_append_u32(smsg, sizeof(smsg), prize);
                        sim_append_str(smsg, sizeof(smsg), "G)");
                        ctx->app_mode = APP_MODE_PLAY;
                        sim_emit_audio(ctx, AUD_CMD_TRIGGER_FANFARE, (prize >= 20U) ? 2U : 1U, 0U, 0U, 0U);
                        sim_open_dialogue(ctx, smsg);
                        return;
                    }
                }
            }
        }
    } else {
        ctx->app_mode = APP_MODE_PLAY;
    }
}

static void sim_tick_cutscene(EngineContext *ctx) {
    PlayerInputState *in = &ctx->inputs[0];
    if (ctx->cutscene_ticks > 0U) {
        ctx->cutscene_ticks--;
    }
    if (ctx->cutscene_ticks == 0U ||
        input_just_pressed(in, BTN_A) || input_just_pressed(in, BTN_START)) {
        ctx->cutscene_id = 0U;
        ctx->cutscene_ticks = 0U;
        ctx->app_mode = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
    }
}

static void sim_tick_loading(EngineContext *ctx) {
    if (ctx->loading_ticks > 0U) {
        ctx->loading_ticks--;
    }
    if (ctx->loading_ticks == 0U) {
        ctx->app_mode = (ctx->loading_next_mode != 0U) ? ctx->loading_next_mode : APP_MODE_PLAY;
        ctx->loading_next_mode = 0U;
    }
}

static void sim_tick_house_shop(EngineContext *ctx) {
    static const uint16_t k_house_costs[4][3] = {
        { 80U, 220U, 500U }, /* Bed: Straw -> Oak -> Velvet -> Royal */
        { 50U, 100U, 180U }, /* Rug */
        { 60U, 140U, 260U }, /* Wall */
        { 40U,  90U, 160U }  /* Lantern */
    };
    static const char *const k_house_msgs[4] = {
        "Upgraded your Bed! Faster HP recovery.",
        "Laid a new woven Rug in your home!",
        "Refinished your home Wall style!",
        "Swapped your home Lantern glow!"
    };
    PlayerInputState *in = &ctx->inputs[0];
    uint8_t pidx = (ctx->shop_player_idx < ctx->local_players) ? ctx->shop_player_idx : 0U;

    if (input_just_pressed(in, BTN_UP)) {
        ctx->house_shop_cursor = (uint8_t)((ctx->house_shop_cursor + 4U) % 5U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        return;
    }
    if (input_just_pressed(in, BTN_DOWN)) {
        ctx->house_shop_cursor = (uint8_t)((ctx->house_shop_cursor + 1U) % 5U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        return;
    }
    if (input_just_pressed(in, BTN_B) || input_just_pressed(in, BTN_START)) {
        ctx->app_mode = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
        return;
    }
    if (!input_just_pressed(in, BTN_A)) {
        return;
    }
    if (ctx->house_shop_cursor >= 4U) {
        ctx->app_mode = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
        return;
    }

    {
        uint8_t slot = ctx->house_shop_cursor;
        uint8_t *tier = &ctx->house_bed_tier;
        if (slot == 1U)      { tier = &ctx->house_rug_style; }
        else if (slot == 2U) { tier = &ctx->house_wall_style; }
        else if (slot == 3U) { tier = &ctx->house_lantern_col; }

        if (*tier >= 3U) {
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
            ctx->app_mode = APP_MODE_PLAY;
            sim_open_dialogue(ctx, "Already upgraded to max tier!");
        } else {
            uint16_t cost = k_house_costs[slot][*tier];
            if (sim_spend_gems(ctx, pidx, cost)) {
                (*tier)++;
                ctx->save_dirty = 1U;
                sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_GEM_PICKUP,
                               sim_pan_for_player(ctx, pidx), 220U, 0U);
                ctx->app_mode = APP_MODE_PLAY;
                sim_open_dialogue(ctx, k_house_msgs[slot]);
            } else {
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
                ctx->app_mode = APP_MODE_PLAY;
                sim_open_dialogue(ctx, "Need more gems for that home upgrade.");
            }
        }
    }
}

static void sim_tick_restore(EngineContext *ctx) {
    static const uint16_t k_restore_costs[5] = { 150U, 250U, 350U, 450U, 750U };
    static const char *const k_restore_msgs[5] = {
        "Square Fountain restored! Village shines brighter.",
        "Lantern Walk lit! Warm dusk light across town.",
        "Grand Market open! Caravan sells fetch more gold.",
        "Festival Banners hung! +20% Gym Boss scores.",
        "Village Crown monument built! Legend of the valley!"
    };
    PlayerInputState *in = &ctx->inputs[0];
    uint8_t pidx = (ctx->shop_player_idx < ctx->local_players) ? ctx->shop_player_idx : 0U;

    if (input_just_pressed(in, BTN_UP)) {
        ctx->restore_cursor = (uint8_t)((ctx->restore_cursor + 5U) % 6U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        return;
    }
    if (input_just_pressed(in, BTN_DOWN)) {
        ctx->restore_cursor = (uint8_t)((ctx->restore_cursor + 1U) % 6U);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        return;
    }
    if (input_just_pressed(in, BTN_B) || input_just_pressed(in, BTN_START)) {
        ctx->app_mode = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
        return;
    }
    if (!input_just_pressed(in, BTN_A)) {
        return;
    }
    if (ctx->restore_cursor >= 5U) {
        ctx->app_mode = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
        return;
    }

    {
        uint8_t idx = ctx->restore_cursor;
        uint8_t bit = (uint8_t)(1U << idx);
        if ((ctx->village_projects & bit) != 0U) {
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
            ctx->app_mode = APP_MODE_PLAY;
            sim_open_dialogue(ctx, "That restoration project is already funded!");
        } else if (sim_spend_gems(ctx, pidx, k_restore_costs[idx])) {
            ctx->village_projects = (uint8_t)(ctx->village_projects | bit);
            ctx->save_dirty = 1U;
            sim_emit_audio(ctx, AUD_CMD_TRIGGER_FANFARE, (idx == 4U) ? 3U : 2U, 0U, 0U, 0U);
            ctx->app_mode = APP_MODE_PLAY;
            sim_open_dialogue(ctx, k_restore_msgs[idx]);
        } else {
            sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
            ctx->app_mode = APP_MODE_PLAY;
            sim_open_dialogue(ctx, "Need more gems to fund this project.");
        }
    }
}

static void sim_tick_museum(EngineContext *ctx) {
    PlayerInputState *in = &ctx->inputs[0];
    if (input_just_pressed(in, BTN_A) || input_just_pressed(in, BTN_B) ||
        input_just_pressed(in, BTN_START)) {
        ctx->app_mode = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
    }
}

static void sim_tick_hub_menu(EngineContext *ctx) {
    PlayerInputState *in = &ctx->inputs[0];
    uint8_t count = (ctx->hub_kind == 2U) ? 3U : 5U;

    if (input_just_pressed(in, BTN_UP)) {
        ctx->hub_cursor = (uint8_t)((ctx->hub_cursor + count - 1U) % count);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        return;
    }
    if (input_just_pressed(in, BTN_DOWN)) {
        ctx->hub_cursor = (uint8_t)((ctx->hub_cursor + 1U) % count);
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CURSOR, 0U, 0U, 0U);
        return;
    }
    if (input_just_pressed(in, BTN_B) || input_just_pressed(in, BTN_START)) {
        ctx->app_mode = APP_MODE_PLAY;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CANCEL, 0U, 0U, 0U);
        return;
    }
    if (!input_just_pressed(in, BTN_A)) {
        return;
    }

    if (ctx->hub_kind == 2U) {
        /* Restaurant Games: 0=Tavern Dice, 1=Spin-a-Wheel, 2=Leave */
        if (ctx->hub_cursor == 0U) {
            ctx->mini_kind   = 2U;
            ctx->mini_phase  = 0U;
            ctx->mini_score  = 0U;
            ctx->mini_cursor = 0U;
            ctx->mini_target = 0U;
            ctx->app_mode    = APP_MODE_MINIGAME;
        } else if (ctx->hub_cursor == 1U) {
            ctx->mini_kind        = 3U;
            ctx->wheel_pick       = 1U;
            ctx->wheel_pos        = 0U;
            ctx->wheel_stake_idx  = 0U;
            ctx->wheel_spin_ticks = 0U;
            ctx->app_mode         = APP_MODE_MINIGAME;
        } else {
            ctx->app_mode = APP_MODE_PLAY;
        }
    } else {
        /* Community Hall: 0=Caravan Trade, 1=Restoration, 2=Sky-Skiff, 3=Museum, 4=Leave */
        if (ctx->hub_cursor == 0U) {
            ctx->trade_cursor = 0U;
            ctx->app_mode     = APP_MODE_TRADE;
        } else if (ctx->hub_cursor == 1U) {
            ctx->restore_cursor = 0U;
            ctx->app_mode       = APP_MODE_RESTORE;
        } else if (ctx->hub_cursor == 2U) {
            uint8_t si;
            ctx->mini_kind = 4U;
            ctx->sh_px     = 80U;
            ctx->sh_bx     = 0U;
            ctx->sh_by     = 0U;
            ctx->sh_cd     = 0U;
            ctx->sh_wave   = 1U;
            ctx->sh_lives  = 3U;
            ctx->sh_score  = 0U;
            for (si = 0U; si < 6U; si++) {
                ctx->sh_ex[si] = 0U;
                ctx->sh_ey[si] = 0U;
            }
            ctx->app_mode = APP_MODE_MINIGAME;
        } else if (ctx->hub_cursor == 3U) {
            ctx->app_mode = APP_MODE_MUSEUM;
        } else {
            ctx->app_mode = APP_MODE_PLAY;
        }
    }
    sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
}

/* =========================================================================
 * Public API Implementation
 * ========================================================================= */
bool engine_init(
    EngineContext *ctx,
    uint8_t *memory_block,
    size_t block_size,
    const RendererVTable *renderer,
    void *render_mem,
    struct AssetManager *assets,
    void *audio_mem
) {
    size_t min_headless = ARENA_PERMANENT_BYTES + ARENA_SESSION_BYTES + ARENA_SCRATCH_BYTES;
    size_t offset = 0U;
    uint8_t i;

    if (ctx == NULL || memory_block == NULL || block_size < min_headless) {
        return false;
    }

    memset(ctx, 0, sizeof(*ctx));

    arena_init(&ctx->permanent_arena, memory_block + offset, ARENA_PERMANENT_BYTES);
    offset += ARENA_PERMANENT_BYTES;
    arena_init(&ctx->session_arena, memory_block + offset, ARENA_SESSION_BYTES);
    offset += ARENA_SESSION_BYTES;

    if (block_size >= ARENA_TOTAL_TIER1_BYTES) {
        arena_init(&ctx->media_arena, memory_block + offset, ARENA_MEDIA_BYTES);
        offset += ARENA_MEDIA_BYTES;
        arena_init(&ctx->scratch_arena, memory_block + offset, ARENA_SCRATCH_BYTES);
    } else {
        size_t media_cap = block_size - min_headless;
        arena_init(&ctx->media_arena, memory_block + offset, media_cap);
        offset += media_cap;
        arena_init(&ctx->scratch_arena, memory_block + offset, ARENA_SCRATCH_BYTES);
    }

    ctx->day_number         = 1U;
    ctx->world_minute       = DAY_START_MINUTE;
    ctx->app_mode           = APP_MODE_TITLE;
    ctx->local_players      = 1U;
    ctx->active_music_zone  = ZONE_VILLAGE;
    ctx->active_music_space = SPACE_OUTDOOR;
    ctx->noise_room_id      = 0xFFU;

    for (i = 0U; i < MAX_ACTIVE_ROOMS; i++) {
        sim_init_room_instance(ctx, i);
    }
    for (i = 0U; i < MAX_LOCAL_PLAYERS; i++) {
        sim_init_default_profile(&ctx->profiles[i], i);
        ctx->inputs[i].triggered_dash_dir = DIR_NONE;
        ctx->inputs[i].last_axis_dir      = DIR_NONE;
        ctx->inputs[i].last_tap_dir       = DIR_NONE;
        ctx->viewports[i].player_id       = i;
    }

    sim_load_primary_profile(ctx);

    for (i = 0U; i < MAX_TOTAL_NPCS; i++) {
        ctx->npcs_rt[i].npc_id         = i;
        ctx->npcs_rt[i].assigned_owner = 0xFFU;
        sim_sync_npc_to_schedule(ctx, i, true);
    }

    {
        const RomMapTemplate *vmap = sim_room_map(ctx, ROOM_ID_VILLAGE);
        sim_spawn_player_actor(ctx, 0U, ROOM_ID_VILLAGE,
                               (int16_t)(vmap != NULL ? vmap->spawn_x : 8U),
                               (int16_t)(vmap != NULL ? vmap->spawn_y : 8U),
                               vmap != NULL ? vmap->spawn_z : 0U,
                               DIR_SOUTH);
    }

    ctx->renderer   = renderer;
    ctx->render_mem = render_mem;
    ctx->assets     = assets;
    ctx->audio_mem  = audio_mem;
    ctx->sim_view.ctx           = ctx;
    ctx->sim_view.av_sync       = &ctx->av_sync;
    ctx->sim_view.frame_counter = 0U;

    sim_emit_audio(ctx, AUD_CMD_SET_MAJOR_ZONE, ZONE_VILLAGE, SPACE_OUTDOOR, 0U, 0U);
    sim_emit_audio(ctx, AUD_CMD_SET_TIME_PHASE, 0U, 0U, 0U, 0U);
    return true;
}

void sim_configure_viewports(EngineContext *ctx, int16_t screen_w, int16_t screen_h) {
    int16_t w = (screen_w > 0) ? screen_w : 1;
    int16_t h = (screen_h > 0) ? screen_h : 1;
    int16_t hw = (int16_t)(w / 2);
    int16_t hh = (int16_t)(h / 2);
    uint8_t i;

    if (ctx == NULL) {
        return;
    }
    for (i = 0U; i < MAX_LOCAL_PLAYERS; i++) {
        ctx->viewports[i].player_id = i;
        ctx->viewports[i].room_id   = ctx->players[i].room_id;
    }

    if (ctx->local_players <= 1U) {
        ctx->viewports[0].rect.clip_x0 = 0;
        ctx->viewports[0].rect.clip_y0 = 0;
        ctx->viewports[0].rect.clip_x1 = w;
        ctx->viewports[0].rect.clip_y1 = h;
    } else if (ctx->local_players == 2U) {
        if (w >= h) {
            ctx->viewports[0].rect.clip_x0 = 0;
            ctx->viewports[0].rect.clip_y0 = 0;
            ctx->viewports[0].rect.clip_x1 = hw;
            ctx->viewports[0].rect.clip_y1 = h;
            ctx->viewports[1].rect.clip_x0 = hw;
            ctx->viewports[1].rect.clip_y0 = 0;
            ctx->viewports[1].rect.clip_x1 = w;
            ctx->viewports[1].rect.clip_y1 = h;
        } else {
            ctx->viewports[0].rect.clip_x0 = 0;
            ctx->viewports[0].rect.clip_y0 = 0;
            ctx->viewports[0].rect.clip_x1 = w;
            ctx->viewports[0].rect.clip_y1 = hh;
            ctx->viewports[1].rect.clip_x0 = 0;
            ctx->viewports[1].rect.clip_y0 = hh;
            ctx->viewports[1].rect.clip_x1 = w;
            ctx->viewports[1].rect.clip_y1 = h;
        }
    } else if (ctx->local_players == 3U) {
        ctx->viewports[0].rect.clip_x0 = 0;
        ctx->viewports[0].rect.clip_y0 = 0;
        ctx->viewports[0].rect.clip_x1 = hw;
        ctx->viewports[0].rect.clip_y1 = hh;
        ctx->viewports[1].rect.clip_x0 = hw;
        ctx->viewports[1].rect.clip_y0 = 0;
        ctx->viewports[1].rect.clip_x1 = w;
        ctx->viewports[1].rect.clip_y1 = hh;
        ctx->viewports[2].rect.clip_x0 = 0;
        ctx->viewports[2].rect.clip_y0 = hh;
        ctx->viewports[2].rect.clip_x1 = w;
        ctx->viewports[2].rect.clip_y1 = h;
    } else {
        ctx->viewports[0].rect.clip_x0 = 0;
        ctx->viewports[0].rect.clip_y0 = 0;
        ctx->viewports[0].rect.clip_x1 = hw;
        ctx->viewports[0].rect.clip_y1 = hh;
        ctx->viewports[1].rect.clip_x0 = hw;
        ctx->viewports[1].rect.clip_y0 = 0;
        ctx->viewports[1].rect.clip_x1 = w;
        ctx->viewports[1].rect.clip_y1 = hh;
        ctx->viewports[2].rect.clip_x0 = 0;
        ctx->viewports[2].rect.clip_y0 = hh;
        ctx->viewports[2].rect.clip_x1 = hw;
        ctx->viewports[2].rect.clip_y1 = h;
        ctx->viewports[3].rect.clip_x0 = hw;
        ctx->viewports[3].rect.clip_y0 = hh;
        ctx->viewports[3].rect.clip_x1 = w;
        ctx->viewports[3].rect.clip_y1 = h;
    }
}

void engine_set_local_players(EngineContext *ctx, uint8_t count) {
    int16_t max_w = 0;
    int16_t max_h = 0;
    uint8_t i;

    if (ctx == NULL) {
        return;
    }
    if (count < 1U) { count = 1U; }
    if (count > MAX_LOCAL_PLAYERS) { count = MAX_LOCAL_PLAYERS; }

    /* Infer existing display bounds from active viewports (zero hardcoded pixels) */
    for (i = 0U; i < ctx->local_players; i++) {
        if (ctx->viewports[i].rect.clip_x1 > max_w) {
            max_w = ctx->viewports[i].rect.clip_x1;
        }
        if (ctx->viewports[i].rect.clip_y1 > max_h) {
            max_h = ctx->viewports[i].rect.clip_y1;
        }
    }

    ctx->local_players = count;
    for (i = 0U; i < MAX_LOCAL_PLAYERS; i++) {
        if (i < count) {
            if ((ctx->players[i].actor_flags & AFLAG_ACTIVE) == 0U) {
                int16_t sx = (int16_t)(ctx->players[0].tile_x + (int16_t)(i & 1U));
                int16_t sy = (int16_t)(ctx->players[0].tile_y + (int16_t)(i >> 1));
                int16_t wx = sx, wy = sy;
                sim_find_nearest_walkable(ctx, ctx->players[0].room_id, sx, sy,
                                          ctx->players[0].elevation_z, &wx, &wy);
                sim_spawn_player_actor(ctx, i, ctx->players[0].room_id,
                                       wx, wy, ctx->players[0].elevation_z, DIR_SOUTH);
            }
        } else {
            ctx->players[i].actor_flags = 0U;
        }
    }

    if (max_w > 0 && max_h > 0) {
        sim_configure_viewports(ctx, max_w, max_h);
    }
}

void sim_start_new_game(EngineContext *ctx, uint8_t player_count) {
    const RomMapTemplate *vmap;
    uint8_t i;
    if (ctx == NULL) {
        return;
    }
    if (player_count < 1U) { player_count = 1U; }
    if (player_count > MAX_LOCAL_PLAYERS) { player_count = MAX_LOCAL_PLAYERS; }

    ctx->app_mode      = APP_MODE_PLAY;
    ctx->menu_cursor   = 0U;
    ctx->dialogue.active = 0U;
    ctx->world_minute  = DAY_START_MINUTE;
    ctx->clock_sub_ticks = 0U;
    ctx->bell_rung_mask  = 0U;

    vmap = sim_room_map(ctx, ROOM_ID_VILLAGE);
    for (i = 0U; i < player_count; i++) {
        int16_t sx = (int16_t)((vmap != NULL ? vmap->spawn_x : 8U) + (i & 1U));
        int16_t sy = (int16_t)((vmap != NULL ? vmap->spawn_y : 8U) + (i >> 1));
        sim_spawn_player_actor(ctx, i, ROOM_ID_VILLAGE, sx, sy,
                               vmap != NULL ? vmap->spawn_z : 0U, DIR_SOUTH);
    }
    engine_set_local_players(ctx, player_count);
    sim_spawn_dungeon_floor(ctx, ROOM_ID_DUNGEON_F1, 1U);
    sim_update_music_bed(ctx);
}

void sim_get_actor_world_pos(const Actor *a, int32_t *out_wx, int32_t *out_wy) {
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

bool sim_check_tile_collision(
    const EngineContext *ctx,
    uint8_t room_id,
    int16_t x,
    int16_t y,
    uint8_t z
) {
    const RomMapTemplate *map;
    if (ctx == NULL || room_id >= MAX_ACTIVE_ROOMS) {
        return true;
    }
    map = sim_room_map(ctx, room_id);
    if (map == NULL) {
        return true;
    }
    return !room_is_tile_walkable(map, &ctx->rooms[room_id], g_tile_defs, x, y, z);
}

void sim_apply_noise(
    EngineContext *ctx,
    uint8_t room_id,
    int16_t x,
    int16_t y,
    uint8_t radius
) {
    if (ctx == NULL || radius == 0U) {
        return;
    }
    ctx->noise_room_id = room_id;
    ctx->noise_x       = x;
    ctx->noise_y       = y;
    ctx->noise_radius  = radius;
    ctx->noise_timer   = 20U;
}

void sim_open_dialogue(EngineContext *ctx, const char *text) {
    size_t len = 0U;
    if (ctx == NULL || text == NULL) {
        return;
    }
    sim_copy_str(ctx->dialogue.text, sizeof(ctx->dialogue.text), text);
    while (len < sizeof(ctx->dialogue.text) && ctx->dialogue.text[len] != '\0') {
        len++;
    }
    ctx->dialogue.active      = 1U;
    ctx->dialogue.char_count  = 0U;
    ctx->dialogue.total_len   = (uint8_t)len;
    ctx->dialogue.timer_accum = 0U;
}

void sim_enter_room(
    EngineContext *ctx,
    uint8_t player_idx,
    uint8_t dst_room_id,
    int16_t dst_x,
    int16_t dst_y,
    uint8_t dst_z,
    uint8_t dst_dir,
    bool is_major_zone
) {
    Actor *p;
    const RomMapTemplate *dmap;
    uint8_t i;

    if (ctx == NULL || player_idx >= MAX_LOCAL_PLAYERS || dst_room_id >= MAX_ACTIVE_ROOMS) {
        return;
    }
    p    = &ctx->players[player_idx];
    dmap = sim_room_map(ctx, dst_room_id);
    if (dmap == NULL) {
        return;
    }

    p->room_id       = dst_room_id;
    p->elevation_z   = dst_z;
    p->tile_x        = dst_x;
    p->tile_y        = dst_y;
    p->prev_tile_x   = dst_x;
    p->prev_tile_y   = dst_y;
    p->facing_dir    = (dst_dir < 4U) ? dst_dir : DIR_SOUTH;
    p->step_progress = 0U;
    p->buffered_dir  = DIR_NONE;
    p->state         = STATE_IDLE;
    ctx->viewports[player_idx].room_id = dst_room_id;

    if (dmap->is_dungeon != 0U) {
        bool has_enemy = false;
        for (i = 0U; i < MAX_ENEMIES; i++) {
            if ((ctx->enemies[i].actor_flags & AFLAG_ACTIVE) != 0U &&
                ctx->enemies[i].room_id == dst_room_id) {
                has_enemy = true;
                break;
            }
        }
        if (ctx->rooms[dst_room_id].day_stamp != ctx->day_number || !has_enemy) {
            sim_spawn_dungeon_floor(ctx, dst_room_id, 1U);
        }
        sim_update_fog_for_player(ctx, player_idx);
    } else if (dst_room_id == ROOM_ID_GYM) {
        sim_spawn_gym_boss(ctx);
    }

    if (is_major_zone) {
        ctx->music_hysteresis_ticks = 0U;
    }
    sim_update_music_bed(ctx);
}

void sim_spawn_dungeon_floor(EngineContext *ctx, uint8_t room_id, uint8_t floor_num) {
    RoomInstance *r;
    const RomMapTemplate *map;
    uint8_t i;
    uint8_t slot = 0U;
    uint8_t stalker_count;
    uint8_t mob_count;
    uint32_t seed;

    if (ctx == NULL || room_id >= MAX_ACTIVE_ROOMS) {
        return;
    }
    r   = &ctx->rooms[room_id];
    map = sim_room_map(ctx, room_id);
    if (map == NULL) {
        return;
    }

    if (r->day_stamp != ctx->day_number) {
        sim_init_room_instance(ctx, room_id);
    }

    /* Clear old entities for this room */
    for (i = 0U; i < MAX_ENEMIES; i++) {
        if (ctx->enemies[i].room_id == room_id) {
            ctx->enemies[i].actor_flags = 0U;
        }
    }
    for (i = 0U; i < MAX_TRAPS; i++) {
        if (ctx->traps[i].room_id == room_id) {
            ctx->traps[i].active = 0U;
        }
    }
    for (i = 0U; i < MAX_LOOT_PILES; i++) {
        if (ctx->loot[i].room_id == room_id) {
            ctx->loot[i].active = 0U;
        }
    }

    seed = sim_hash_u32((uint32_t)ctx->day_number * 97U +
                        (uint32_t)floor_num * 31U + (uint32_t)room_id * 13U);

    /* Use authored ROM spawn placements when available on Floor 1 */
    if (floor_num == 1U) {
        uint8_t auth_count = 0U;
        const DungeonSpawnDef *defs = world_get_dungeon_spawns(map->template_id, &auth_count);
        if (defs != NULL && auth_count > 0U) {
            for (i = 0U; i < auth_count; i++) {
                const DungeonSpawnDef *d = &defs[i];
                while (slot < MAX_ENEMIES && (ctx->enemies[slot].actor_flags & AFLAG_ACTIVE) != 0U) {
                    slot++;
                }
                if (slot >= MAX_ENEMIES) {
                    break;
                }
                {
                    Actor *en = &ctx->enemies[slot++];
                    uint8_t hp = 60U;
                    uint8_t flags = AFLAG_ACTIVE;
                    if (d->actor_kind == ACTOR_MOB) {
                        hp = (d->subtype == MOB_SLIME) ? 4U :
                             ((d->subtype == MOB_SCARAB) ? 3U :
                              ((d->subtype == MOB_BAT) ? 2U : 8U));
                        if (d->subtype == MOB_BONE_GUARD) {
                            flags = (uint8_t)(flags | AFLAG_SHIELD);
                        }
                    }
                    memset(en, 0, sizeof(*en));
                    en->entity_id     = (uint16_t)(300U + slot);
                    en->kind          = d->actor_kind;
                    en->room_id       = room_id;
                    en->elevation_z   = d->elevation_z;
                    en->tile_x        = (int16_t)d->tile_x;
                    en->tile_y        = (int16_t)d->tile_y;
                    en->prev_tile_x   = en->tile_x;
                    en->prev_tile_y   = en->tile_y;
                    en->target_x      = en->tile_x;
                    en->target_y      = en->tile_y;
                    en->facing_dir    = (d->facing_dir < 4U) ? d->facing_dir : DIR_SOUTH;
                    en->hp            = hp;
                    en->max_hp        = hp;
                    en->owner_id      = 0xFFU;
                    en->revive_target = 0xFFU;
                    en->palette_id    = (d->actor_kind == ACTOR_STALKER) ?
                                        (uint8_t)(12U + d->subtype) : d->subtype;
                    en->actor_flags   = flags;
                    sim_set_ai(en, AI_PATROL, d->subtype);
                }
            }
            return;
        }
    }

    /* Floors 1-3: 2 Stalkers; Floor 4+: 3 Stalkers */
    stalker_count = (floor_num >= 4U) ? 3U : 2U;
    for (i = 0U; i < stalker_count; i++) {
        while (slot < MAX_ENEMIES && (ctx->enemies[slot].actor_flags & AFLAG_ACTIVE) != 0U) {
            slot++;
        }
        if (slot >= MAX_ENEMIES) {
            break;
        }
        {
            uint32_t h = sim_hash_u32(seed + (uint32_t)i * 71U);
            int16_t rx = (int16_t)(4U + (h % (map->width > 8U ? (uint32_t)(map->width - 8U) : 1U)));
            int16_t ry = (int16_t)(4U + ((h >> 8) % (map->height > 8U ? (uint32_t)(map->height - 8U) : 1U)));
            int16_t sx = rx, sy = ry;
            Actor *s = &ctx->enemies[slot++];
            sim_find_nearest_walkable(ctx, room_id, rx, ry, map->spawn_z, &sx, &sy);
            if (sim_manhattan(sx, sy, (int16_t)map->spawn_x, (int16_t)map->spawn_y) < 7U) {
                sim_find_nearest_walkable(ctx, room_id,
                                          (int16_t)(map->width - 5U),
                                          (int16_t)(map->height - 5U),
                                          map->spawn_z, &sx, &sy);
            }
            memset(s, 0, sizeof(*s));
            s->entity_id   = (uint16_t)(300U + slot);
            s->kind        = ACTOR_STALKER;
            s->room_id     = room_id;
            s->elevation_z = map->spawn_z;
            s->tile_x      = sx;
            s->tile_y      = sy;
            s->prev_tile_x = sx;
            s->prev_tile_y = sy;
            s->target_x    = sx;
            s->target_y    = sy;
            s->facing_dir  = DIR_SOUTH;
            s->hp          = 60U;
            s->max_hp      = 60U;
            s->owner_id    = 0xFFU;
            s->revive_target = 0xFFU;
            s->palette_id  = (uint8_t)(12U + i);
            s->actor_flags = AFLAG_ACTIVE;
            sim_set_ai(s, AI_PATROL, i);
        }
    }

    /* Minor dungeon mobs with floor scaling (+1 HP per 3 floors, cap 2x) */
    mob_count = (uint8_t)(6U + (floor_num > 4U ? 4U : floor_num));
    for (i = 0U; i < mob_count; i++) {
        while (slot < MAX_ENEMIES && (ctx->enemies[slot].actor_flags & AFLAG_ACTIVE) != 0U) {
            slot++;
        }
        if (slot >= MAX_ENEMIES) {
            break;
        }
        {
            uint32_t h = sim_hash_u32(seed + 500U + (uint32_t)i * 43U);
            uint8_t mtype = (uint8_t)(h & 3U);
            uint8_t base_hp = (mtype == MOB_SLIME) ? 4U :
                              ((mtype == MOB_SCARAB) ? 3U :
                               ((mtype == MOB_BAT) ? 2U : 8U));
            uint8_t bonus = (floor_num >= 4U) ? (uint8_t)((floor_num - 1U) / 3U) : 0U;
            uint8_t hp = (uint8_t)(base_hp + bonus);
            int16_t rx = (int16_t)(2U + (h % (map->width > 4U ? (uint32_t)(map->width - 4U) : 1U)));
            int16_t ry = (int16_t)(2U + ((h >> 8) % (map->height > 4U ? (uint32_t)(map->height - 4U) : 1U)));
            int16_t mx = rx, my = ry;
            Actor *m = &ctx->enemies[slot++];
            if (hp > (uint8_t)(base_hp * 2U)) {
                hp = (uint8_t)(base_hp * 2U);
            }
            sim_find_nearest_walkable(ctx, room_id, rx, ry, map->spawn_z, &mx, &my);
            memset(m, 0, sizeof(*m));
            m->entity_id   = (uint16_t)(400U + slot);
            m->kind        = ACTOR_MOB;
            m->room_id     = room_id;
            m->elevation_z = map->spawn_z;
            m->tile_x      = mx;
            m->tile_y      = my;
            m->prev_tile_x = mx;
            m->prev_tile_y = my;
            m->facing_dir  = (uint8_t)((h >> 16) & 3U);
            m->hp          = hp;
            m->max_hp      = hp;
            m->owner_id    = 0xFFU;
            m->revive_target = 0xFFU;
            m->actor_flags = (uint8_t)(AFLAG_ACTIVE | ((mtype == MOB_BONE_GUARD) ? AFLAG_SHIELD : 0U));
            sim_set_ai(m, AI_PATROL, mtype);
        }
    }
}

void sim_trigger_midnight_rollover(EngineContext *ctx) {
    const RomMapTemplate *vmap;
    uint8_t i;

    if (ctx == NULL) {
        return;
    }

    ctx->day_number++;
    ctx->world_minute    = DAY_START_MINUTE;
    ctx->clock_sub_ticks = 0U;
    ctx->bell_rung_mask  = 0U;

    /* Reset dungeon room deltas cleanly for Day N+1 */
    for (i = 0U; i < MAX_ACTIVE_ROOMS; i++) {
        const RomMapTemplate *map = sim_room_map(ctx, i);
        if (map != NULL && map->is_dungeon != 0U) {
            sim_init_room_instance(ctx, i);
            sim_spawn_dungeon_floor(ctx, i, 1U);
        }
    }

    /* ZERO-PENALTY: 100% of unbanked loot banked, all players wake safe at home */
    vmap = sim_room_map(ctx, ROOM_ID_VILLAGE);
    for (i = 0U; i < ctx->local_players; i++) {
        uint32_t total = (uint32_t)ctx->profiles[i].gems_banked +
                         (uint32_t)ctx->profiles[i].gems_unbanked;
        ctx->profiles[i].gems_banked   = (total > 65000U) ? 65000U : (uint16_t)total;
        ctx->profiles[i].gems_unbanked = 0U;
        ctx->profiles[i].active_soup   = 0U;
        ctx->profiles[i].soup_charges  = 0U;
        ctx->players[i].hp             = ctx->players[i].max_hp;
        ctx->players[i].state          = STATE_IDLE;
        ctx->players[i].state_timer    = 0U;
        sim_enter_room(ctx, i, ROOM_ID_VILLAGE,
                       (int16_t)((vmap != NULL ? vmap->spawn_x : 8U) + (i & 1U)),
                       (int16_t)((vmap != NULL ? vmap->spawn_y : 8U) + (i >> 1)),
                       vmap != NULL ? vmap->spawn_z : 0U,
                       DIR_SOUTH, true);
    }

    ctx->save_dirty = 1U;
    sim_save_active_profiles(ctx);
    sim_emit_audio(ctx, AUD_CMD_SET_TIME_PHASE, 0U, 0U, 0U, 0U);
    sim_emit_audio(ctx, AUD_CMD_PLAY_SFX, SFX_BELL_TOLL, 128U, 220U, 0U);
    sim_open_dialogue(ctx, "Dawn breaks. You wake safe with all your loot.");
}

void sim_tick_60hz(EngineContext *ctx) {
    uint8_t i;
    if (ctx == NULL) {
        return;
    }

    ctx->sim_tick_count++;
    if (ctx->av_sync.impact_flash > 16U) {
        ctx->av_sync.impact_flash = (uint8_t)(ctx->av_sync.impact_flash - 16U);
    } else {
        ctx->av_sync.impact_flash = 0U;
    }

    if (ctx->app_mode == APP_MODE_TITLE) {
        sim_tick_title(ctx);
        return;
    }
    if (ctx->app_mode == APP_MODE_CUSTOMIZE) {
        sim_tick_customize(ctx);
        return;
    }
    if (ctx->app_mode == APP_MODE_MENU) {
        sim_tick_menu(ctx);
        return;
    }
    if (ctx->app_mode == APP_MODE_SHOP) {
        sim_tick_shop(ctx);
        return;
    }
    if (ctx->app_mode == APP_MODE_FISHING) {
        sim_tick_fishing(ctx);
        return;
    }
    if (ctx->app_mode == APP_MODE_BARREL) {
        sim_tick_barrel(ctx);
        return;
    }
    if (ctx->app_mode == APP_MODE_TRADE) {
        sim_tick_trade(ctx);
        return;
    }
    if (ctx->app_mode == APP_MODE_MINIGAME) {
        sim_tick_minigame(ctx);
        return;
    }
    if (ctx->app_mode == APP_MODE_CUTSCENE) {
        sim_tick_cutscene(ctx);
        return;
    }
    if (ctx->app_mode == APP_MODE_LOADING) {
        sim_tick_loading(ctx);
        return;
    }
    if (ctx->app_mode == APP_MODE_HOUSE_SHOP) {
        sim_tick_house_shop(ctx);
        return;
    }
    if (ctx->app_mode == APP_MODE_RESTORE) {
        sim_tick_restore(ctx);
        return;
    }
    if (ctx->app_mode == APP_MODE_MUSEUM) {
        sim_tick_museum(ctx);
        return;
    }
    if (ctx->app_mode == APP_MODE_HUB_MENU) {
        sim_tick_hub_menu(ctx);
        return;
    }
    if (ctx->anvil_buff_ticks > 0U) {
        ctx->anvil_buff_ticks--;
    }
    if (ctx->barrel_anim_timer > 0U) {
        ctx->barrel_anim_timer--;
    }
    if (ctx->barrel_heal_cd > 0U) {
        ctx->barrel_heal_cd--;
    }

    /* Active dialogue: silent reveal (zero talking blips) */
    if (ctx->dialogue.active != 0U) {
        PlayerInputState *in = &ctx->inputs[0];
        if (ctx->dialogue.char_count < ctx->dialogue.total_len) {
            uint16_t next = (uint16_t)ctx->dialogue.char_count + 2U;
            ctx->dialogue.char_count = (next > ctx->dialogue.total_len) ?
                                       ctx->dialogue.total_len : (uint8_t)next;
        }
        if (input_just_pressed(in, BTN_A) || input_just_pressed(in, BTN_B)) {
            if (ctx->dialogue.char_count < ctx->dialogue.total_len) {
                ctx->dialogue.char_count = ctx->dialogue.total_len;
            } else {
                ctx->dialogue.active = 0U;
                sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
            }
        }
        return;
    }

    /* Start toggles Pause/Menu; Select toggles split-screen player count quick-cycle */
    if (input_just_pressed(&ctx->inputs[0], BTN_START)) {
        ctx->menu_cursor = 0U;
        ctx->app_mode = APP_MODE_MENU;
        sim_emit_audio(ctx, AUD_CMD_UI_FEEDBACK, SFX_UI_CONFIRM, 0U, 0U, 0U);
        return;
    }

    sim_update_day_clock(ctx);

    for (i = 0U; i < ctx->local_players; i++) {
        sim_update_player(ctx, i);
        sim_update_fog_for_player(ctx, i);
    }

    sim_update_enemies(ctx);
    sim_update_npcs(ctx);
    sim_update_world_entities(ctx);
    sim_update_music_bed(ctx);
    if (ctx->players[0].room_id == ROOM_ID_GYM) {
        uint8_t bi;
        for (bi = 0U; bi < MAX_ENEMIES; bi++) {
            if ((ctx->enemies[bi].actor_flags & AFLAG_ACTIVE) != 0U &&
                ctx->enemies[bi].kind == ACTOR_BOSS &&
                ctx->enemies[bi].room_id == ROOM_ID_GYM) {
                if (ctx->gym_fight_ticks < 65000U) {
                    ctx->gym_fight_ticks++;
                }
                break;
            }
        }
    }

    if (ctx->noise_timer > 0U) {
        ctx->noise_timer--;
    }

    /* Proximity ambience scan every 10 ticks (6 Hz) */
    ctx->ambience_tick++;
    if (ctx->ambience_tick >= 10U) {
        ctx->ambience_tick = 0U;
        sim_scan_ambience(ctx);
    }
}

void engine_step_frame(
    EngineContext *ctx,
    uint32_t dt_us,
    const uint16_t raw_pads[4],
    uint8_t active_pad_count
) {
    uint32_t ticks = 0U;
    uint8_t interp_alpha;
    uint8_t i;

    if (ctx == NULL) {
        return;
    }
    if (dt_us > 100000U) {
        dt_us = 100000U;
    }

    ctx->accumulator_us += dt_us;
    while (ctx->accumulator_us >= SIM_TICK_US && ticks < MAX_CATCHUP_TICKS) {
        if (ticks == 0U) {
            for (i = 0U; i < MAX_LOCAL_PLAYERS; i++) {
                uint16_t raw = (raw_pads != NULL && i < active_pad_count) ? raw_pads[i] : 0U;
                input_update_player(&ctx->inputs[i], raw);
            }
        } else {
            for (i = 0U; i < MAX_LOCAL_PLAYERS; i++) {
                ctx->inputs[i].prev_pad = ctx->inputs[i].curr_pad;
                ctx->inputs[i].triggered_dash_dir = DIR_NONE;
            }
        }
        ctx->accumulator_us -= SIM_TICK_US;
        sim_tick_60hz(ctx);
        ticks++;
    }

    /* Mandatory v1.1 fix: clamp residual accumulator so alpha never wraps uint8_t */
    if (ticks == MAX_CATCHUP_TICKS && ctx->accumulator_us >= SIM_TICK_US) {
        ctx->accumulator_us = SIM_TICK_US - 1U;
    }

    interp_alpha = (uint8_t)((ctx->accumulator_us * 255U) / SIM_TICK_US);

    /* Update camera viewports with smooth interpolated positions + shake */
    for (i = 0U; i < ctx->local_players; i++) {
        int32_t wx = 0;
        int32_t wy = 0;
        sim_get_actor_world_pos(&ctx->players[i], &wx, &wy);
        ctx->viewports[i].room_id = ctx->players[i].room_id;
        ctx->viewports[i].cam_wx  = wx;
        ctx->viewports[i].cam_wy  = wy;
        if (ctx->viewports[i].shake_ticks > 0U) {
            ctx->viewports[i].shake_ticks--;
        }
    }

    ctx->sim_view.frame_counter++;
    if (ctx->renderer != NULL && ctx->renderer->render_frame != NULL) {
        ctx->renderer->render_frame(
            ctx->render_mem,
            &ctx->sim_view,
            ctx->viewports,
            ctx->local_players,
            interp_alpha
        );
    }
}
