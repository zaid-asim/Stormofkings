# MANDATORY AGENT PREAMBLE (COMPULSORY READ & ENFORCEMENT)

> **STOP — READ THIS ENTIRE FILE BEFORE DOING ANYTHING.**
> Every AI agent working in this repository MUST read and obey `AGENTS.md` (and `docs/05_AI_RULES_AND_GUARDRAILS.md`, its synchronized mirror) on **every single task, plan, design decision, code edit, asset generation, audio change, or review**.
> Zero exceptions. Any output violating a HARD LAW below must be rejected and regenerated immediately.

## Compulsory Multi-Agent Sync, Logging & Git Workflow

1. **Repository as Single Source of Truth:** Store all project documents, source code, assets, build configs, logs, and transcripts directly inside this Git repository—never rely on external agent memory/brain directories as the authoritative store.
2. **Full Verbatim Session & Action Logging:** For every turn and task, append entries to:
   - [`logs/chat_transcript.md`](logs/chat_transcript.md): Record the user's exact prompt verbatim and the agent's exact final response verbatim (no summarizing or truncating).
   - [`logs/action_log.md`](logs/action_log.md): Record the timestamp, agent/session identifier, files created/modified/deleted, commands executed (with exit codes and key outputs), git commit hashes, and a brief high-level rationale explaining the engineering decisions made.
   - *Security constraint:* Never commit secrets, API keys, auth tokens, or credential files to Git or logs.
3. **Frequent Git Commits & Pushes:** After every meaningful change (and at the end of every task/turn), stage, commit with a clear descriptive message, and push to `origin main` (or the active feature branch if requested) so all agents remain synchronized. Pull/check `git status` and `git log` before starting work on a shared repo.
4. **Canonical Source Sync:** Whenever this constitution is updated, keep `AGENTS.md` and `docs/05_AI_RULES_AND_GUARDRAILS.md` byte-for-byte consistent.

---

PROJECT RELIC — AI Engineering Constitution, Anti-Slop Laws & Execution Guardrails (docs/05_AI_RULES_AND_GUARDRAILS.md)
Document Status: v1.0 — Binding Ruleset for All AI Coding, Art, Audio, and Design Assistants
Intended Usage: Place in repository root as AGENTS.md or docs/05_AI_RULES_AND_GUARDRAILS.md and feed directly into every AI session before generating a single line of code, sprite, or song.
Enforcement Level: ZERO TOLERANCE. Any AI output violating a HARD LAW in this document must be rejected and regenerated immediately.

## 1. The Supreme AI Charter (Zero-Drift & Anti-Slop Laws)

AI models naturally drift toward generic "average internet indie game" habits: bloated web-style abstractions, floating-point shortcuts, neon placeholder themes, ugly unfiltered chiptune beeps, blurry fake pixel art, and half-finished `// TODO` stubs. This document exists to override those default instincts completely.

### 1.1 Canonical Source of Truth Hierarchy

Before writing code or generating assets, the AI must obey the locked architectural specs in strict priority order:

* `docs/05_AI_RULES_AND_GUARDRAILS.md` (This document — non-negotiable engineering & quality gates)
* `docs/02_ENGINE_SPEC.md` (Bare-metal modular C99 engine, static arenas, tiered rendering, persistence)
* `docs/03_SYNTH_SPEC.md` (v2.0) (100% procedural C99 DSP audio, zero abrupt cuts, zero villager voices)
* `docs/04_ART_AND_ANIM.md` (Hand-crafted multi-tier pixel art, 16-color palette rules, 60 FPS animations, `.rpak`)
* `docs/01_GDD.md` (Core loop, grid movement, 20 villagers, 3 Stalkers, Village Gym, multiplayer asymmetry)

### 1.2 The Anti-Slop Creative Creed (Banned Tropes)

An AI assistant is strictly forbidden from introducing any of the following clichés:

* **NO Neon / Cyberpunk / Generic "Valley" Aesthetics:** The tone is pure classic Legend of Zelda ancient adventure—weathered limestone temples, mossy ruins, warm hearth wood, hammered steel, and subterranean vaults.
* **NO Passive "Money-Per-Second" Idle Mechanics or Village Economy Spreadsheets:** Gold and relics are earned strictly through dungeon heists, digging, treasure vaults, and Village Gym triumphs.
* **NO Dungeon Bosses:** Endless dungeons are pure exploration, digging, and Stalker evasion heists. All boss battles belong strictly inside the Village Gym.
* **NO Robotic Villager Speech / Talking Blips:** Dialogue prints quietly over village music and environmental ambience. Never add per-letter voice chatter or animated flapping dialogue mouths.
* **NO Abrupt Music Switching:** Walking into a house or shop never stops or swaps the Village song.
* **NO Placeholder "Stub" Submissions:** Never output `// TODO: implement collision later`, `// simplified for brevity`, or dummy empty functions unless explicitly instructed to scaffold an empty header. Every implemented module must be complete, compilable, and runnable.

