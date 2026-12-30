#ifndef RELIC_ENGINE_TYPES_H
#define RELIC_ENGINE_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "arena.h"

/* =========================================================================
 * Compile-Time Arena Ceilings (Tier 1 = 350 KB, Headless <= 128 KB)
 * ========================================================================= */
#define ARENA_PERMANENT_BYTES     (32U * 1024U)
#define ARENA_SESSION_BYTES       (54U * 1024U)
#define ARENA_MEDIA_BYTES         (248U * 1024U)
#define ARENA_SCRATCH_BYTES       (16U * 1024U)
#define ARENA_TOTAL_TIER1_BYTES   (ARENA_PERMANENT_BYTES + ARENA_SESSION_BYTES + \
                                   ARENA_MEDIA_BYTES + ARENA_SCRATCH_BYTES)

/* Fixed simulation timing & logical coordinate constants (zero pixel math!) */
#define SIM_TICK_US               16666U
#define MAX_CATCHUP_TICKS         4U
#define TILE_UNITS                256

/* Exact step math (v1.1 lock): STEP_MAX = 240 divides evenly for core speeds */
#define STEP_MAX                  240U
#define STEP_SPEED_WALK           20U  /* Exact 12 ticks/tile */
#define STEP_SPEED_DASH           40U  /* Exact  6 ticks/tile */
#define STEP_SPEED_STAIRS         15U  /* Exact 16 ticks/tile */
#define STEP_SPEED_PATROL         15U  /* Exact 16 ticks/tile */
#define STEP_SPEED_INVESTIGATE    19U  /* 13 ticks/tile */
#define STEP_SPEED_HUNT           24U  /* Exact 10 ticks/tile */

/* Combat, input, day/night & torch visibility constants */
#define INPUT_BUFFER_TICKS        4U
#define TAP_TO_TURN_TICKS         3U
#define DOUBLE_TAP_WINDOW_TICKS   12U  /* 200 ms */
#define DASH_COOLDOWN_TICKS       24U
#define HITSTOP_TICKS_DEFAULT     3U
#define POST_HIT_IFRAMES_TICKS    75U  /* 1.25 s */
#define HIT_FLASH_TICKS           2U
#define DOWNED_FORFEIT_TICKS      300U /* 5.0 s */
#define REVIVE_CHANNEL_TICKS      120U /* 2.0 s */
#define COMBO_ACTIVE_PHASE_START  48U
#define COMBO_ACTIVE_PHASE_END    144U
#define COMBO_1_TICKS             12U
#define COMBO_2_TICKS             13U
#define COMBO_3_TICKS             20U
#define DIG_TICKS                 16U
#define DODGE_TICKS               6U
#define DODGE_IFRAMES_TICKS       8U
#define DODGE_COOLDOWN_TICKS      30U
#define TORCH_RADIUS_BASE_TILES   7
#define TORCH_RADIUS_SERA_TILES   9

/* Day/Night cycle: 10 real-world min = 36,000 ticks (06:00 -> 00:00 = 1080 min) */
#define DAY_START_MINUTE          360U   /* 06:00 */
#define DUSK_START_MINUTE         1080U  /* 18:00 */
#define NIGHT_START_MINUTE        1320U  /* 22:00 */
#define DAY_END_MINUTE            1440U  /* 00:00 */

/* Hard pool capacities */
#define MAX_LOCAL_PLAYERS         4U
#define MAX_ACTIVE_ROOMS          7U
#define MAX_MAP_WIDTH             64U
#define MAX_MAP_HEIGHT            64U
#define MAX_DUNGEON_DIM           48U
#define MAX_DUNGEON_CELLS         (MAX_DUNGEON_DIM * MAX_DUNGEON_DIM) /* 2304 */
#define MAX_MAP_CELLS             (MAX_MAP_WIDTH * MAX_MAP_HEIGHT)     /* 4096 */
#define MAX_NAMED_NPCS            20U
#define MAX_AMBIENT_NPCS          12U
#define MAX_TOTAL_NPCS            (MAX_NAMED_NPCS + MAX_AMBIENT_NPCS)  /* 32 */
#define MAX_ENEMIES               32U
#define MAX_LOOT_PILES            32U
#define MAX_TRAPS                 8U
#define MAX_PARTICLES             64U
#define MAX_DAMAGED_TILES         32U
#define MAX_AUDIO_CMDS            128U
#define PLAYER_NAME_MAX           12U

