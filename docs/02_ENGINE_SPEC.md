PROJECT RELIC — Bare-Metal Modular C99 Engine & Persistence Specification (docs/02_ENGINE_SPEC.md)
Document Status: v1.0 — Technical Architecture Specification
Language Standard: Strict ISO C99 (-std=c99 -Wall -Wextra -Werror, zero external core dependencies)
Architectural Mandate: 100% Modular Subsystems | Crash-Safe Universal Persistence | Tiered Multi-Quality Rendering with 100% Crossplay Determinism

## 1. The Prime Architectural Law: Complete Separation of Logic and Visuals

To allow a high-end PC (64×64 HD pixel sprites, 16-frame fluid animations, real-time dynamic torch shadows, 144 Hz visual glide) to play live in the exact same dungeon with a JioPhone (16×16 4-bit sprites, flat palette lighting, kilobyte-scale RAM) and a Smartwatch (zoomed 7×7 viewport, minimal memory footprint), the engine enforces one unbreakable rule:

> The Simulation Core (`mod_sim`) has ZERO knowledge of pixels, screen resolutions, sprite sizes, color formats, or animation frame counts.

Every cross-device mismatch is eliminated by three mathematical abstractions:

### 1.1 Logical World Units (Resolution Independence)

All positions, hitboxes, ranges, and speeds inside the simulation use 8.8 Fixed-Point Logical Tile Units (`int32_t` or `int16_t`, zero floating-point math):

* 1 Logical Tile = 256 × 256 World Units (`TILE_UNITS = 256`).
* Every client translates logical units into its own native pixel resolution using a single bit-shift inside its renderer:
  * Tier 0 / Tier 1 (16×16 sprites — Smartwatch, JioPhone, Weak TV/STB): `pixel = world_unit >> 4` (divide by 16).
  * Tier 2 (32×32 sprites — Android, Mid-Range TV): `pixel = world_unit >> 3` (divide by 8).
  * Tier 3 (64×64 HD sprites — PC, High-End Mobile): `pixel = world_unit >> 2` (divide by 4).
* Result: A player standing at `world_x = 1408` (Tile 5, halfway to Tile 6) is at the exact same physical place on every screen, regardless of whether that screen draws 16-pixel tiles or 64-pixel HD tiles.

### 1.2 Normalized Animation Phases (0..255)

The simulation never tells a renderer "draw frame 4 of the sword swing." Instead, every entity stores:

* `uint16_t anim_id` (e.g., `ANIM_SWORD_COMBO_1`, `ANIM_PICKAXE_SWING`, `ANIM_WALK_EAST`).
* `uint8_t anim_phase` (progress from 0 = start of animation to 255 = end of animation).

Each client maps `anim_phase` to however many frames its local asset pack contains:

```c
// Executed strictly inside the client renderer — NEVER inside core gameplay logic
uint8_t frame_index = (uint8_t)(((uint16_t)entity->anim_phase * asset->frame_count) >> 8);
```

* A Smartwatch asset pack with 4 frames renders frames 0..3.
* A JioPhone asset pack with 8 frames renders frames 0..7.
* A PC HD asset pack with 20 frames renders frames 0..19 with extra cape sway and metallic blade glints.
* **Competitive Fairness:** Combat hitboxes, hitstop triggers, and combo cancel windows are checked purely against `anim_phase` inside `mod_sim` (for example, sword damage activates strictly between phase 48 and phase 144). Every device has frame-identical timing.

### 1.3 Semantic Asset IDs & Graceful Fallbacks

No sprite file path ever crosses the network or enters a save file. Every visual object (hero body, tunic dye, sword tier, pickaxe tier, villager hair, wall tile, particle effect) is identified by a `uint16_t semantic_id` and `uint8_t palette_id`.

* When a PC player equips the Sun-Forged Relic Blade (`ASSET_SWORD_RELIC`), the PC renders an HD animated glowing sprite, while the connected JioPhone renders the exact same `ASSET_SWORD_RELIC` from its lightweight 4bpp sprite sheet.
* If a low-storage device does not have an optional cosmetic ID in its local pack, its asset table points to a built-in `fallback_id` (e.g., `ASSET_SWORD_GOLD`) so nothing ever renders invisible or crashes.

## 2. Modular Subsystem Architecture (Zero Global State)