## 2. Bare-Metal C99 Coding Constitution (Hard Technical Limits)

Every line of engine code inside `src/core/`, `src/gfx/`, `src/audio/`, `src/net/`, `src/assets/`, and `src/persist/` must compile cleanly under strict ISO C99:

```sh
-std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow
```

### 2.1 Banned vs. Required Engineering Practices

| Category | BANNED (Instant Rejection) | REQUIRED (Mandatory Standard) |
|---|---|---|
| Heap Memory | Calling `malloc`, `calloc`, `realloc`, or `free` anywhere after `engine_init()`. | Allocate ONE memory block via `hal_alloc_block()` at startup and partition into `PermanentArena`, `SessionArena`, `MediaArena`, and `FrameScratchArena`. |
| Floating-Point Math | Using `float`, `double`, `sinf()`, `cosf()`, `sqrtf()`, or `math.h` inside `src/core/` or `src/audio/`. | Strict integer & fixed-point math (8.8 Logical World Units, Q15 audio samples, Q0.32 phase accumulators, `sin_lut[256]`, `vol_lut[256]`). |
| Global Mutable State | Static or global mutable variables (`static Player players[4];`, `int current_room;`). | Zero mutable globals. Pass `EngineContext *ctx` or explicit subsystem state pointers so local split-screen, unit tests, and headless servers run side-by-side cleanly. |
| External Libraries in Core | Including `SDL.h`, `windows.h`, `pthread.h`, `sys/socket.h`, or Emscripten headers outside `src/hal/`. | Core modules include ONLY standard C99 headers (`stdint.h`, `stddef.h`, `stdbool.h`, `string.h`). All OS/hardware calls route strictly through `hal.h` or VTables. |
| Screen Dimensions in Logic | Hardcoding `320`, `240`, `16`, or pixel offsets inside `src/core/`. | Core logic speaks exclusively in Logical Tile Units (1 Tile = 256 Units) and normalized `anim_phase` (0..255). |
| Raw Struct Serialization | Writing/reading saves or network packets with `fwrite(&player, sizeof(Player), 1, f)` or raw pointer casts. | Explicit byte-by-byte Little-Endian packers (`write_u16_le`, `read_u32_le`) inside TLV chunks with CRC32 checksums. |
| Variable-Length Arrays / Recursion | C99 VLAs (`int grid[w][h];`) or deep recursion (stack overflow risk on smartwatches/WASM). | Fixed compile-time capacity arrays (`#define MAX_ROOMS 4`) and iterative loops with explicit ring buffers inside `FrameScratchArena`. |

### 2.2 Concrete Code Law Example (DO vs. DON'T)

```c
/* ❌ BANNED AI SLOP: Floats, global state, hardcoded pixels, OS coupling */
#include <SDL2/SDL.h>
static float player_x = 160.0f;
void update_player(float dt) {
    player_x += 80.5f * dt; // Desyncs across 30/60/144Hz & breaks crossplay!
}

/* ✅ REQUIRED PROJECT RELIC STANDARD: Pure C99, fixed-point, deterministic */
#include <stdint.h>
#include "engine_types.h"

void actor_step_grid_tick(Actor *a) {
    if (a->hitstop_ticks > 0) {
        a->hitstop_ticks--;
        return; // Exact 3-frame hitstop freeze
    }
    if (a->step_progress > 0) {
        if (a->step_progress <= a->step_speed) {
            a->step_progress = 0; // Arrived cleanly on authoritative (tile_x, tile_y)
        } else {
            a->step_progress = (uint8_t)(a->step_progress - a->step_speed);
        }
    }
}
```

### 2.3 Hard Memory Ceiling Enforcement

Before finishing any subsystem, the AI must calculate and report `sizeof()` for every newly introduced struct and verify it stays inside the Tier 1 budget:

* Total Tier 1 Running Engine: Must remain at most 350 KB (Permanent 32 KB + Session 54 KB + Media 248 KB + Scratch 16 KB).
* Dedicated Headless Server: Must remain at most 128 KB (zero `MediaArena`).
* Tile Cell: Strictly 4 bytes (`TileCell`).
* Unified Actor: Strictly at most 48 bytes (`Actor`).

## 3. Physics, Movement & Combat Laws (Preventing Clunky or Floaty Gameplay)

AI coding assistants constantly ruin top-down 2D game feel by either making movement "slippery/floaty" or making grid movement feel "stiff and unresponsive." Every physics and combat function must obey these exact rules.