/* Directions */
enum {
    DIR_NORTH = 0,
    DIR_EAST  = 1,
    DIR_SOUTH = 2,
    DIR_WEST  = 3,
    DIR_NONE  = 255
};

/* Actor kinds */
enum {
    ACTOR_PLAYER  = 0,
    ACTOR_NPC     = 1,
    ACTOR_STALKER = 2,
    ACTOR_MOB     = 3,
    ACTOR_BOSS    = 4,
    ACTOR_MINER   = 5
};

/* Actor states */
enum {
    STATE_IDLE       = 0,
    STATE_WALK       = 1,
    STATE_DASH       = 2,
    STATE_COMBO_1    = 3,
    STATE_COMBO_2    = 4,
    STATE_COMBO_3    = 5,
    STATE_DIG        = 6,
    STATE_DODGE      = 7,
    STATE_DOWNED     = 8,
    STATE_REVIVING   = 9,
    STATE_FAINTED    = 10,
    STATE_DRINK_SOUP = 11
};

/* Stalker subtypes & AI states */
enum {
    STALKER_HUNTER  = 0,
    STALKER_TRAPPER = 1,
    STALKER_LURKER  = 2
};

enum {
    AI_PATROL      = 0,
    AI_INVESTIGATE = 1,
    AI_HUNT        = 2,
    AI_STUNNED     = 3,
    AI_FOLLOW      = 4,
    AI_REVIVE      = 5,
    AI_SCHEDULE    = 6,
    AI_DIALOGUE    = 7
};

/* Minor Dungeon Mobs */
enum {
    MOB_SLIME      = 0,
    MOB_SCARAB     = 1,
    MOB_BAT        = 2,
    MOB_BONE_GUARD = 3
};

/* Room IDs */
enum {
    ROOM_ID_VILLAGE    = 0,
    ROOM_ID_DUNGEON_F1 = 1,
    ROOM_ID_TEMPLE     = 2,
    ROOM_ID_GYM        = 3,
    ROOM_ID_HOME       = 4,
    ROOM_ID_COMMUNITY  = 5,
    ROOM_ID_RESTAURANT = 6
};

/* Audio command types & zones */
typedef enum {
    AUD_CMD_NONE = 0,
    AUD_CMD_SET_MAJOR_ZONE,
    AUD_CMD_SET_ACOUSTIC_SPACE,
    AUD_CMD_SET_TIME_PHASE,
    AUD_CMD_SET_TENSION,
    AUD_CMD_UPDATE_AMBIENCE,
    AUD_CMD_PLAY_SFX,
    AUD_CMD_UI_FEEDBACK,
    AUD_CMD_TRIGGER_FANFARE
} AudioCmdType;

enum {
    ZONE_VILLAGE = 0,
    ZONE_TEMPLE  = 1,
    ZONE_DUNGEON = 2,
    ZONE_GYM     = 3
};

enum {
    SPACE_OUTDOOR       = 0,
    SPACE_WOOD_INTERIOR = 1,
    SPACE_STONE_CHAMBER = 2
};

enum {
    SFX_SWORD_1 = 0,
    SFX_SWORD_2,
    SFX_SWORD_3,
    SFX_HIT_IMPACT,
    SFX_DIG_EARTH,
    SFX_DIG_SANDSTONE,
    SFX_DIG_BASALT,
    SFX_DIG_UNBREAKABLE,
    SFX_GEM_PICKUP,
    SFX_FOOTSTEP,
    SFX_DOWNED_PULSE,
    SFX_FORFEIT_READY,
    SFX_REVIVE_COMPLETE,
    SFX_STALKER_ALERT,
    SFX_BELL_TOLL,
    SFX_UI_CONFIRM,
    SFX_UI_CANCEL,
    SFX_UI_CURSOR,
    SFX_PLAYER_HURT
};