Every feature in Project Relic lives inside an isolated C99 module. Modules never include each other's internal headers and never use mutable global variables. Instead, a single root struct `EngineContext *ctx` holds pointers to each module's public VTable (interface of function pointers) and state arena.

This allows any module to be swapped at compile time—or even at runtime (such as switching from Software Renderer to OpenGL Renderer on PC, or swapping Wi-Fi UDP for Bluetooth RFCOMM).

| Module | Directory | Responsibility | Dependencies |
|---|---|---|---|
| Core Simulation | `src/core/` | Fixed 60 Hz world tick, grid movement, 3-hit combat, digging, 20 NPC schedules, companion AI, 3 Stalkers, flow-field BFS, multi-room pool. | Standard C99 headers (`stdint.h`, `stddef.h`, `stdbool.h`) ONLY. |
| Persistence Engine | `src/persist/` | Crash-safe A/B save slots, TLV chunk serialization, endian-safe binary encoding, CRC32 integrity, world snapshots, Sync Code packaging. | `src/core/` types + `hal_storage_*` callbacks. |
| Render Interface | `src/gfx/` | Defines `RendererVTable` (`begin_frame`, `draw_room_viewport`, `draw_ui`, `end_frame`) + houses swappable backends (Tier 0, Tier 1 Software, Tier 2/3 Hardware). | Read-only snapshot of `src/core/` + `src/assets/`. |
| Tiered Asset Loader | `src/assets/` | Parses `.rpak` tiered packs, maps `semantic_id` to local quality tier, streams active sprite frames into a fixed LRU RAM cache. | `hal_storage_*` callbacks. |
| Procedural Synth | `src/audio/` | Pure C99 DSP music & SFX engine (FM synthesis, Karplus-Strong strings, filtered noise, beat-synced Stalker layering). Scalable sample rate & channel count. | `stdint.h` ONLY + `hal_audio_*` ring buffer. |
| Netcode Core | `src/net/` | Transport-agnostic 12–32 byte packet framing, 4-player split-screen multiplexing, room delta sync, client interpolation. | `src/core/` + `NetTransportVTable`. |
| Input Hub | `src/input/` | Maps keyboards, 4-player split keys, USB/BT controllers, TV remotes, JioPhone keypads, and smartwatch touch gestures into 16-bit virtual pads (`uint16_t pad[4]`). | `hal_input_*` callbacks. |
| Platform HAL | `src/hal/` | Thin ~150–250 line OS wrappers (`hal_pc_sdl.c`, `hal_linux_fb.c`, `hal_wasm.c`, `hal_android.c`, `hal_watch.c`). | Platform OS SDKs only. |

### Module VTable Pattern (Example: Swappable Renderer)

```c
typedef struct RendererVTable {
    const char *backend_name;
    uint8_t     quality_tier;  // 0 = Watch, 1 = 4bpp Software, 2 = Mid HW, 3 = PC HD

    bool (*init)(void *backend_mem, size_t mem_size, const AssetManager *assets);
    void (*shutdown)(void *backend_mem);

    // Draws 1 to 4 viewports (split-screen or single screen) from read-only sim state
    void (*render_frame)(
        void *backend_mem,
        const SimWorldView *world_view,
        const Viewport *viewports,
        uint8_t viewport_count,
        uint8_t interp_alpha   // 0..255 sub-tick visual interpolation for 120/144 Hz screens
    );
} RendererVTable;
```

## 3. Hardware Quality Tiers: Visual Scaling vs. RAM Discipline

Each platform compiles with (or dynamically selects) the highest tier its hardware can sustain at a locked 60 FPS (or smooth 30 FPS fallback with 60 Hz internal simulation on extreme watch hardware):