### 3.1 Grid-Locked Smooth Movement (Pokémon GBA Precision)

* **Authoritative Integer Grid + Sub-Tile Interpolation:** Every actor owns an authoritative `(tile_x, tile_y)` and `(prev_tile_x, prev_tile_y)` plus `step_progress` (255 down to 0).
  * The moment a player commits to stepping East from `(5, 5)` to `(6, 5)`, the simulation immediately reserves `(6, 5)` as `(tile_x, tile_y)`, sets `(prev_tile_x, prev_tile_y) = (5, 5)`, and sets `step_progress = 255`. This prevents two actors from stepping onto the same tile simultaneously!
  * Visual logical coordinate for rendering:

```c
int32_t cur_wx  = (int32_t)a->tile_x * 256;
int32_t prev_wx = (int32_t)a->prev_tile_x * 256;
int32_t render_wx = cur_wx + (((prev_wx - cur_wx) * (int32_t)a->step_progress) >> 8);
```

* **Locked Cadence Speeds (60 Hz Ticks):**
  * Normal Walk: 12 ticks/tile (`step_speed = 21`).
  * Dash / Sprint: 6 ticks/tile (`step_speed = 43`).
  * Climbing Stairs: 16 ticks/tile (`step_speed = 16`).
  * Stalker Patrol: 16 ticks/tile | Investigate: 13 ticks/tile | Hunt: 10 ticks/tile.
* **Mandatory 4-Frame Input Buffering (Anti-Clunkiness Rule):** If the player presses a new directional key while `step_progress` is within the final 4 ticks of a step, store it in `buffered_dir` and immediately launch the next step on the exact arrival tick (`step_progress == 0`). Never drop directional inputs during the end of a step.
* **Mandatory Tap-to-Turn:** Holding a new direction for fewer than 3 ticks pivots `facing_dir` without moving off the tile, allowing pinpoint sword aiming and wall digging in 1-tile hallways.

### 3.2 Elevation (z = 0..3) & Collision Laws

* **No Free-Form AABB Physics Soup:** Never write floating-point bounding-box sliding physics or circle-vs-polygon solvers. All collision is exact tile occupancy + elevation comparison.
* **Same-Elevation Collision:** Two actors or an actor and a wall collide ONLY when `actor_a.elevation_z == actor_b.elevation_z`. Walking under an elevated bridge (`z = 0` under `z = 1`) must never block movement.
* **Stair Transitions:** Entering a `TILE_STAIRS_UP` tile increments `elevation_z` cleanly; `TILE_STAIRS_DOWN` decrements `elevation_z`. Prevent stair oscillation by checking entry direction.

### 3.3 Combat, Digging & Stalker AI Rules

* **Phase-Locked Hitboxes:** Sword combo hitboxes activate strictly via normalized `anim_phase` (48..144), NEVER via renderer frame counters.
* **3-Hit Combo Window:** Hit 1 (12 ticks) → Hit 2 (13 ticks) → Hit 3 (20 ticks). Pressing A during the late active/recovery window queues the next hit seamlessly.
* **Mandatory Hitstop:** Every confirmed sword impact or shattered rock sets `hitstop_ticks = 3` on both attacker and target and emits `AudioVisSync.impact_flash`. Never omit hitstop—it is what makes pixel combat feel weighty.
* **Zero Per-Frame A* Pathfinding:** AI assistants love writing slow heap-allocated A* loops. BANNED. All 3 Stalkers and all dungeon-going Villagers must navigate strictly via the room's shared 2,304-byte BFS Flow Field (`flow_dist[48 * 48]`) computed inside `FrameScratchArena` ONLY when `flow_dirty == 1` (tile dug or target changed tile).
* **Mandatory Trapper Offset:** Stalker 2 (The Trapper) must compute its target tile 4 tiles ahead of the pursued player's `facing_dir` (clamped to nearest walkable tile) so it actively flanks instead of following blindly behind Stalker 1.
* **Downed & 5-Second Forfeit:** At 0 HP, never teleport the player instantly to the village. Enter `STATE_DOWNED`, clear Stalker aggro on that player, start `state_timer = 300` (5.0 seconds at 60 Hz), allow adjacent human or villager revives (120 ticks), and unlock Hold B to Forfeit once `state_timer == 0`.

## 4. Rendering, 4-Way Split-Screen & Multi-Tier Visual Laws

### 4.1 Where AI Blunders in 2D Renderers (And How to Stop It)

* **Viewport Bleeding in Split-Screen:** AI routinely writes sprite blitters that clip only against `(0, 0, SCREEN_W, SCREEN_H)` instead of the active quadrant's `Viewport.screen_rect`. In 4-way split-screen, this causes P1's sword slash to draw right over P2's face.
  * **HARD LAW:** Every tile draw, sprite draw, particle draw, and HUD draw MUST clip strictly against `vp->clip_x0`, `vp->clip_y0`, `vp->clip_x1`, `vp->clip_y1`.