/* Ambience emitters */
enum {
    AMB_RIVER   = 0,
    AMB_BREEZE  = 1,
    AMB_CRICKET = 2,
    AMB_FORGE   = 3,
    AMB_HEARTH  = 4,
    AMB_CAVERN  = 5
};

/* TileCell flag bits */
#define TILE_FLAG_ELEV_MASK    0x03U
#define TILE_FLAG_SOLID        (1U << 2)
#define TILE_FLAG_DIGGABLE     (1U << 3)
#define TILE_FLAG_STAIRS_UP    (1U << 4)
#define TILE_FLAG_STAIRS_DOWN  (1U << 5)
#define TILE_FLAG_CHEST        (1U << 6)
#define TILE_FLAG_DUG_OPEN     (1U << 7)

/* Tile material definitions (ROM lookup keyed by base_tile_id) */
#define TMAT_SOLID         (1U << 0)
#define TMAT_WATER         (1U << 1)
#define TMAT_FORGE         (1U << 2)
#define TMAT_SOUP_POT      (1U << 3)
#define TMAT_TORCH         (1U << 4)
#define TMAT_TALL_GRASS    (1U << 5)
#define TMAT_DOORWAY       (1U << 6)
#define TMAT_WALL_TALL     (1U << 7)
#define TMAT_DIGGABLE      (1U << 8)
#define TMAT_STAIRS_UP     (1U << 9)
#define TMAT_STAIRS_DOWN   (1U << 10)
#define TMAT_CHEST         (1U << 11)
#define TMAT_BRIDGE        (1U << 12)
#define TMAT_MIRROR        (1U << 13)
#define TMAT_SHOP_SMITH    (1U << 14)
#define TMAT_SHOP_TAILOR   (1U << 15)

/* Exact tile IDs shared by maps, renderer, and sim */
enum {
    TILE_VOID = 0,
    TILE_GRASS,
    TILE_GRASS_TALL,
    TILE_PATH,
    TILE_COBBLESTONE,
    TILE_WATER,
    TILE_CLIFF_WALL,
    TILE_STAIRS_N_UP,
    TILE_STAIRS_S_DOWN,
    TILE_HOUSE_WALL,
    TILE_HOUSE_ROOF,
    TILE_DOOR_TEMPLE,
    TILE_DOOR_DUNGEON_EXIT,
    TILE_DOOR_HOUSE,
    TILE_DOOR_SMITH,
    TILE_DOOR_GYM,
    TILE_BRIDGE_DECK,
    TILE_TORCH,
    TILE_FORGE,
    TILE_SOUP_POT,
    TILE_MIRROR,
    TILE_PILLAR,
    TILE_TREE,
    TILE_DUNG_FLOOR,
    TILE_DUNG_WALL,
    TILE_DUNG_EARTH,
    TILE_DUNG_SANDSTONE,
    TILE_DUNG_BASALT,
    TILE_DUNG_OBSIDIAN,
    TILE_DUNG_RUBBLE,
    TILE_CHEST_CLOSED,
    TILE_CHEST_OPEN,
    TILE_GYM_FLOOR,
    TILE_SIGNPOST,
    TILE_FLOWER,
    TILE_BARREL,
    TILE_LAVA,
    TILE_BED,
    TILE_WAGON,
    TILE_WOOD_FLOOR,
    TILE_BARN,
    TILE_MAT_COUNT
};

/* Core fixed-size tile cell: strictly 4 bytes */
typedef struct {
    uint16_t base_tile_id;
    uint8_t  flags;
    uint8_t  hp_and_variant;
} TileCell;