| Feature | Tier 0: Ultra-Lite (Smartwatch / Tiny Embedded) | Tier 1: Bare-Metal Classic (JioPhone / Weak TV / STB) | Tier 2: Enhanced 2D (Android / Mid-Range TV) | Tier 3: Master Edition (PC / Flagship Mobile) |
|---|---|---|---|---|
| Internal Resolution | 128×128 or 160×160 (Zoomed 7×7 tiles) | 320×240 RGB565 (4-way split = 160×120 each) | 640×360 or 960×540 (True 16:9 widescreen) | Native 1080p / 4K crisp pixel-perfect scaling |
| Tile / Sprite Grid | 16×16 pixels | 16×16 pixels | 32×32 pixels | 64×64 ultra-detailed hand-crafted pixel art |
| Color & Pixel Format | 4bpp indexed (16 colors/sprite) → RGB565 | 4bpp indexed (16 colors/sprite) → RGB565 | 8bpp indexed / RGBA8888 | RGBA8888 + optional Normal Maps for torchlight |
| Animation Density | 4 keyframes per action | 6–8 keyframes + smear arcs | 10–12 keyframes + smear arcs | 16–24 keyframes + fluid cloth/hair/blade shimmer |
| Lighting & Atmosphere | Time-of-day palette swap | Palette swap + palette-cycled water & torches | Additive alpha glow halos around torches & gems | Real-time 2D raycast shadows, volumetric temple light beams, rain/dust particles |
| Max Active Particles | 16 | 64 | 256 | 1,024+ |
| Procedural Synth | 4 channels @ 11,025 Hz | 8 channels @ 22,050 Hz | 12 channels @ 44,100 Hz | 16 channels @ 44,100 Hz + stereo reverb DSP |
| Total RAM Footprint | ~180 KB | ~310 KB | ~8–16 MB | ~32–64 MB |

### Why High-End PCs Gain Zero Unfair Camera Advantage

Even on a wide 16:9 PC monitor, dungeon fog-of-war / torch visibility radius and Stalker line-of-sight are governed strictly by the logical tile radius (e.g., 7 tiles around the player in dark vaults). A PC player gets richer pixels, smoother shadows, and crisp UI framing—never free x-ray vision into rooms a JioPhone player cannot see.

## 4. Zero-Fragmentation Memory Architecture (Static Arenas)

Dynamic heap allocation (`malloc` / `free`) during gameplay causes memory fragmentation, GC stalls (in WebAssembly), and sudden out-of-memory crashes on low-RAM devices. Project Relic allocates memory exactly once at startup and partitions it into four deterministic linear arenas:

| Arena Name | Lifetime | Contents | Tier 1 Budget |
|---|---|---|---|
| `PermanentArena` | Boot → Shutdown | Core `EngineContext`, VTables, ROM lookup tables (sine LUT, tile hardness table, 20 NPC schedules, Stalker rules). | 32 KB |
| `SessionArena` | World Load → Disconnect | `SessionWorldState`, 20 `NpcRuntime` slots, up to 16 `PlayerState` slots, `RoomInstance active_rooms[4]`, BFS `dist_map` buffers, netcode ring buffers. | 54 KB |
| `MediaArena` | Tier-Dependent | Software framebuffer (150 KB on Tier 1), on-demand 4bpp sprite LRU cache (64 KB), palette banks (2 KB), audio synth buffers (32 KB). | 248 KB |
| `FrameScratchArena` | Reset every 16.6 ms | Temporary Y-sort index list, BFS ring buffer queue, packet scratch encoder. Reset by setting `scratch.offset = 0` in 1 CPU cycle. | 16 KB |

* **Tier 1 Total Verified Footprint:** 350 KB (fits entirely inside modern CPU L2 cache on PC/Android and runs effortlessly inside KaiOS/STB memory ceilings).
* **Dedicated Headless Server Mode:** Omits `MediaArena` completely—running a full 16-player, 16-room authoritative server in under 128 KB of RAM.

## 5. Core C99 Data Structures & Fixed-Timestep Loop

### 5.1 Fixed-Timestep Simulation Loop (Decoupled from Refresh Rate)

Whether a smartwatch renders at 30 Hz, a JioPhone/TV at 60 Hz, or a gaming monitor at 144 Hz, `mod_sim` always advances in exact 1/60th second (16,666 µs) ticks:

```c
#define SIM_TICK_US 16666U
#define MAX_CATCHUP_TICKS 4U

void engine_step_frame(EngineContext *ctx, uint32_t dt_us) {
    if (dt_us > 100000U) dt_us = 100000U; // Clamp huge OS pause spikes
    ctx->accumulator_us += dt_us;

    uint32_t ticks = 0;
    while (ctx->accumulator_us >= SIM_TICK_US && ticks < MAX_CATCHUP_TICKS) {
        input_poll_all(ctx);
        net_process_incoming(ctx);
        sim_tick_60hz(ctx);           // Advances movement, combat, AI, clock by exactly 1 tick
        net_send_outgoing(ctx);       // Sends at 20 Hz (every 3rd sim tick)
        ctx->accumulator_us -= SIM_TICK_US;
        ticks++;
    }

    // Visual interpolation factor 0..255 for ultra-smooth 120/144 Hz monitors
    uint8_t alpha = (uint8_t)((ctx->accumulator_us * 255U) / SIM_TICK_US);
    ctx->renderer->render_frame(ctx->render_mem, &ctx->sim_view, ctx->viewports, ctx->local_players, alpha);
}
```