* **Broken Y-Sorting:** Drawing entities in array order (`for (i = 0; i < count; i++)`) makes players draw behind villagers standing north of them and in front of temple pillars they are supposed to walk behind.
  * **HARD LAW:** Every visible entity and tall architectural prop must enter `FrameScratchArena` and sort via Insertion Sort by `sort_key = ((uint32_t)elevation_z << 16) | (uint16_t)(world_y & 0xFFFF)` before Pass 2 draws a single pixel.
* **Hardcoding Single-Tier Pixel Sizes:** Never assume 16x16 inside `mod_sim`, and never assume RGBA8888 inside Tier 0/1 code.
  * **HARD LAW:** Tier 0/1 software blitters unpack 4bpp indexed bytes (2 pixels/byte, index 0 transparent) directly into `uint16_t` RGB565 framebuffers.
* **Unfair PC Camera Advantage:** Never expose tiles outside the player's logical dungeon torch visibility radius (7 tiles base, 9 tiles with Companion Sera) on Tier 2/3 widescreen monitors.

## 5. AI Pixel Art & Animation Generation Protocol (Zero "AI Art Slop")

AI image generators (Midjourney, Flux, Imagen, Stable Diffusion, DALL-E) do not natively output usable game pixel art. Left unchecked, they generate "AI pixel slop": inconsistent pixel sizes (mixels), blurry anti-aliased edges, muddy 400-color gradients, floating misaligned feet, and overly busy noisy backgrounds that look hideous on a 320×240 screen.

Any AI tool generating or assisting with art for Project Relic MUST follow this strict 5-stage pipeline.

### 5.1 The Seven Deadly Sins of AI Pixel Art (Instant Rejection)

Reject and discard any sprite or tile exhibiting ANY of these flaws:

* **Mixels (Mixed Pixel Grids):** One part of a sword has 2×2 pixel blocks while the hilt has 1×1 pixels. Every pixel must sit cleanly on the exact target grid (16×16, 32×32, or 64×64).
* **Fuzzy Anti-Aliasing / Soft Gradients:** Semi-transparent alpha fringes around sprite edges. All sprite edges must be 100% hard binary alpha (either fully opaque or Index 0 transparent).
* **Palette Explosion:** A Tier 1 sprite containing 35 shades of green instead of a crisp 4-step hue-shifted ramp. Tier 0/1 sprites are strictly capped at 16 colors total (including transparency).
* **Pure Black (`#000000`) Outlines Everywhere:** Ground tiles must have zero dark outlines; entity outlines must be rich hue-shifted deep indigo or warm umber (Index 1), never harsh flat black.
* **Pillow Shading & Muddy Gray Shadows:** Shading evenly around every edge without a clear top-left/overhead light direction, or darkening colors toward gray instead of hue-shifting shadows cooler and highlights warmer.
* **Floating / Drifting Anchors:** Feet shifting left/right/up/down between animation frames, causing the character to vibrate wildly on the grid. Feet must lock cleanly to `(anchor_x, anchor_y)`.
* **AI Video/Morph Interpolation for Animations:** Never feed pixel art into an AI video generator to create walking or slashing animations—it melts pixels into blurry soup. Animations must be authored as discrete crisp keyframes + separate geometric smear arcs.

### 5.2 Mandatory Prompting & Post-Processing Pipeline for AI-Assisted Art

When using generative AI to draft art concepts or base sprites:

* **Generate Concept/Silhouette First, Never Raw Direct-to-Game PNGs:** Prompt explicitly for: `"flat 2D orthographic 3/4 top-down classic GBA Zelda pixel art, crisp hard pixel edges, zero anti-aliasing, solid flat magenta background, limited 16-color earthy ancient palette, top-left lighting, clear silhouette, no glow effects, no 3D shading."`
* **Strict Grid Downsampling (Nearest-Neighbor / Pixel-Snap):** Downscale cleanly onto the exact target pixel grid (16×24, 32×48, or 64×96) using grid-aligned center sampling—never bilinear or bicubic filtering.
* **Hard Palette Quantization & Slot Mapping:** Snap every pixel strictly to the project's master 16-color hue-shifted palette (ensuring Index 0 = transparent, Index 1 = hue-shifted outline, Indices 5–8 = swappable tunic ramp).
* **Manual / Script Cleanup Pass:** Remove stray orphan 1-pixel noise ("jaggies"), verify clean silhouettes at 100% zoom, and verify horizontal symmetry for `DIR_EAST` → `DIR_WEST` blitter flipping.
* **Separate Modular Layers:** Never bake a sword, pickaxe, or villager hat permanently into the body spritesheet. Export Body, Hair/Hat, Tool, and Smear Arc as separate clean sheets so upgrades and 20 unique villagers work seamlessly.
* **`tools/rpak_packer` Gate:** Every asset must pass `rpak_packer` validation (even width, palette ceiling, anchor bounds, fallback ID present) before entering the build.