/* Static material properties in ROM */
typedef struct {
    uint16_t prop_flags;
    uint8_t  hardness_hits; /* 0 = not diggable, 255 = unbreakable */
    uint8_t  min_pick_tier; /* 1..4 */
    uint8_t  noise_radius;
    uint8_t  stair_dir;     /* Entry dir for stair up/down */
    uint8_t  gem_drop_base;
    uint8_t  reserved;
} TileMaterialDef;

/* Bridge overlay span allowing z=0 pass-under and z=1 pass-over */
typedef struct {
    uint8_t x0, y0, x1, y1;
    uint8_t lower_z;
    uint8_t upper_z;
    uint16_t deck_tile_id;
} BridgeSpan;

/* Warp/door portal inside ROM map */
typedef struct {
    uint8_t src_x, src_y;
    uint8_t dst_room_id;
    uint8_t dst_x, dst_y;
    uint8_t dst_z;
    uint8_t dst_dir;
    uint8_t is_major_zone;
} MapPortal;

/* Static ROM map template */
typedef struct {
    uint8_t           template_id;
    uint8_t           width;
    uint8_t           height;
    uint8_t           is_dungeon;
    uint8_t           default_zone;
    uint8_t           default_space;
    uint8_t           spawn_x;
    uint8_t           spawn_y;
    uint8_t           spawn_z;
    uint8_t           bridge_count;
    uint8_t           portal_count;
    uint8_t           chest_count;
    const TileCell   *cells;
    const BridgeSpan *bridges;
    const MapPortal  *portals;
} RomMapTemplate;

/* Unified Actor struct: strictly <= 48 bytes (exact 48 bytes!) */
typedef struct {
    uint16_t entity_id;
    uint8_t  kind;
    uint8_t  room_id;
    uint8_t  elevation_z;
    uint8_t  facing_dir;

    int16_t  tile_x;
    int16_t  tile_y;
    int16_t  prev_tile_x;
    int16_t  prev_tile_y;
    uint8_t  step_progress;           /* 240..0 (STEP_MAX down to 0) */
    uint8_t  step_speed;
    uint8_t  buffered_dir;            /* 4-frame input buffer */
    uint8_t  tap_turn_ticks;

    uint16_t anim_id;
    uint8_t  anim_phase;              /* 0..255 */
    uint8_t  hitstop_ticks;

    uint16_t sprite_asset_id;
    uint16_t tool_asset_id;
    uint8_t  palette_id;
    uint8_t  hp;
    uint8_t  max_hp;
    uint8_t  state;
    uint16_t state_timer;

    uint8_t  combo_step_and_queued;   /* bits 0-1 step, bits 2-3 queued */
    uint8_t  invuln_ticks;
    uint8_t  hit_flash_ticks;
    uint8_t  dash_cooldown;
    uint8_t  owner_id;                /* 0xFF = unowned */
    uint8_t  ai_state_and_kind;       /* bits 0-2 ai_state, bits 3-7 subtype */
    uint8_t  revive_target;           /* 0xFF = none */
    uint8_t  revive_progress;
    uint8_t  noise_cooldown;
    uint8_t  actor_flags;             /* bit 0 active, bit 1 facing_locked, bit 2 shield, bit 3 alert */
    int16_t  target_x;
    int16_t  target_y;
    uint16_t anim_ticks;
} Actor;

/* Partially damaged tile delta */
typedef struct {
    uint16_t tile_idx;
    uint8_t  hits_taken;
    uint8_t  reserved;
} DamagedTileEntry;

/* Compact mutable RoomInstance (< 1 KB per room!) */
typedef struct {
    uint8_t          room_id;
    uint8_t          template_id;
    uint16_t         day_stamp;
    uint8_t          instance_flags; /* bit 0 active, bit 1 expiring, bit 2 is_dungeon */
    uint8_t          width;
    uint8_t          height;
    uint8_t          default_space;
    uint8_t          dug_open[288];      /* 48*48 / 8 */
    uint8_t          explored[288];      /* 48*48 / 8 dimmed fog memory */
    uint8_t          chest_opened[32];   /* 256 chests max */
    DamagedTileEntry damaged[MAX_DAMAGED_TILES];
} RoomInstance;