### 5.2 Core Simulation Structs (Cache-Aligned & Compact)

```c
// 4 bytes per tile: 48x48 room = 9,216 bytes (9 KB total!)
typedef struct {
    uint16_t base_tile_id;    // Visual & material identity (grass, temple floor, basalt)
    uint8_t  flags;           // bit 0-1: elevation z (0..3), bit 2: solid, bit 3: diggable,
                              // bit 4: stairs_up, bit 5: stairs_down, bit 6: chest, bit 7: dug_open
    uint8_t  hp_and_variant;  // bits 0-3: remaining pickaxe hits, bits 4-7: visual crack/decor variant
} TileCell;

// Unified Actor struct (Players, 20 Villagers, Stalkers, Mobs, Gym Guardians) — 48 bytes
typedef struct {
    uint16_t entity_id;
    uint8_t  kind;            // ACTOR_PLAYER, ACTOR_NPC, ACTOR_STALKER, ACTOR_MOB, ACTOR_BOSS
    uint8_t  room_id;         // Which active RoomInstance this actor inhabits
    uint8_t  elevation_z;     // 0..3
    uint8_t  facing_dir;      // 0=N, 1=E, 2=S, 3=W

    int16_t  tile_x, tile_y;          // Authoritative grid tile
    int16_t  prev_tile_x, prev_tile_y;// Previous tile for 60 FPS smooth slide
    uint8_t  step_progress;           // 0..255 sub-tile glide (0=arrived, 255=just started)
    uint8_t  step_speed;              // Units added per 60 Hz tick (21 = 12 frames/tile)
    uint8_t  buffered_dir;            // 4-frame input buffer for crisp Pokemon-style turns

    uint16_t anim_id;                 // Semantic animation ID (renderer maps to tier frames)
    uint8_t  anim_phase;              // 0..255 normalized progress
    uint8_t  hitstop_ticks;           // Freezes actor for 3-4 ticks on heavy impact

    uint16_t sprite_asset_id;         // Semantic base sprite
    uint16_t tool_asset_id;           // Active sword or pickaxe overlay ID
    uint8_t  palette_id;              // Outfit / tunic color swap
    uint8_t  hp, max_hp;
    uint8_t  state;                   // IDLE, WALK, COMBO_1/2/3, DIG, DOWNED, REVIVING, FAINTED
    uint16_t state_timer;             // Tracks 5-second forfeit timer (300 ticks), stun, etc.
} Actor;

// Active Room Instance (Up to 4 simultaneously on local devices; 16 on servers)
typedef struct {
    uint8_t  room_id;
    uint8_t  template_id;             // Hand-crafted temple/village map ID in ROM
    uint16_t day_stamp;               // Day N when this instance was generated/refilled
    uint8_t  instance_flags;          // bit 0: active, bit 1: expiring_midnight, bit 2: is_dungeon
    uint8_t  width, height;           // Max 64x64 (Village) or 48x48 (Dungeon Floor)
    TileCell tiles[64 * 64];          // Live mutable tiles (digging modifies flags/hp directly)
    uint8_t  flow_dist[48 * 48];      // Shared BFS distance field for Stalkers & Companions
    uint8_t  flow_dirty;              // Set to 1 whenever a wall breaks or target moves tile
} RoomInstance;
```

## 6. Multi-Room Simulation, 4-Way Split-Screen & Rendering Pipeline

### 6.1 Simultaneous Multi-Scene Execution

Because `EngineContext` maintains an Active Room Pool (`RoomInstance active_rooms[4]` on local split-screen devices), four local friends sharing one PC or TV can simultaneously inhabit four completely different scenes:

* Viewport 0 (Top-Left): Player 1 in Room 0 (Village Overworld).
* Viewport 1 (Top-Right): Player 2 in Room 1 (Ancient Temple Interior).
* Viewport 2 (Bottom-Left): Player 3 in Room 2 (Dungeon Floor 1).
* Viewport 3 (Bottom-Right): Player 4 in Room 3 (Village Gym Boss Arena).

Each `Viewport` binds directly to `(player_id, screen_rect, camera_x, camera_y, shake_x, shake_y)`. When a player walks through a door or climbs down temple stairs, the engine checks if another player already has that destination `room_id` loaded in the pool; if yes, it joins them instantaneously; if no, it allocates a free slot and loads the room from ROM + any active multiplayer tile deltas.

### 6.2 Viewport-Clipped 3-Pass Rendering & Y-Sorting

Regardless of whether the device runs the Tier 1 Software Blitter (`src/gfx/render_sw_4bpp.c`) or the Tier 3 Hardware GPU Renderer (`src/gfx/render_hw_hd.c`), every viewport draws in three strict depth passes clipped to its `screen_rect`:

* **Pass 1 — Ground & Elevation Walls:** Iterates only over the visible tile rectangle (`cam_tile_x .. cam_tile_x + vis_w`, `cam_tile_y .. cam_tile_y + vis_h`) to draw floor tiles, animated palette-cycled water, stair treads, and cliff faces. Zero off-screen tiles are ever touched.
* **Pass 2 — Y-Sorted Entities & Tall Architecture:** Collects all visible actors (players, villagers, Stalkers, mobs, chests) plus tall architectural props (temple pillars, trees, doorways) in the current room into `FrameScratchArena`, and sorts them using Insertion Sort (near-O(N) because entity order barely changes frame-to-frame!) by:

```c
uint32_t sort_key = ((uint32_t)obj.elevation_z << 16) | (uint16_t)obj.world_y;
```

  Draws soft drop shadows first, then base character body, then animated hair/hat overlay, then directional Sword/Pickaxe overlay and smear arc.
* **Pass 3 — Overhead Canopy, Lighting & Per-Viewport HUD:** Draws upper roof eaves, overhead bridges, dynamic darkness/torch light (palette darkening on Tier 1; real-time raycast shadow mask on Tier 3), and crisp compact Hearts + Active Soup Icon + Minimap Ping inside each player's corner.

### 6.3 Fast Tier 1 Software Blitter (Zero-Cost 4-Way Split-Screen)

On Tier 1 hardware (JioPhone, Linux `/dev/fb0` Set-Top Boxes), sprites are stored as packed 4bpp (2 pixels per byte). Unpacking a byte draws two RGB565 pixels directly into the 150 KB framebuffer:

```c
// Inner loop of Tier 1 4bpp sprite blitter (color index 0 = transparent)
uint8_t packed = src_row[x >> 1];
uint8_t idx = (x & 1) ? (packed & 0x0F) : (packed >> 4);
if (idx != 0) {
    dst_row[x] = active_palette_rgb565[idx];
}
```

Because 4-way split-screen splits 320×240 into four 160×120 viewports, total pixel writes per frame stay locked at 76,800 pixels whether 1 player or 4 players are playing.

## 7. Tiered Virtual Asset Pack Format (`.rpak`) & On-Demand Streaming

To keep storage tiny on smartwatches/JioPhones while delivering rich HD art on PC/Android, all visual assets compile into a clean binary container: `assets_tierX.rpak`.

### 7.1 `.rpak` Binary Layout

* **Header (32 bytes):** Magic bytes (`"RPAK"`), `format_version`, `quality_tier` (0..3), `tile_px_size` (16/32/64), `asset_count`, `palette_count`, `crc32`.
* **Asset Directory (16 bytes per entry):** Sorted by `semantic_id` for O(log N) binary search. Stores `data_offset`, `compressed_size`, `frame_count`, `width_px`, `height_px`, `pixel_format` (4bpp, 8bpp, RGBA), and `fallback_id`.
* **Payload Blob:** RLE or LZ4-compressed sprite/tile sheets + RGB565/RGBA8888 palette tables.

### 7.2 On-Demand Frame Streaming (GBA VRAM Model)

A hero or villager can have 60 to 120 animation frames stored inside `.rpak` without wasting RAM:

* `mod_assets` maintains a fixed LRU Sprite Slot Cache inside `MediaArena` (e.g., 64 KB on Tier 1 = ~512 cached 16×16 4bpp frames).
* When `render_frame()` requests `(semantic_id, frame_index)`:
  * **Cache Hit:** Returns direct pointer in O(1) via tiny open-addressed hash table.
  * **Cache Miss:** Streams and decompresses ONLY that single frame from `.rpak` into the least-recently-used cache slot.
* **Result:** Unlimited visual richness and smooth 60 FPS animation counts on disk/flash while active RAM never exceeds the strict tier ceiling.

## 8. Universal Persistence Engine (`mod_persist`)

Every meaningful state in the game—personal progress, house layouts, villager friendships, world unlocks, and even mid-day hosted session states—is persistently stored through a single, rock-solid modular serializer.

### 8.1 Three Rules of Bulletproof Persistence

* **Endian-Safe Explicit Serialization:** ARM chips (smartwatches, JioPhones, Android) and x86_64 chips (PCs) can differ in struct padding or endianness. `mod_persist` never dumps raw C structs with `fwrite(&struct, sizeof(struct))`. Every field is packed explicitly in Little-Endian via `write_u16_le()` / `write_u32_le()` helpers—making a `save.bin` generated on a Windows PC 100% byte-identical and loadable on a JioPhone or Linux TV.
* **Modular TLV (Tag-Length-Value) Chunks:** Every persistent file is a stream of self-describing chunks:

```c
typedef struct {
    uint32_t chunk_tag;      // e.g. 'PROF', 'GEAR', 'HOUS', 'NPCS', 'WRLD', 'DUNG'
    uint16_t chunk_version;  // Independent schema version per subsystem
    uint16_t payload_bytes;  // Exact byte length (allows older/newer builds to skip unknown chunks!)
} PersistChunkHeader;
```

  If v1.2 adds a new `PET` or `BADGE` module, older saves load smoothly with defaults for the new chunk, and older clients safely skip unknown chunks without crashing.
* **Crash-Safe Double-Buffered A/B Saves + CRC32:**
  * Storage maintains two alternating slots: `save_a.bin` and `save_b.bin` (each containing a monotonically increasing `uint32_t generation_id` and trailing `uint32_t crc32`).
  * On save, the engine writes exclusively to the older slot, flushes to disk/storage, and verifies the CRC32.
  * On boot, the engine checks both slots and loads the highest valid `generation_id`. Even if power is yanked mid-save on a set-top box or a JioPhone battery dies, zero save corruption is possible.

### 8.2 What Gets Persisted (Two Clean Files)

| File | Size | Contents (TLV Chunks) | When Saved |
|---|---|---|---|
| `player_save.bin` (Per Player) | ~2.5 – 4 KB | `PROF` (name, UUID, max hearts, gems, synced timestamp), `GEAR` (unlocked swords, pickaxes, armors, cosmetics, equipped loadout), `HOUS` (16×12 furniture grid, wallpaper/floor IDs, relic pedestals), `NPCS` (friendship levels & dialogue bitflags for all 20 villagers), `GYMS` (Guardian ranks & best times). | Automatically on sleeping at home, leaving a shop/house, completing a Gym fight, or exiting to menu. |
| `world_state.bin` (Solo / Self-Hosted Session) | ~4 – 12 KB | `WRLD` (day number, `world_minute`, unlocked bridges/temple gates, village milestones), `NPCR` (current room, coordinates, and dungeon assignment of all 20 NPCs), `DUNG` (RLE-compressed bitmask of dug tiles and opened chests for active dungeon instances if a host pauses or reboots a dedicated server mid-day). | Periodically every 60 seconds on hosts/servers, on day rollover, and on graceful shutdown. |

### 8.3 Cross-Device Sync Code Protocol

To move a player's `player_save.bin` seamlessly between PC, Android, TV, and JioPhone:

* **Upload:** Client computes SHA-256 / CRC32 of `player_save.bin`, encrypts the 3 KB payload with a key derived from the player's chosen 4–6 digit PIN, and uploads it to the lightweight Sync Relay. Server returns an 8-character Sync Code (e.g., `K7M2-9P4X`).
* **Download & Conflict Resolution:** Target device enters Sync Code + PIN, fetches the 3 KB blob in under 1 second on 2G, decrypts, validates CRC32, and compares `generation_id` against the local save—prompting the player to keep Local or Cloud if both changed offline.