## 6. Procedural C99 Audio & Musical Continuity Laws

AI models asked to write "C game music" almost always commit four terrible blunders: (1) writing harsh unfiltered square waves that hurt the ears, (2) using `float sinf()` inside the audio callback, (3) hard-cutting tracks on room transitions, and (4) writing a repetitive 4-bar nursery-rhyme loop.

### 6.1 Non-Negotiable Audio Engineering Rules

* **0 KB of Audio Files:** Never load WAV, MP3, OGG, or MIDI files from disk. Every note, drum, river wave, and steel clash is synthesized live in `src/audio/` using fixed-point C99 math.
* **Strict Zero-Click Law:** Every volume change, fade, pan shift, and filter cutoff change MUST run through `slew_param()` per sample (or per 8 samples) and index the logarithmic `vol_lut[256]` curve. Linear volume ramps and instant register jumps are BANNED.
* **No Raw Square Beeps:** Melodies must use the 2-Operator FM Engine (with breath/vibrato envelopes) or Karplus-Strong Physical String Engine (for acoustic harps and lutes)—never raw unshaped square waves.
* **Organic Continuity Law (Zero Abrupt Cuts):**
  * Entering a Player House, Blacksmith, or Soup Pavilion keeps the Village score running continuously and smoothly sweeps the Indoor SVF Low-Pass Filter (18,000 Hz → 2,600 Hz over 0.85 s).
  * Crossing major zone boundaries (Village ↔ Temple ↔ Dungeon ↔ Gym) MUST execute the 4-stage pipeline: Logarithmic Fade-Out (1.8–2.8 s) → Atmospheric Breath (0.8–1.5 s ambience only) → Gentle Bar-1 Entrance (1.2–2.2 s), protected by doorway hysteresis.
  * Stalker tension (0..255) slews parallel beat-locked percussion/bass layers smoothly without switching songs.
* **Long-Form Composition Rule:** Every major score must span 2.5 to 4.5 minutes via macro-arranged 4-bar patterns (Intro → Theme A → Theme B → Quiet Bridge → Reprise). Dungeon tracks must leave at least 30% rhythmic silence/breathing space so cavern drips, pickaxe echoes, and Stalker steps stand out.
* **Zero Villager Speech Blips:** Never implement per-character voice blips or talking sounds. Dialogue is clean and silent over the world soundscape, with a soft 18 ms harp/woodblock confirm on page turn.
* **Split-Screen Single-Music-Bed Law:** Never mix two different songs simultaneously in 4-way split-screen. Select one highest-drama music bed with a 4-second hysteresis lock, and gently stereo-pan SFX per quadrant.

## 7. Multiplayer, NPC Authority & Persistence Laws

### 7.1 Zero-Conflict Asymmetry Rules

AI assistants writing multiplayer code frequently break synchronization when two players have different save files, unlocked gear, or stand in different rooms. Every networking PR must enforce:

* **`SessionWorldState` vs. `PlayerProfile` Firewall:**
  * World clock (`day_number`, `world_minute`), physical bridges/gates, all 20 `NpcRuntime` positions, active dungeon tile deltas, and Stalkers belong strictly to the Session Authority.
  * Owned weapons, pickaxes, max hearts, banked gems, house furniture layouts, shop unlock tiers, and villager friendship levels belong strictly to each player's own `PlayerProfile`.
* **Deterministic NPC Scheduling (Zero Wasted Bandwidth):** Never broadcast idle village NPC positions at 20 Hz. Clients compute idle villager positions deterministically from the authoritative `world_minute` and ROM `ScheduleEntry` tables, syncing only state transitions (e.g., `mira.assigned_owner = Player_A`).
* **Zero Blocking Sockets:** Never call blocking `recv()`, `connect()`, or DNS lookups on the 60 Hz simulation thread. All `NetTransportVTable` calls must be strictly non-blocking with ring-buffered queues.
* **Split-Screen Multiplexing:** Local 1–4 split-screen players share one single network socket, packing up to 4 `NetPlayerPacket` entries (12 bytes each) into one multiplexed frame.
* **Midnight Instance Safety:** On 00:00 rollover, mark occupied dungeon instances as `EXPIRING` (occupants faint cleanly) while newly entering players immediately allocate a fresh, refilled Day N+1 instance.

### 7.2 Crash-Safe Persistence Rules