/* Character Customization (exactly 8 bytes synced crossplay) */
typedef struct {
    uint8_t body_archetype; /* 0..1 */
    uint8_t skin_tone;      /* 0..5 (indices 2..4) */
    uint8_t hair_style;     /* 0..11 */
    uint8_t hair_color;     /* 0..7 */
    uint8_t tunic_palette;  /* 0..15 (indices 5..8) */
    uint8_t boots_accent;   /* 0..7 (indices 9..11) */
    uint8_t cloak_style;    /* 0..5 */
    uint8_t reserved_flags; /* 0 */
} PlayerCustomization;

/* Personal PlayerProfile (saved via Little-Endian TLV A/B slots) */
typedef struct {
    char                name[PLAYER_NAME_MAX + 1U];
    uint32_t            profile_uuid;
    uint32_t            generation_id;
    uint16_t            gems_banked;
    uint16_t            gems_unbanked;
    uint8_t             max_hp;         /* 12..24 (6..12 hearts) */
    uint8_t             sword_tier;     /* 1..4 */
    uint8_t             pickaxe_tier;   /* 1..4 */
    uint8_t             armor_tier;     /* 1..4 */
    uint8_t             active_soup;    /* 0=none, 1=root, 2=herb, 3=stew, 4=tea */
    uint8_t             soup_charges;
    uint8_t             heart_shards;
    uint8_t             gym_rank;       /* 0..4 */
    uint8_t             dialogue_tick_enabled; /* default 0 (OFF) */
    uint8_t             npc_friendship[MAX_NAMED_NPCS];
    uint8_t             house_tiles[16U * 12U];
    PlayerCustomization custom;
    uint32_t            event_flags;
} PlayerProfile;

/* Deterministic NPC ROM schedule entry */
typedef struct {
    uint16_t start_minute;
    uint8_t  room_id;
    uint8_t  target_x;
    uint8_t  target_y;
    uint8_t  facing_dir;
    uint8_t  activity_anim;
    uint8_t  reserved;
} ScheduleEntry;

/* Static metadata for each of the 20 named + 12 ambient villagers */
typedef struct {
    uint8_t              npc_id;
    uint8_t              category; /* 0=service, 1=companion, 2=townsfolk, 3=ambient */
    uint8_t              home_room;
    uint8_t              schedule_count;
    const char          *name;
    const char          *line_default;
    const ScheduleEntry *schedule;
    PlayerCustomization  look;
} NpcDef;

/* Compact runtime NPC state */
typedef struct {
    uint8_t npc_id;
    uint8_t assigned_owner; /* 0xFF = free */
    uint8_t alert_timer;
    uint8_t yield_timer;
} NpcRuntime;

/* Dropped loot & gem pickups */
typedef struct {
    uint8_t  active;
    uint8_t  room_id;
    uint8_t  elevation_z;
    uint8_t  kind;       /* 0=gem, 1=relic, 2=heart_shard, 3=forfeit_bundle */
    int16_t  tile_x;
    int16_t  tile_y;
    uint16_t value;
    uint16_t bob_timer;
} LootPile;

/* Companion stun caltrop trap */
typedef struct {
    uint8_t active;
    uint8_t room_id;
    uint8_t elevation_z;
    uint8_t ttl_ticks;
    int16_t tile_x;
    int16_t tile_y;
} TrapEntry;

/* Lightweight particles */
typedef struct {
    uint8_t  active;
    uint8_t  room_id;
    uint8_t  kind;      /* 0=dust, 1=spark, 2=dirt, 3=sand, 4=basalt, 5=obsidian, 6=heal */
    uint8_t  ttl;
    int32_t  wx;
    int32_t  wy;
    int16_t  vx;
    int16_t  vy;
} ParticleEntry;

/* Lock-free 8-byte Audio command */
typedef struct {
    uint8_t  cmd_type;
    uint8_t  id;
    uint8_t  param_a;
    uint8_t  param_b;
    uint16_t extra;
    uint16_t reserved;
} AudioCmd;