## 9. Core Algorithms: Zero-Lag AI & Pathfinding

### 9.1 Fast BFS Flow-Field (`dist_map`) for Destructible Dungeons

Whenever a player breaks a wall or steps onto a new tile, the active room refreshes its 2,304-byte `flow_dist[48 * 48]` grid inside `FrameScratchArena`:

```c
void room_rebuild_flow_field(RoomInstance *room, int16_t goal_x, int16_t goal_y, uint16_t *scratch_queue) {
    memset(room->flow_dist, 0xFF, sizeof(room->flow_dist)); // 0xFF = unreachable
    uint16_t head = 0, tail = 0;

    uint16_t start_idx = (uint16_t)(goal_y * room->width + goal_x);
    room->flow_dist[start_idx] = 0;
    scratch_queue[tail++] = start_idx;

    static const int8_t dx[4] = { 0, 1, 0, -1 };
    static const int8_t dy[4] = { -1, 0, 1, 0 };

    while (head < tail) {
        uint16_t curr = scratch_queue[head++];
        uint8_t next_dist = room->flow_dist[curr] + 1;
        if (next_dist == 0xFF) continue;

        int16_t cx = curr % room->width;
        int16_t cy = curr / room->width;

        for (int d = 0; d < 4; d++) {
            int16_t nx = cx + dx[d], ny = cy + dy[d];
            if (nx < 0 || ny < 0 || nx >= room->width || ny >= room->height) continue;
            uint16_t nidx = (uint16_t)(ny * room->width + nx);
            if (room->flow_dist[nidx] != 0xFF) continue;

            // Walkable if not solid OR if already dug open by a pickaxe
            uint8_t flags = room->tiles[nidx].flags;
            if (!(flags & TILE_FLAG_SOLID) || (flags & TILE_FLAG_DUG_OPEN)) {
                room->flow_dist[nidx] = next_dist;
                scratch_queue[tail++] = nidx;
            }
        }
    }
    room->flow_dirty = 0;
}
```

* **Performance:** Runs in less than 0.15 ms even on low-clock ARM chips. All 3 Stalkers and all reviving villagers share this single map simultaneously.

### 9.2 Integer Line-of-Sight Raycast (Stalker Vision)

Stalkers test vision across the tile grid using pure integer Bresenham's Line Algorithm (capped at 7 tiles). Any tile with `TILE_FLAG_SOLID` and without `TILE_FLAG_DUG_OPEN` (or on a higher elevation `z`) immediately breaks Line-of-Sight—making pillars, corners, and half-dug alcoves rock-solid stealth cover.

## 10. Platform HAL (`hal.h`) & Pluggable Networking Transports

Everything platform-specific is isolated behind `src/hal/hal.h`. The game core never sees Win32, Linux syscalls, Android JNI, or KaiOS Web APIs.

### 10.1 The Complete `hal.h` Contract

```c
#ifndef RELIC_HAL_H
#define RELIC_HAL_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// Virtual 16-bit Controller Bitmask (identical across every device)
#define BTN_UP     (1U << 0)
#define BTN_DOWN   (1U << 1)
#define BTN_LEFT   (1U << 2)
#define BTN_RIGHT  (1U << 3)
#define BTN_A      (1U << 4) // Sword / Interact / Confirm
#define BTN_B      (1U << 5) // Pickaxe / Dash / Back
#define BTN_START  (1U << 6) // Menu / Map
#define BTN_SELECT (1U << 7) // Quick Ping / Switch Mode

// Transport-Agnostic Network Interface (LAN UDP, Bluetooth, WebSocket Relay)
typedef struct NetTransportVTable {
    const char *name; // "UDP_LAN", "BT_RFCOMM", "WS_RELAY"
    bool (*open)(void *t_ctx, const char *endpoint, bool is_host);
    void (*close)(void *t_ctx);
    int  (*send_packet)(void *t_ctx, uint8_t peer_id, const uint8_t *data, uint16_t len);
    int  (*recv_packet)(void *t_ctx, uint8_t *out_peer_id, uint8_t *buf, uint16_t max_len);
} NetTransportVTable;

// Core OS & Hardware Callbacks
uint32_t hal_time_us(void);                                     // Monotonic microsecond clock
void     hal_sleep_us(uint32_t us);                             // Frame pacing
void*    hal_alloc_block(size_t bytes);                         // Called ONCE at startup
void     hal_free_block(void *ptr);                             // Called ONCE at shutdown
uint8_t  hal_poll_inputs(uint16_t out_pads[4]);                 // Returns active local players (1..4)

// Storage Callbacks (Filesystem on PC/Linux, IndexedDB on KaiOS/WASM)
bool     hal_storage_read(const char *slot_name, uint8_t *buf, size_t max_len, size_t *out_len);
bool     hal_storage_write_atomic(const char *slot_name, const uint8_t *buf, size_t len);

// Audio Callback (Pulls signed 16-bit PCM samples generated by src/audio/)
typedef void (*HalAudioCallback)(int16_t *pcm_out, uint32_t sample_frames, void *user_ctx);
bool     hal_audio_init(uint32_t sample_rate, uint8_t channels, HalAudioCallback cb, void *user_ctx);

#endif
```