* **Endian-Safe TLV Chunks Only:** Every save chunk starts with `{ uint32_t tag, uint16_t version, uint16_t length }` and writes multi-byte fields strictly in Little-Endian. Unknown chunks must be cleanly skipped via `offset += length`.
* **Double-Buffered A/B Slots + CRC32:** Never overwrite the single active save file in place. Write exclusively to the older slot (`save_a.bin` or `save_b.bin`), flush atomically via `hal_storage_write_atomic()`, verify CRC32, and increment `generation_id`.

## 8. The AI Blunder & "Slop" Red-Flag Catalog (15 Classic Failure Modes)

Use this diagnostic table to catch and kill AI mistakes the second they appear in generated code, art, or audio:

| # | Classic AI Blunder ("Slop Symptom") | Why AI Commits This Mistake | Mandatory Project Relic Fix |
|---|---|---|---|
| 1 | Sneaking `malloc()` or `float` into `mod_sim` / `mod_audio` | Standard C tutorials default to heap pointers and `float dt`. | Replace immediately with static arena offsets and 8.8 / Q15 fixed-point integers. |
| 2 | Variable-timestep movement (`pos += speed * dt`) | Common Unity/SDL beginner pattern. | Lock simulation strictly to `SIM_TICK_US = 16666` with accumulator loop and alpha visual interpolation. |
| 3 | Writing slow A* per Stalker every frame | AI defaults to textbook A* whenever it hears "pathfinding." | Delete A*. Use the single shared 2,304-byte `room_rebuild_flow_field()` BFS grid triggered only on `flow_dirty`. |
| 4 | Two players or a Stalker stepping onto the same tile | AI updates `(tile_x, tile_y)` at the end of the walk slide instead of the start. | Reserve destination `(tile_x, tile_y)` on the very first tick of a step; interpolate visually from `prev_tile`. |
| 5 | Sprites bleeding across 4-way split-screen dividers | Blitter clips against full framebuffer instead of `Viewport.screen_rect`. | Enforce hard rectangle clipping against `vp->clip_x0..clip_y1` on every single draw call. |
| 6 | Characters popping in front of pillars or stairs | Rendering entities in spawn order instead of elevation + Y order. | Mandatory Insertion Sort by `(elevation_z << 16) |` (see Section 4.1: full key is `((uint32_t)elevation_z << 16) | (uint16_t)(world_y & 0xFFFF)`) |
| 7 | Generating "mixels" and 200-color blurry AI sprites | Raw diffusion model output pasted straight into assets. | Enforce exact grid downsampling, 16-color hue-shifted palette snapping, binary alpha, and `rpak_packer` validation. |
| 8 | Harsh square-wave chiptune beeps & audio clicks | AI writes trivial `phase > 0.5 ? 1 : -1` loops without envelopes or slewing. | Mandate `lut_sin_interp`, FM/Karplus-Strong engines, exponential ADSR, `vol_lut`, and `slew_param()`. |
| 9 | Abrupt music cut when walking into a house/shop | AI triggers `play_song(HOUSE_BGM)` on every room change. | Keep Village score running continuously; fire `AUD_CMD_SET_ACOUSTIC_SPACE(SPACE_WOOD_INTERIOR)` for 0.85 s low-pass sweep. |
| 10 | Re-introducing villager speech blips | AI associates "Zelda/Stardew" with Animal Crossing/Undertale chatter. | Zero vocal blips on text print; quiet ambience + single 18 ms harp/woodblock confirm on A. |
| 11 | Raw `fwrite(&save_struct)` binary dumps | Fastest lazy C way to write a file; breaks PC ↔ ARM JioPhone sync. | Explicit Little-Endian field packers inside versioned TLV chunks with A/B CRC32 slots. |
| 12 | Giant 1,500-line "God File" (`game.c`) | AI dumps simulation, SDL, audio, and rendering into one file. | Enforce strict modular folders (`core/`, `gfx/`, `audio/`, `net/`, `persist/`, `hal/`) communicating only via VTables. |
| 13 | Silently cutting features or leaving `// TODO` stubs | AI tries to shorten responses by skipping edge cases (like 5s forfeit or stairs). | Reject any patch with TODO placeholders or unrequested feature removals; implement one complete module at a time. |
| 14 | Hardcoding pixel math into combat hitboxes | AI checks `if (abs(p1.px - p2.px) < 24)` — breaks across 16px/32px/64px tiers. | All ranges, noise radii, and sword arcs operate strictly in integer tiles or 256-unit logical coordinates. |
| 15 | Ignoring OS Back-button hijacking on JioPhone / TV | AI binds "Dig" or "Menu" to Escape / Back keys. | Strictly obey the NES/GBA Context-Sensitive D-Pad + A + B + Start mapping from `docs/01_GDD.md`. |