/* Lock-free 8-byte Audio -> Visual sync telemetry */
typedef struct {
    uint8_t beat_pulse;
    uint8_t bass_energy;
    uint8_t stalker_heartbeat;
    uint8_t water_swell;
    uint8_t impact_flash;
    uint8_t reverb_depth;
    uint8_t padding[2];
} AudioVisSync;

/* Screen rectangle for strict split-screen viewport clipping */
typedef struct {
    int16_t clip_x0;
    int16_t clip_y0;
    int16_t clip_x1; /* exclusive */
    int16_t clip_y1; /* exclusive */
} ViewportRect;

/* Active player camera viewport */
typedef struct {
    uint8_t      player_id;
    uint8_t      room_id;
    uint8_t      shake_ticks;
    uint8_t      shake_mag;
    int32_t      cam_wx;
    int32_t      cam_wy;
    ViewportRect rect;
} Viewport;

/* Per-player runtime UI / dialogue state (pure Pokemon no-portrait bottom box) */
typedef struct {
    uint8_t active;
    uint8_t char_count;
    uint8_t total_len;
    uint8_t timer_accum;
    char    text[128];
} DialogueState;

/* App screen mode */
enum {
    APP_MODE_TITLE     = 0,
    APP_MODE_PLAY      = 1,
    APP_MODE_CUSTOMIZE = 2,
    APP_MODE_MENU      = 3,
    APP_MODE_SHOP      = 4,
    APP_MODE_FISHING   = 5,
    APP_MODE_BARREL    = 6,
    APP_MODE_TRADE     = 7, /* Caravan Export-Import Trade Market */
    APP_MODE_MINIGAME  = 8, /* Anvil Rhythm / Tavern Dice minigames */
    APP_MODE_CUTSCENE   = 9,  /* Dawn Arrival / Descent cinema letterbox */
    APP_MODE_LOADING    = 10, /* Smooth zone transition crest screen */
    APP_MODE_HOUSE_SHOP = 11, /* Customize Bed/Rug/Wall/Lantern with Gems */
    APP_MODE_RESTORE    = 12, /* 5 Visible Village Restoration Projects */
    APP_MODE_MUSEUM     = 13, /* Community Center Trophy & Fish Museum */
    APP_MODE_HUB_MENU   = 14  /* Community/Restaurant activity chooser */
};

/* Per-player input history for edge detection & double-tap dash */
typedef struct {
    uint16_t curr_pad;
    uint16_t prev_pad;
    uint8_t  last_axis_dir;
    uint8_t  last_tap_dir;
    uint8_t  double_tap_timer;
    uint8_t  double_tap_released;
    uint8_t  triggered_dash_dir;
    uint8_t  pad_reserved[3];
} PlayerInputState;

/* Forward declaration for AssetManager and RendererVTable */
struct AssetManager;

/* Read-only world view handed to renderer */
typedef struct {
    const struct EngineContext *ctx;
    const AudioVisSync         *av_sync;
    uint32_t                    frame_counter;
} SimWorldView;

/* Swappable Renderer VTable */
typedef struct RendererVTable {
    const char *backend_name;
    uint8_t     quality_tier;
    bool (*init)(void *backend_mem, size_t mem_size, const struct AssetManager *assets);
    void (*shutdown)(void *backend_mem);
    void (*render_frame)(
        void *backend_mem,
        const SimWorldView *world_view,
        const Viewport *viewports,
        uint8_t viewport_count,
        uint8_t interp_alpha
    );
} RendererVTable;