### 10.2 Target Build Matrix (Makefile Targets)

| Build Command | HAL Wrapper | Default Renderer | Default Transports | Output Binary |
|---|---|---|---|---|
| `make pc` | `hal_pc_sdl.c` | Tier 3 HW (SDL2/OpenGL) + Tier 1 Toggle | UDP LAN + BT + WebSocket Relay | Native `.exe` / ELF |
| `make stb` | `hal_linux_fb.c` | Tier 1 Bare-Metal 4bpp (`/dev/fb0`) | UDP LAN + BT + WebSocket Relay | Static ARM/x86 Linux Binary |
| `make wasm` | `hal_wasm.c` | Tier 1 4bpp Canvas (Emscripten) | WebSocket Relay (+ Privileged KaiOS BT) | `.wasm` + minimal `.html` |
| `make android` | `hal_android.c` | Tier 2/3 OpenGL ES 2.0/3.0 | UDP LAN + Android BT + WS Relay | Native `.so` inside lightweight APK |
| `make watch` | `hal_watch.c` | Tier 0 Zoomed 7×7 4bpp | BLE GATT + Companion Relay | Ultra-tiny Native Watch Binary |
| `make server` | `hal_headless.c` | None (Headless) | UDP + WebSocket Relay Host | Less than 128 KB Dedicated Server |


---

## v1.1 Locked Spec Patches (2026-12-29 — Overrides Above)

See [`PHASE0_LOCKED_DECISIONS.md`](PHASE0_LOCKED_DECISIONS.md):
- **Title:** `Zaid Asim` (zero slogans).
- **ROM + Delta `RoomInstance`:** Static base maps live in `const` ROM arrays; each live `RoomInstance` stores ONLY `dug_open` (`288 B`), `chest_opened` (`32 B`), `damaged_tiles[32]` (`128 B`), keeping Tier 1 `≤ 350 KB` and 16-room headless server `≤ 128 KB`.
- **Bridges:** Compact ROM `BridgeSpan` overlay list per room for `z=0` under `z=1`.
- **Multi-Goal Flow Fields:** Removed from `RoomInstance`; computed sequentially inside `FrameScratchArena` (up to `64×64 = 4,096 B`), honoring `elevation_z` and stair directions.
- **Entity Pools & `TileMaterialDef`:** Global fixed `SessionArena` pools tagged with `room_id`; static tile flags in `const TileMaterialDef tile_defs[256]`.
- **Exact Step Math:** `STEP_MAX = 240` (Walk `20`, Dash `40`, Stairs/Patrol `15`, Hunt `24`, Investigate `19`).
- **Fixed-Timestep Clamp:** Clamp `accumulator_us` to `SIM_TICK_US - 1` when `MAX_CATCHUP_TICKS` hits so `alpha` never wraps `uint8_t`.
- **Zero `__attribute__((packed))`:** Use explicit Little-Endian byte packers everywhere.
- **Canonical Formats:** `RpakEntry = 24 B`; A/B saves `save_a.bin` / `save_b.bin` with CRC32; Cloud Sync Code `K7M2-9P4X` + 6-digit PIN + salted KDF + rate-limit + TTL + SHA-256.
- **Multiplayer Cleanup:** Companion reassigns or returns to Village on disconnect/forfeit; dropped loot clears when no living players remain; host disconnect ends session and immediately saves every guest's `PlayerProfile`.