## 9. Mandatory AI Workflow & Pre-Merge Audit Protocol

To get AAA engineering output from AI assistants without losing control of your codebase, run every coding session through this strict 3-Step Loop.

### Step 1: Scoped Context Injection (One Module at a Time)

Never prompt an AI with "Write the whole game now." That guarantees shallow slop. Instead, assign one single vertical task and provide:

* This rules file (`docs/05_AI_RULES_AND_GUARDRAILS.md`).
* The relevant spec section (`02_ENGINE_SPEC.md`, `03_SYNTH_SPEC.md`, or `04_ART_AND_ANIM.md`).
* The exact header files (`hal.h`, `engine_types.h`) the new module must match.
* A single concrete Exit Criterion (e.g., "Implement `src/core/mod_flowfield.c` with a standalone C99 unit test proving a 48×48 destructible maze updates in under 0.2 ms with zero `malloc`.").

### Step 2: Automated Compiler & Sanitizer Gate

Every C99 file written by an AI must pass all three local verification commands before moving on:

```sh
# 1. Strict ISO C99 compile with zero warnings allowed
cc -std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow -O2 ...

# 2. Memory & Undefined Behavior Sanitizer test (catches out-of-bounds & integer overflows)
cc -std=c99 -fsanitize=address,undefined -g ... && ./build/test_runner

# 3. Forbidden-Symbol Audit (verifies zero malloc/float/OS leaks inside core/)
grep -rnE "malloc|calloc|realloc|free\(|float |double |sinf|cosf|SDL_|windows\.h" src/core/ src/audio/
```

(If Command 3 returns a single line inside `src/core/` or `src/audio/`, the patch fails immediately.)

### Step 3: The 10-Point Human Acceptance Checklist

Before merging any AI-generated module, sprite, or music track into your main branch, verify all 10 gates:

* Compiles cleanly with `-std=c99 -Wall -Wextra -Werror -pedantic` and zero AddressSanitizer/UBSan errors?
* Zero heap allocations after startup, and total RAM stays inside the Tier 1 (350 KB) arena budget?
* Zero floating-point math in `src/core/` and `src/audio/`?
* Zero global mutable variables and zero OS/SDK headers leaked outside `src/hal/`?
* 100% Logical Resolution Independence (256 units/tile, normalized 0..255 `anim_phase`, identical across Tier 0–3)?
* 4-Way Split-Screen Tested (viewport clipping tight, zero quadrant bleed, single unified music bed)?
* Game Feel Verified (4-frame input buffer, tap-to-turn, 3-frame hitstop, smear arcs, Y-sorting behind pillars)?
* Audio Continuity Verified (zero speaker clicks, smooth indoor low-pass sweep, 4-stage major zone fade, zero villager voices)?
* Persistence & Crossplay Safe (Little-Endian TLV serialization, A/B CRC32 slots, `SessionWorldState` vs `PlayerProfile` strictly respected)?
* Art Discipline Verified (zero mixels, zero blurry AA edges, strict 16-color hue-shifted Tier 0/1 palettes, passed `rpak_packer`)?

You now have the complete, bulletproof 5-Document Engineering Suite (`01_GDD.md` through `05_AI_RULES_AND_GUARDRAILS.md`). Every rule is concrete, testable, and ready to drop straight into your repository to keep both human and AI development locked at AAA bare-metal quality.


---

## v1.1 Locked Patch Addendum (2026-12-29 — Binding Override)