/* Root EngineContext (zero mutable globals anywhere!) */
typedef struct EngineContext {
    /* Partitioned static arenas */
    MemoryArena permanent_arena;
    MemoryArena session_arena;
    MemoryArena media_arena;
    MemoryArena scratch_arena;

    /* Fixed-timestep clock */
    uint32_t accumulator_us;
    uint32_t sim_tick_count;
    uint16_t day_number;
    uint16_t world_minute;   /* 360..1439 */
    uint8_t  clock_sub_ticks;
    uint8_t  app_mode;
    uint8_t  local_players;  /* 1..4 */
    uint8_t  menu_cursor;

    /* Character customization cursor */
    uint8_t  custom_player_idx;
    uint8_t  custom_field;
    uint8_t  title_cursor;
    uint8_t  ambience_tick;

    /* Interactive Shop & Fishing mini-game state (compact, 0 B Actor overhead) */
    uint8_t  shop_kind;        /* 0=none, 1=Smith, 2=Soup, 3=Wizard, 4=Traveling Wagon */
    uint8_t  shop_cursor;
    uint8_t  shop_player_idx;
    uint8_t  fish_state;       /* 0=idle, 1=waiting, 2=bite!, 3=caught, 4=missed */
    uint16_t fish_timer;
    uint8_t  fish_player_idx;
    uint8_t  fish_rarity;      /* 0=Minnow(5g), 1=Perch(12g), 2=Carp(25g), 3=Relic Koi(50g) */
    uint8_t  barrel_cursor;    /* 0=Rest(+1H/30s), 1=Tonic(15g), 2=Exit */
    uint8_t  barrel_player_idx;
    uint8_t  barrel_anim_timer;/* >0: lid lifts open & player hops in/out */
    uint8_t  barrel_anim_dir;  /* 1=entering, 2=exiting */
    int16_t  barrel_tx;
    int16_t  barrel_ty;
    uint16_t barrel_heal_cd;   /* global 30s (1800 tick) cooldown across ALL barrels */
    uint16_t gym_fight_ticks;  /* live 60 Hz stopwatch for current Gym boss battle */
    uint16_t gym_score;        /* latest Gym boss score */
    uint8_t  relic_count;      /* collected dungeon relics (turn in 3 at Arcane Shrine!) */
    uint8_t  quest_kind;       /* 0=none, 1=Dig 5 rock, 2=Slay 3 mobs, 3=Catch 2 fish */
    uint8_t  quest_progress;
    uint8_t  quest_goal;
    uint16_t quest_reward;

    /* v1.0 Grand Expansion state (strictly compact, single static dungeon!) */
    uint8_t  trade_stock[5];    /* Timber, Ore, Spice, Silk, Salt */
    uint8_t  trade_cursor;      /* 0..5 */
    uint8_t  mini_kind;         /* 1=Anvil Rhythm, 2=Tavern Dice */
    uint8_t  mini_phase;        /* animation/cursor phase */
    uint8_t  mini_score;        /* hits or last roll */
    uint8_t  mini_cursor;       /* wager/strike selector */
    uint8_t  mini_target;       /* target beat/roll */
    uint8_t  tonic_count;       /* portable healing tonics (0..9) */
    uint8_t  pvp_wins[MAX_LOCAL_PLAYERS]; /* best-of-3 arena wins */
    uint8_t  cutscene_id;       /* 0=none, 1=Dawn Arrival, 2=Deep Descent */
    uint16_t cutscene_ticks;    /* remaining cinema ticks */
    uint8_t  loading_ticks;     /* brief smooth transition crest ticks */
    uint8_t  loading_next_mode; /* mode restored when loading completes */
    uint16_t anvil_buff_ticks;  /* tempered blade bonus duration */
    uint32_t quest_completed_mask; /* anti-dup claim flags */

    /* v13 Core Loop: Ownership, Restoration, Museum, Multi-Tap Fishing, Wheel & Sky-Skiff */
    uint8_t  fish_taps;         /* taps landed during reel-in */
    uint8_t  fish_taps_goal;    /* 5 / 7 / 10 / 13 taps by rarity */
    uint8_t  house_bed_tier;    /* 0..3 Straw -> Oak -> Velvet -> Royal */
    uint8_t  house_rug_style;   /* 0..3 */
    uint8_t  house_wall_style;  /* 0..3 */
    uint8_t  house_lantern_col; /* 0..3 */
    uint8_t  house_shop_cursor; /* 0..4 */
    uint8_t  restore_cursor;    /* 0..5 */
    uint8_t  village_projects;  /* bits 0..4: Fountain, Lanterns, Market, Banners, Crown */
    uint8_t  museum_fish_mask;  /* bits 0..3 caught species */
    uint8_t  boss_medal_mask;   /* bits 0..4 defeated Gym Guardians */
    uint8_t  hub_kind;          /* 1=Community Hall, 2=Restaurant Games */
    uint8_t  hub_cursor;
    /* Spin-a-Wheel (mini_kind = 3) */
    uint8_t  wheel_pick;        /* 1..8 chosen wedge */
    uint8_t  wheel_pos;         /* 0..7 current wedge */
    uint8_t  wheel_spin_ticks;  /* >0 while decelerating */
    uint8_t  wheel_stake_idx;   /* 0=10G, 1=25G, 2=50G */
    /* Sky-Skiff Space Shooter (mini_kind = 4) */
    uint8_t  sh_px;             /* player ship X (8..152) */
    uint8_t  sh_bx;             /* bolt X */
    uint8_t  sh_by;             /* bolt Y (0=inactive) */
    uint8_t  sh_cd;             /* fire cooldown */
    uint8_t  sh_wave;           /* wave counter */
    uint8_t  sh_lives;          /* 3 lives */
    uint8_t  sh_ex[6];          /* meteor/drone X */
    uint8_t  sh_ey[6];          /* meteor/drone Y (0=inactive) */
    uint16_t sh_score;          /* live score */
    uint16_t shooter_best;      /* persistent high score */

    /* Core world & entity pools inside SessionArena */
    RoomInstance     rooms[MAX_ACTIVE_ROOMS];
    Actor            players[MAX_LOCAL_PLAYERS];
    PlayerProfile    profiles[MAX_LOCAL_PLAYERS];
    PlayerInputState inputs[MAX_LOCAL_PLAYERS];
    NpcRuntime       npcs_rt[MAX_TOTAL_NPCS];
    Actor            npcs[MAX_TOTAL_NPCS];
    Actor            enemies[MAX_ENEMIES];
    LootPile         loot[MAX_LOOT_PILES];
    TrapEntry        traps[MAX_TRAPS];
    ParticleEntry    particles[MAX_PARTICLES];
    Viewport         viewports[MAX_LOCAL_PLAYERS];
    DialogueState    dialogue;

    /* Noise pulse for Stalker investigation */
    uint8_t  noise_room_id;
    uint8_t  noise_radius;
    int16_t  noise_x;
    int16_t  noise_y;
    uint8_t  noise_timer;
    uint8_t  stalker_tension; /* 0..255 */
    uint8_t  active_music_zone;
    uint8_t  active_music_space;
    uint16_t music_hysteresis_ticks;
    uint8_t  save_dirty;
    uint8_t  bell_rung_mask;

    /* Lock-free SPSC Audio command queue */
    AudioCmd audio_queue[MAX_AUDIO_CMDS];
    uint16_t audio_q_head;
    uint16_t audio_q_tail;
    AudioVisSync av_sync;

    /* Pluggable subsystem handles */
    const RendererVTable *renderer;
    void                 *render_mem;
    struct AssetManager  *assets;
    void                 *audio_mem;
    SimWorldView          sim_view;
} EngineContext;

/* C99 compile-time struct size enforcement */
typedef char relic_check_tile_cell[(sizeof(TileCell) == 4U) ? 1 : -1];
typedef char relic_check_actor[(sizeof(Actor) <= 48U) ? 1 : -1];
typedef char relic_check_custom[(sizeof(PlayerCustomization) == 8U) ? 1 : -1];
typedef char relic_check_audiocmd[(sizeof(AudioCmd) == 8U) ? 1 : -1];
typedef char relic_check_avsync[(sizeof(AudioVisSync) == 8U) ? 1 : -1];
typedef char relic_check_tier1_budget[(ARENA_TOTAL_TIER1_BYTES <= (350U * 1024U)) ? 1 : -1];

#endif /* RELIC_ENGINE_TYPES_H */