Read [`docs/PHASE0_LOCKED_DECISIONS.md`](docs/PHASE0_LOCKED_DECISIONS.md) alongside this constitution. Key binding overrides:
1. **Official Title & Zero-Slogan Rule:** Official title is **`Zaid Asim`**. NEVER add slogans, subtitles, or greetings (e.g., "Welcome to the Village", "The Legend of Zaid Asim").
2. **Character Customization:** 8 compact bytes inside `PlayerProfile` (`body_archetype`, `skin_tone`, `hair_style`, `hair_color`, `tunic_palette`, `boots_accent`, `cloak_style`, `reserved_flags`) + 12-byte ASCII name; accessible on New Profile, House Mirror, and Lina's Tailor Shop.
3. **Log Rotation:** Write verbatim transcripts into `logs/sessions/session_NNN_*.md` indexed by `logs/INDEX.md` (legacy Turns 1–4 remain in `logs/chat_transcript.md`).
4. **GitHub Pages Previews:** Every playable milestone publishes a standalone HTML5/WASM build into `builds/vN/` (`index.html`, `.js`, `.wasm`, `.rpak`) and updates root `index.html` (newest first, `.nojekyll` present).
5. **Exact Step Math:** `STEP_MAX = 240` (Walk `20` = 12t, Dash `40` = 6t, Stairs/Patrol `15` = 16t, Hunt `24` = 10t, Investigate `19` = 13t).
6. **Zero `__attribute__((packed))`:** Natural C structs in RAM; explicit Little-Endian byte packers on wire/disk.
7. **ROM + Delta `RoomInstance` & Scratch Flow-Fields:** Read-only `const` ROM base maps + `< 1.5 KB` mutable delta per room; sequential BFS in `FrameScratchArena` (up to `64×64`).
8. **Zero-Portrait Pure Pokémon Dialogue:** Full-width bottom text box, silent text reveal, zero talking blips, optional paper-scroll tick defaults OFF.
9. **Short Night & Zero-Penalty Midnight:** 10-min day (`7.5m` day, `1.5m` dusk, `1.0m` night); sleep never skips the day; reaching `00:00` in a dungeon wakes you safely in bed with 100% loot intact.
10. **Double-Tap Dungeon Dash:** Tap-release-tap same direction within `12` ticks (`200 ms`) triggers 1-tile Dash (`6t`, `24t` cooldown); `A = Sword`, `B = Pickaxe`, `Start = Pause/Map`.
11. **Use Parallel Subagents for Major Tasks:** Delegate independent modules, tools, art/map generators, DSP audio, renderer backends, and audits to multiple parallel subagents (`invoke_subagent`) to achieve higher quality, thoroughness, and verification. Give each subagent strict non-overlapping file ownership and verify all outputs together under strict ISO C99 + ASan/UBSan + forbidden-symbol grep gates before committing.
12. **Persist Every New User Rule into `AGENTS.md`:** Whenever the user specifies a new standing preference, workflow rule, or engineering constraint, append it to `AGENTS.md`, mirror it byte-for-byte to `docs/05_AI_RULES_AND_GUARDRAILS.md`, and log it in `logs/action_log.md`.
13. **Hand-Crafted Pixel-by-Pixel Animations & Mandatory Visual Inspection:** Craft every animation frame by frame (explicit pixel-by-pixel stepping for feet, arms, chest breathing, sword arcs, pickaxe swings, and Stalker motion — zero lazy copy/shift/blob shortcuts or overlapping artifacts). Always render zoomed contact sheets / framebuffer PNGs during builds and visually inspect them before shipping, iterating until clean.
14. **End-of-Run Questions & Advice List:** Proceed autonomously through each run without unnecessary mid-run blocking, then conclude every completed run with a clear list of every open design/technical/art question or preference for the user's review and advice.
15. **Mandatory Visual Craftsmanship Gate (`docs/06_VISUAL_CRAFTSMANSHIP.md`):** Follow `docs/06_VISUAL_CRAFTSMANSHIP.md` on ALL sprites, animations, tiles, dungeons, and village maps. Never draw crude geometric primitives or random noise textures; author explicit indexed pixel matrices inside `assets_src/sprites/` and `assets_src/tiles/`; craft genuine pixel-by-pixel animations (sub-pixel shading shifts, secondary lag, locked `(8,22)` foot anchor, zero duplicate-frame padding); render mandatory 3–4 px cast wall drop-shadows onto floors south/east of walls; and ALWAYS inspect `build/visual_audit/` PNG sheets before publishing any `builds/vN/`.
16. **Recommended Compute / Effort Tier Before Tasks:** Before starting any new task, tell the user which **Gemini Helium** effort tier to select so they can conserve usage:
    - **Low:** Huge/repetitive/mechanical tasks (boilerplate data entry, doc formatting, simple renames, routine log/git sync).
    - **Medium (Helium Medium):** Moderate engineering tasks (standard module implementation, integration, build/test wiring, routine bug fixes).
    - **High:** Complex tasks (tricky DSP/rendering/multi-elevation/netcode logic, subtle bug debugging, visual pixel-art polish audits).
    - **Extra High:** Very high-stakes or critical tasks (core architecture redesigns, memory/UB security audits, hard crossplay desyncs).
17. **External Asset & Audio Pack Ingestion (`docs/07_ASSET_AND_AUDIO_INGESTION.md`):** Never ship raw PNG/WAV/OGG/MP3 files in the runtime. Stage zips into gitignored `build/raw_unpacked/`, document licenses in `docs/ASSETS_LICENSES.md`, strictly reject isometric assets, perceptually remap selected 3/4 top-down sprites/tiles in OKLab onto our hue-shifted 16-color semantic slots, snap foot anchors, pack into native C99 4bpp `.rpak` (`≤ 450 KB` Tier 1), and transcribe/reverse-engineer reference audio into pure C99 DSP synth tables. Never commit `raw_packs/` or `build/ingestion_audit/` / `build/audio_audit/` to Git.
