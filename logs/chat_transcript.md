# Verbatim Chat Transcript

Every user prompt and final assistant response is recorded verbatim here (no summarizing or truncating). Credentials, tokens, and hidden internal system instructions / raw private chain-of-thought are excluded.

---

## Session 001 — Turn 1 — 2026-12-29T17:01:29Z

### USER (Verbatim)

````text
PROJECT RELIC — AI Engineering Constitution, Anti-Slop Laws & Execution Guardrails (docs/05_AI_RULES_AND_GUARDRAILS.md)
Document Status: v1.0 — Binding Ruleset for All AI Coding, Art, Audio, and Design Assistants
Intended Usage: Place in repository root as AGENTS.md or docs/05_AI_RULES_AND_GUARDRAILS.md and feed directly into every AI session before generating a single line of code, sprite, or song.
Enforcement Level: ZERO TOLERANCE. Any AI output violating a HARD LAW in this document must be rejected and regenerated immediately.
1. The Supreme AI Charter (Zero-Drift & Anti-Slop Laws)
AI models naturally drift toward generic "average internet indie game" habits: bloated web-style abstractions, floating-point shortcuts, neon placeholder themes, ugly unfiltered chiptune beeps, blurry fake pixel art, and half-finished // TODO stubs. This document exists to override those default instincts completely.
1.1 Canonical Source of Truth Hierarchy
Before writing code or generating assets, the AI must obey the locked architectural specs in strict priority order:
 * docs/05_AI_RULES_AND_GUARDRAILS.md (This document — non-negotiable engineering & quality gates)
 * docs/02_ENGINE_SPEC.md (Bare-metal modular C99 engine, static arenas, tiered rendering, persistence)
 * docs/03_SYNTH_SPEC.md (v2.0) (100% procedural C99 DSP audio, zero abrupt cuts, zero villager voices)
 * docs/04_ART_AND_ANIM.md (Hand-crafted multi-tier pixel art, 16-color palette rules, 60 FPS animations, .rpak)
 * docs/01_GDD.md (Core loop, grid movement, 20 villagers, 3 Stalkers, Village Gym, multiplayer asymmetry)
1.2 The Anti-Slop Creative Creed (Banned Tropes)
An AI assistant is strictly forbidden from introducing any of the following clichés:
 * NO Neon / Cyberpunk / Generic "Valley" Aesthetics: The tone is pure classic Legend of Zelda ancient adventure—weathered limestone temples, mossy ruins, warm hearth wood, hammered steel, and subterranean vaults.
 * NO Passive "Money-Per-Second" Idle Mechanics or Village Economy Spreadsheets: Gold and relics are earned strictly through dungeon heists, digging, treasure vaults, and Village Gym triumphs.
 * NO Dungeon Bosses: Endless dungeons are pure exploration, digging, and Stalker evasion heists. All boss battles belong strictly inside the Village Gym.
 * NO Robotic Villager Speech / Talking Blips: Dialogue prints quietly over village music and environmental ambience. Never add per-letter voice chatter or animated flapping dialogue mouths.
 * NO Abrupt Music Switching: Walking into a house or shop never stops or swaps the Village song.
 * NO Placeholder "Stub" Submissions: Never output // TODO: implement collision later, // simplified for brevity, or dummy empty functions unless explicitly instructed to scaffold an empty header. Every implemented module must be complete, compilable, and runnable.
2. Bare-Metal C99 Coding Constitution (Hard Technical Limits)
Every line of engine code inside src/core/, src/gfx/, src/audio/, src/net/, src/assets/, and src/persist/ must compile cleanly under strict ISO C99:
-std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow

2.1 Banned vs. Required Engineering Practices
| Category | BANNED (Instant Rejection) | REQUIRED (Mandatory Standard) |
|---|---|---|
| Heap Memory | Calling malloc, calloc, realloc, or free anywhere after engine_init(). | Allocate ONE memory block via hal_alloc_block() at startup and partition into PermanentArena, SessionArena, MediaArena, and FrameScratchArena. |
| Floating-Point Math | Using float, double, sinf(), cosf(), sqrtf(), or math.h inside src/core/ or src/audio/. | Strict integer & fixed-point math (8.8 Logical World Units, Q15 audio samples, Q0.32 phase accumulators, sin_lut[256], vol_lut[256]). |
| Global Mutable State | Static or global mutable variables (static Player players[4];, int current_room;). | Zero mutable globals. Pass EngineContext *ctx or explicit subsystem state pointers so local split-screen, unit tests, and headless servers run side-by-side cleanly. |
| External Libraries in Core | Including SDL.h, windows.h, pthread.h, sys/socket.h, or Emscripten headers outside src/hal/. | Core modules include ONLY standard C99 headers (stdint.h, stddef.h, stdbool.h, string.h). All OS/hardware calls route strictly through hal.h or VTables. |
| Screen Dimensions in Logic | Hardcoding 320, 240, 16, or pixel offsets inside src/core/. | Core logic speaks exclusively in Logical Tile Units (1 Tile = 256 Units) and normalized anim_phase (0..255). |
| Raw Struct Serialization | Writing/reading saves or network packets with fwrite(&player, sizeof(Player), 1, f) or raw pointer casts. | Explicit byte-by-byte Little-Endian packers (write_u16_le, read_u32_le) inside TLV chunks with CRC32 checksums. |
| Variable-Length Arrays / Recursion | C99 VLAs (int grid[w][h];) or deep recursion (stack overflow risk on smartwatches/WASM). | Fixed compile-time capacity arrays (#define MAX_ROOMS 4) and iterative loops with explicit ring buffers inside FrameScratchArena. |
2.2 Concrete Code Law Example (DO vs. DON'T)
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

2.3 Hard Memory Ceiling Enforcement
Before finishing any subsystem, the AI must calculate and report sizeof() for every newly introduced struct and verify it stays inside the Tier 1 budget:
 * Total Tier 1 Running Engine: Must remain at most 350 KB (Permanent 32 KB + Session 54 KB + Media 248 KB + Scratch 16 KB).
 * Dedicated Headless Server: Must remain at most 128 KB (zero MediaArena).
 * Tile Cell: Strictly 4 bytes (TileCell).
 * Unified Actor: Strictly at most 48 bytes (Actor).
3. Physics, Movement & Combat Laws (Preventing Clunky or Floaty Gameplay)
AI coding assistants constantly ruin top-down 2D game feel by either making movement "slippery/floaty" or making grid movement feel "stiff and unresponsive." Every physics and combat function must obey these exact rules.
3.1 Grid-Locked Smooth Movement (Pokémon GBA Precision)
 * Authoritative Integer Grid + Sub-Tile Interpolation: Every actor owns an authoritative (tile_x, tile_y) and (prev_tile_x, prev_tile_y) plus step_progress (255 down to 0).
   * The moment a player commits to stepping East from (5, 5) to (6, 5), the simulation immediately reserves (6, 5) as (tile_x, tile_y), sets (prev_tile_x, prev_tile_y) = (5, 5), and sets step_progress = 255. This prevents two actors from stepping onto the same tile simultaneously!
   * Visual logical coordinate for rendering:
     int32_t cur_wx  = (int32_t)a->tile_x * 256;
int32_t prev_wx = (int32_t)a->prev_tile_x * 256;
int32_t render_wx = cur_wx + (((prev_wx - cur_wx) * (int32_t)a->step_progress) >> 8);

 * Locked Cadence Speeds (60 Hz Ticks):
   * Normal Walk: 12 ticks/tile (step_speed = 21).
   * Dash / Sprint: 6 ticks/tile (step_speed = 43).
   * Climbing Stairs: 16 ticks/tile (step_speed = 16).
   * Stalker Patrol: 16 ticks/tile | Investigate: 13 ticks/tile | Hunt: 10 ticks/tile.
 * Mandatory 4-Frame Input Buffering (Anti-Clunkiness Rule): If the player presses a new directional key while step_progress is within the final 4 ticks of a step, store it in buffered_dir and immediately launch the next step on the exact arrival tick (step_progress == 0). Never drop directional inputs during the end of a step.
 * Mandatory Tap-to-Turn: Holding a new direction for fewer than 3 ticks pivots facing_dir without moving off the tile, allowing pinpoint sword aiming and wall digging in 1-tile hallways.
3.2 Elevation (z = 0..3) & Collision Laws
 * No Free-Form AABB Physics Soup: Never write floating-point bounding-box sliding physics or circle-vs-polygon solvers. All collision is exact tile occupancy + elevation comparison.
 * Same-Elevation Collision: Two actors or an actor and a wall collide ONLY when actor_a.elevation_z == actor_b.elevation_z. Walking under an elevated bridge (z = 0 under z = 1) must never block movement.
 * Stair Transitions: Entering a TILE_STAIRS_UP tile increments elevation_z cleanly; TILE_STAIRS_DOWN decrements elevation_z. Prevent stair oscillation by checking entry direction.
3.3 Combat, Digging & Stalker AI Rules
 * Phase-Locked Hitboxes: Sword combo hitboxes activate strictly via normalized anim_phase (48..144), NEVER via renderer frame counters.
 * 3-Hit Combo Window: Hit 1 (12 ticks) → Hit 2 (13 ticks) → Hit 3 (20 ticks). Pressing A during the late active/recovery window queues the next hit seamlessly.
 * Mandatory Hitstop: Every confirmed sword impact or shattered rock sets hitstop_ticks = 3 on both attacker and target and emits AudioVisSync.impact_flash. Never omit hitstop—it is what makes pixel combat feel weighty.
 * Zero Per-Frame A Pathfinding:* AI assistants love writing slow heap-allocated A* loops. BANNED. All 3 Stalkers and all dungeon-going Villagers must navigate strictly via the room's shared 2,304-byte BFS Flow Field (flow_dist[48 * 48]) computed inside FrameScratchArena ONLY when flow_dirty == 1 (tile dug or target changed tile).
 * Mandatory Trapper Offset: Stalker 2 (The Trapper) must compute its target tile 4 tiles ahead of the pursued player's facing_dir (clamped to nearest walkable tile) so it actively flanks instead of following blindly behind Stalker 1.
 * Downed & 5-Second Forfeit: At 0 HP, never teleport the player instantly to the village. Enter STATE_DOWNED, clear Stalker aggro on that player, start state_timer = 300 (5.0 seconds at 60 Hz), allow adjacent human or villager revives (120 ticks), and unlock Hold B to Forfeit once state_timer == 0.
4. Rendering, 4-Way Split-Screen & Multi-Tier Visual Laws
4.1 Where AI Blunders in 2D Renderers (And How to Stop It)
 * Viewport Bleeding in Split-Screen: AI routinely writes sprite blitters that clip only against (0, 0, SCREEN_W, SCREEN_H) instead of the active quadrant's Viewport.screen_rect. In 4-way split-screen, this causes P1's sword slash to draw right over P2's face.
   * HARD LAW: Every tile draw, sprite draw, particle draw, and HUD draw MUST clip strictly against vp->clip_x0, vp->clip_y0, vp->clip_x1, vp->clip_y1.
 * Broken Y-Sorting: Drawing entities in array order (for (i = 0; i < count; i++)) makes players draw behind villagers standing north of them and in front of temple pillars they are supposed to walk behind.
   * HARD LAW: Every visible entity and tall architectural prop must enter FrameScratchArena and sort via Insertion Sort by sort_key = ((uint32_t)elevation_z << 16) | (uint16_t)(world_y & 0xFFFF) before Pass 2 draws a single pixel.
 * Hardcoding Single-Tier Pixel Sizes: Never assume 16x16 inside mod_sim, and never assume RGBA8888 inside Tier 0/1 code.
   * HARD LAW: Tier 0/1 software blitters unpack 4bpp indexed bytes (2 pixels/byte, index 0 transparent) directly into uint16_t RGB565 framebuffers.
 * Unfair PC Camera Advantage: Never expose tiles outside the player's logical dungeon torch visibility radius (7 tiles base, 9 tiles with Companion Sera) on Tier 2/3 widescreen monitors.
5. AI Pixel Art & Animation Generation Protocol (Zero "AI Art Slop")
AI image generators (Midjourney, Flux, Imagen, Stable Diffusion, DALL-E) do not natively output usable game pixel art. Left unchecked, they generate "AI pixel slop": inconsistent pixel sizes (mixels), blurry anti-aliased edges, muddy 400-color gradients, floating misaligned feet, and overly busy noisy backgrounds that look hideous on a 320×240 screen.
Any AI tool generating or assisting with art for Project Relic MUST follow this strict 5-stage pipeline.
5.1 The Seven Deadly Sins of AI Pixel Art (Instant Rejection)
Reject and discard any sprite or tile exhibiting ANY of these flaws:
 * Mixels (Mixed Pixel Grids): One part of a sword has 2×2 pixel blocks while the hilt has 1×1 pixels. Every pixel must sit cleanly on the exact target grid (16×16, 32×32, or 64×64).
 * Fuzzy Anti-Aliasing / Soft Gradients: Semi-transparent alpha fringes around sprite edges. All sprite edges must be 100% hard binary alpha (either fully opaque or Index 0 transparent).
 * Palette Explosion: A Tier 1 sprite containing 35 shades of green instead of a crisp 4-step hue-shifted ramp. Tier 0/1 sprites are strictly capped at 16 colors total (including transparency).
 * Pure Black (#000000) Outlines Everywhere: Ground tiles must have zero dark outlines; entity outlines must be rich hue-shifted deep indigo or warm umber (Index 1), never harsh flat black.
 * Pillow Shading & Muddy Gray Shadows: Shading evenly around every edge without a clear top-left/overhead light direction, or darkening colors toward gray instead of hue-shifting shadows cooler and highlights warmer.
 * Floating / Drifting Anchors: Feet shifting left/right/up/down between animation frames, causing the character to vibrate wildly on the grid. Feet must lock cleanly to (anchor_x, anchor_y).
 * AI Video/Morph Interpolation for Animations: Never feed pixel art into an AI video generator to create walking or slashing animations—it melts pixels into blurry soup. Animations must be authored as discrete crisp keyframes + separate geometric smear arcs.
5.2 Mandatory Prompting & Post-Processing Pipeline for AI-Assisted Art
When using generative AI to draft art concepts or base sprites:
 * Generate Concept/Silhouette First, Never Raw Direct-to-Game PNGs: Prompt explicitly for: "flat 2D orthographic 3/4 top-down classic GBA Zelda pixel art, crisp hard pixel edges, zero anti-aliasing, solid flat magenta background, limited 16-color earthy ancient palette, top-left lighting, clear silhouette, no glow effects, no 3D shading."
 * Strict Grid Downsampling (Nearest-Neighbor / Pixel-Snap): Downscale cleanly onto the exact target pixel grid (16×24, 32×48, or 64×96) using grid-aligned center sampling—never bilinear or bicubic filtering.
 * Hard Palette Quantization & Slot Mapping: Snap every pixel strictly to the project's master 16-color hue-shifted palette (ensuring Index 0 = transparent, Index 1 = hue-shifted outline, Indices 5–8 = swappable tunic ramp).
 * Manual / Script Cleanup Pass: Remove stray orphan 1-pixel noise ("jaggies"), verify clean silhouettes at 100% zoom, and verify horizontal symmetry for DIR_EAST → DIR_WEST blitter flipping.
 * Separate Modular Layers: Never bake a sword, pickaxe, or villager hat permanently into the body spritesheet. Export Body, Hair/Hat, Tool, and Smear Arc as separate clean sheets so upgrades and 20 unique villagers work seamlessly.
 * tools/rpak_packer Gate: Every asset must pass rpak_packer validation (even width, palette ceiling, anchor bounds, fallback ID present) before entering the build.
6. Procedural C99 Audio & Musical Continuity Laws
AI models asked to write "C game music" almost always commit four terrible blunders: (1) writing harsh unfiltered square waves that hurt the ears, (2) using float sinf() inside the audio callback, (3) hard-cutting tracks on room transitions, and (4) writing a repetitive 4-bar nursery-rhyme loop.
6.1 Non-Negotiable Audio Engineering Rules
 * 0 KB of Audio Files: Never load WAV, MP3, OGG, or MIDI files from disk. Every note, drum, river wave, and steel clash is synthesized live in src/audio/ using fixed-point C99 math.
 * Strict Zero-Click Law: Every volume change, fade, pan shift, and filter cutoff change MUST run through slew_param() per sample (or per 8 samples) and index the logarithmic vol_lut[256] curve. Linear volume ramps and instant register jumps are BANNED.
 * No Raw Square Beeps: Melodies must use the 2-Operator FM Engine (with breath/vibrato envelopes) or Karplus-Strong Physical String Engine (for acoustic harps and lutes)—never raw unshaped square waves.
 * Organic Continuity Law (Zero Abrupt Cuts):
   * Entering a Player House, Blacksmith, or Soup Pavilion keeps the Village score running continuously and smoothly sweeps the Indoor SVF Low-Pass Filter (18,000 Hz → 2,600 Hz over 0.85 s).
   * Crossing major zone boundaries (Village ↔ Temple ↔ Dungeon ↔ Gym) MUST execute the 4-stage pipeline: Logarithmic Fade-Out (1.8–2.8 s) → Atmospheric Breath (0.8–1.5 s ambience only) → Gentle Bar-1 Entrance (1.2–2.2 s), protected by doorway hysteresis.
   * Stalker tension (0..255) slews parallel beat-locked percussion/bass layers smoothly without switching songs.
 * Long-Form Composition Rule: Every major score must span 2.5 to 4.5 minutes via macro-arranged 4-bar patterns (Intro → Theme A → Theme B → Quiet Bridge → Reprise). Dungeon tracks must leave at least 30% rhythmic silence/breathing space so cavern drips, pickaxe echoes, and Stalker steps stand out.
 * Zero Villager Speech Blips: Never implement per-character voice blips or talking sounds. Dialogue is clean and silent over the world soundscape, with a soft 18 ms harp/woodblock confirm on page turn.
 * Split-Screen Single-Music-Bed Law: Never mix two different songs simultaneously in 4-way split-screen. Select one highest-drama music bed with a 4-second hysteresis lock, and gently stereo-pan SFX per quadrant.
7. Multiplayer, NPC Authority & Persistence Laws
7.1 Zero-Conflict Asymmetry Rules
AI assistants writing multiplayer code frequently break synchronization when two players have different save files, unlocked gear, or stand in different rooms. Every networking PR must enforce:
 * SessionWorldState vs. PlayerProfile Firewall:
   * World clock (day_number, world_minute), physical bridges/gates, all 20 NpcRuntime positions, active dungeon tile deltas, and Stalkers belong strictly to the Session Authority.
   * Owned weapons, pickaxes, max hearts, banked gems, house furniture layouts, shop unlock tiers, and villager friendship levels belong strictly to each player's own PlayerProfile.
 * Deterministic NPC Scheduling (Zero Wasted Bandwidth): Never broadcast idle village NPC positions at 20 Hz. Clients compute idle villager positions deterministically from the authoritative world_minute and ROM ScheduleEntry tables, syncing only state transitions (e.g., mira.assigned_owner = Player_A).
 * Zero Blocking Sockets: Never call blocking recv(), connect(), or DNS lookups on the 60 Hz simulation thread. All NetTransportVTable calls must be strictly non-blocking with ring-buffered queues.
 * Split-Screen Multiplexing: Local 1–4 split-screen players share one single network socket, packing up to 4 NetPlayerPacket entries (12 bytes each) into one multiplexed frame.
 * Midnight Instance Safety: On 00:00 rollover, mark occupied dungeon instances as EXPIRING (occupants faint cleanly) while newly entering players immediately allocate a fresh, refilled Day N+1 instance.
7.2 Crash-Safe Persistence Rules
 * Endian-Safe TLV Chunks Only: Every save chunk starts with { uint32_t tag, uint16_t version, uint16_t length } and writes multi-byte fields strictly in Little-Endian. Unknown chunks must be cleanly skipped via offset += length.
 * Double-Buffered A/B Slots + CRC32: Never overwrite the single active save file in place. Write exclusively to the older slot (save_a.bin or save_b.bin), flush atomically via hal_storage_write_atomic(), verify CRC32, and increment generation_id.
8. The AI Blunder & "Slop" Red-Flag Catalog (15 Classic Failure Modes)
Use this diagnostic table to catch and kill AI mistakes the second they appear in generated code, art, or audio:
| # | Classic AI Blunder ("Slop Symptom") | Why AI Commits This Mistake | Mandatory Project Relic Fix |
|---|---|---|---|
| 1 | Sneaking malloc() or float into mod_sim / mod_audio | Standard C tutorials default to heap pointers and float dt. | Replace immediately with static arena offsets and 8.8 / Q15 fixed-point integers. |
| 2 | Variable-timestep movement (pos += speed * dt) | Common Unity/SDL beginner pattern. | Lock simulation strictly to SIM_TICK_US = 16666 with accumulator loop and alpha visual interpolation. |
| 3 | Writing slow A per Stalker every frame* | AI defaults to textbook A* whenever it hears "pathfinding." | Delete A*. Use the single shared 2,304-byte room_rebuild_flow_field() BFS grid triggered only on flow_dirty. |
| 4 | Two players or a Stalker stepping onto the same tile | AI updates (tile_x, tile_y) at the end of the walk slide instead of the start. | Reserve destination (tile_x, tile_y) on the very first tick of a step; interpolate visually from prev_tile. |
| 5 | Sprites bleeding across 4-way split-screen dividers | Blitter clips against full framebuffer instead of Viewport.screen_rect. | Enforce hard rectangle clipping against vp->clip_x0..clip_y1 on every single draw call. |
| 6 | Characters popping in front of pillars or stairs | Rendering entities in spawn order instead of elevation + Y order. | Mandatory Insertion Sort by `(elevation_z << 16) |
| 7 | Generating "mixels" and 200-color blurry AI sprites | Raw diffusion model output pasted straight into assets. | Enforce exact grid downsampling, 16-color hue-shifted palette snapping, binary alpha, and rpak_packer validation. |
| 8 | Harsh square-wave chiptune beeps & audio clicks | AI writes trivial phase > 0.5 ? 1 : -1 loops without envelopes or slewing. | Mandate lut_sin_interp, FM/Karplus-Strong engines, exponential ADSR, vol_lut, and slew_param(). |
| 9 | Abrupt music cut when walking into a house/shop | AI triggers play_song(HOUSE_BGM) on every room change. | Keep Village score running continuously; fire AUD_CMD_SET_ACOUSTIC_SPACE(SPACE_WOOD_INTERIOR) for 0.85 s low-pass sweep. |
| 10 | Re-introducing villager speech blips | AI associates "Zelda/Stardew" with Animal Crossing/Undertale chatter. | Zero vocal blips on text print; quiet ambience + single 18 ms harp/woodblock confirm on A. |
| 11 | Raw fwrite(&save_struct) binary dumps | Fastest lazy C way to write a file; breaks PC ↔ ARM JioPhone sync. | Explicit Little-Endian field packers inside versioned TLV chunks with A/B CRC32 slots. |
| 12 | Giant 1,500-line "God File" (game.c) | AI dumps simulation, SDL, audio, and rendering into one file. | Enforce strict modular folders (core/, gfx/, audio/, net/, persist/, hal/) communicating only via VTables. |
| 13 | Silently cutting features or leaving // TODO stubs | AI tries to shorten responses by skipping edge cases (like 5s forfeit or stairs). | Reject any patch with TODO placeholders or unrequested feature removals; implement one complete module at a time. |
| 14 | Hardcoding pixel math into combat hitboxes | AI checks if (abs(p1.px - p2.px) < 24) — breaks across 16px/32px/64px tiers. | All ranges, noise radii, and sword arcs operate strictly in integer tiles or 256-unit logical coordinates. |
| 15 | Ignoring OS Back-button hijacking on JioPhone / TV | AI binds "Dig" or "Menu" to Escape / Back keys. | Strictly obey the NES/GBA Context-Sensitive D-Pad + A + B + Start mapping from docs/01_GDD.md. |
9. Mandatory AI Workflow & Pre-Merge Audit Protocol
To get AAA engineering output from AI assistants without losing control of your codebase, run every coding session through this strict 3-Step Loop.
Step 1: Scoped Context Injection (One Module at a Time)
Never prompt an AI with "Write the whole game now." That guarantees shallow slop. Instead, assign one single vertical task and provide:
 * This rules file (docs/05_AI_RULES_AND_GUARDRAILS.md).
 * The relevant spec section (02_ENGINE_SPEC.md, 03_SYNTH_SPEC.md, or 04_ART_AND_ANIM.md).
 * The exact header files (hal.h, engine_types.h) the new module must match.
 * A single concrete Exit Criterion (e.g., "Implement src/core/mod_flowfield.c with a standalone C99 unit test proving a 48×48 destructible maze updates in under 0.2 ms with zero malloc.").
Step 2: Automated Compiler & Sanitizer Gate
Every C99 file written by an AI must pass all three local verification commands before moving on:
# 1. Strict ISO C99 compile with zero warnings allowed
cc -std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow -O2 ...

# 2. Memory & Undefined Behavior Sanitizer test (catches out-of-bounds & integer overflows)
cc -std=c99 -fsanitize=address,undefined -g ... && ./build/test_runner

# 3. Forbidden-Symbol Audit (verifies zero malloc/float/OS leaks inside core/)
grep -rnE "malloc|calloc|realloc|free\(|float |double |sinf|cosf|SDL_|windows\.h" src/core/ src/audio/

(If Command 3 returns a single line inside src/core/ or src/audio/, the patch fails immediately.)
Step 3: The 10-Point Human Acceptance Checklist
Before merging any AI-generated module, sprite, or music track into your main branch, verify all 10 gates:
 * Compiles cleanly with -std=c99 -Wall -Wextra -Werror -pedantic and zero AddressSanitizer/UBSan errors?
 * Zero heap allocations after startup, and total RAM stays inside the Tier 1 (350 KB) arena budget?
 * Zero floating-point math in src/core/ and src/audio/?
 * Zero global mutable variables and zero OS/SDK headers leaked outside src/hal/?
 * 100% Logical Resolution Independence (256 units/tile, normalized 0..255 anim_phase, identical across Tier 0–3)?
 * 4-Way Split-Screen Tested (viewport clipping tight, zero quadrant bleed, single unified music bed)?
 * Game Feel Verified (4-frame input buffer, tap-to-turn, 3-frame hitstop, smear arcs, Y-sorting behind pillars)?
 * Audio Continuity Verified (zero speaker clicks, smooth indoor low-pass sweep, 4-stage major zone fade, zero villager voices)?
 * Persistence & Crossplay Safe (Little-Endian TLV serialization, A/B CRC32 slots, SessionWorldState vs PlayerProfile strictly respected)?
 * Art Discipline Verified (zero mixels, zero blurry AA edges, strict 16-color hue-shifted Tier 0/1 palettes, passed rpak_packer)?
You now have the complete, bulletproof 5-Document Engineering Suite (01_GDD.md through 05_AI_RULES_AND_GUARDRAILS.md). Every rule is concrete, testable, and ready to drop straight into your repository to keep both human and AI development locked at AAA bare-metal quality.




Store it in agents.md and make it compulsory for an ai agent to readaand follow it every single time for every single task plan or other undertakings and you too understand this

Also maintain a good record of all the logs all the things you did all the changes humid all the things you eated how you did that how you thought about it expose everything and right every chat every prompt I give you every thing you said me exact exact what were no concise summary extra I want complete thing to be uploaded and don't store anything in your brain anti gravity brain and not even the sources upload every single thing as I am going to use multiple agents on the star every work should be sink hai so for regularly for every changes you made a regularly push it on the get up and almost expose everything everything and every fire every source every model everything just go
````

### ASSISTANT (Verbatim)

````markdown
Done — the constitution is stored in the repository and enforced for all future agent sessions, with full verbatim logging and Git sync configured directly in `zaid-asim/Stormofkings` (nothing written to the Antigravity brain directory).

### What Was Created & Pushed
- [AGENTS.md](file:///home/antigravity/zaid-asim/Stormofkings/AGENTS.md): Compulsory preamble requiring every AI agent to read and obey the constitution on every task, plan, code edit, asset, or audio change, plus the mandatory repo-only logging and Git push workflow, followed by the full Project Relic v1.0 Engineering Constitution.
- [05_AI_RULES_AND_GUARDRAILS.md](file:///home/antigravity/zaid-asim/Stormofkings/docs/05_AI_RULES_AND_GUARDRAILS.md): Byte-for-byte mirror of [AGENTS.md](file:///home/antigravity/zaid-asim/Stormofkings/AGENTS.md) so both canonical paths resolve identically.
- [logs/README.md](file:///home/antigravity/zaid-asim/Stormofkings/logs/README.md): Multi-agent logging and Git sync protocol.
- [logs/chat_transcript.md](file:///home/antigravity/zaid-asim/Stormofkings/logs/chat_transcript.md): Verbatim transcript containing your exact prompt and this exact response.
- [logs/action_log.md](file:///home/antigravity/zaid-asim/Stormofkings/logs/action_log.md): Chronological record of all commands executed, files created, high-level engineering rationale, and Git sync notes.

### Constitution Acknowledged
I understand and will enforce all hard laws on every subsequent task in this repository:
- Strict ISO C99 (`-std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow`), ASan/UBSan checks, and forbidden-symbol audits inside `src/core/` and `src/audio/`.
- Static arenas only (no heap allocation after `engine_init()`), fixed-point integer math (no floats or `math.h` in `src/core/` or `src/audio/`), zero mutable globals, OS/SDK headers strictly inside `src/hal/`, and Tier 1/headless memory ceilings (≤ 350 KB / ≤ 128 KB, `TileCell` = 4 B, `Actor` ≤ 48 B).
- Grid-locked smooth movement with immediate destination reservation, 4-frame input buffering, tap-to-turn, elevation-aware collision, phase-locked hitboxes with 3-frame hitstop, shared BFS flow-field pathfinding (no A*), Trapper 4-tile offset, and 5-second downed/forfeit flow.
- Strict split-screen viewport clipping, elevation+Y insertion sorting, 4bpp RGB565 Tier 0/1 rendering, torch visibility parity, 16-color pixel-art discipline via `rpak_packer`, procedural C99 zero-click audio with indoor LPF sweep and 4-stage zone fades (zero villager speech blips), and endian-safe TLV A/B CRC32 persistence with `SessionWorldState` vs `PlayerProfile` separation.
- No placeholder `// TODO` stubs and no neon/idle/dungeon-boss clichés.

### Notes on Scope & Logging
- **Missing referenced specs:** `docs/01_GDD.md`, `docs/02_ENGINE_SPEC.md`, `docs/03_SYNTH_SPEC.md`, and `docs/04_ART_AND_ANIM.md` are referenced in the priority hierarchy but are not yet in the repository. Per the anti-slop law, no stub files were created for them—upload or paste them whenever you are ready.
- **Logging boundaries:** Every prompt, response, file change, command, exit code, and high-level rationale is recorded verbatim inside `logs/` and pushed to GitHub. Credentials, tokens, and hidden internal system instructions / raw private chain-of-thought are excluded.
- **Git sync:** All five files have been committed and pushed to `origin/main` so any other agent pulling the repo sees the exact same rules and logs immediately.
````

---

## Session 001 — Turn 2 — 2026-12-29T17:05:45Z

### USER (Verbatim)

````text
So these is the doc 1


PROJECT RELIC — Master Game Design & Technical Architecture Document (docs/01_GDD.md)
Document Status: v1.0 — Standalone Master Specification
Target Architecture: Pure Scratch C99 (Zero Engine Bloat)
Target Platforms: PC (Windows/Linux/macOS), Linux Smart TVs & Set-Top Boxes, JioPhone (KaiOS / WebAssembly), Smartwatches
Core Runtime Targets: Locked 60 FPS | Kilobyte-Scale Simulation RAM | 100% Procedural C Audio | 1–4 Local Split-Screen + Universal Online/LAN Crossplay
1. Executive Overview & Core Pillars
1.1 What This Game Is
Project Relic (working title) is a classic top-down 2D ancient-world action-adventure and dungeon-heist RPG inspired by the craftsmanship of The Legend of Zelda (GBA era), the crisp grid precision of Pokémon (GBA), the subterranean treasure-hunting thrill of Diamond Rush, and the tense predator evasion of Pac-Man—all anchored by a living, breathing village with Stardew Valley-depth NPCs who actually enter dungeons alongside you.
There are no passive "idle money generators," no generic neon aesthetics, and no stripped-down mobile compromises. Every device—from a high-end PC to a ₹1,500 JioPhone or a living-room set-top box—runs the exact same core C99 simulation and connects to the exact same multiplayer sessions.
1.2 The Five Non-Negotiable Pillars
 * Classic Zelda Adventure Atmosphere: Ancient stone temples, mossy ruins, climbable stair elevations, hidden gem chambers, forged blades, and genuine danger.
 * Ultra-Detailed 2D Pixel Art at Locked 60 FPS: Rich, hand-crafted 16-bit/64-bit-grade 2D sprites using 4-bit indexed color palettes, Y-sorted elevation depth, palette-cycled water/torches, and liquid-smooth animations with smear frames and hitstop.
 * 100% Procedural Code-Generated Music: Zero MP3 or WAV files. All melodies, harmonies, plucked strings, flutes, percussion, and dynamic chase cues are synthesized in real time through fixed-point C99 DSP math.
 * Universal Controls & 4-Way Split-Screen Anywhere: Every mechanic fits cleanly onto D-Pad + A + B + Start. Up to 4 players can share a single PC keyboard or TV screen in true 4-way split-screen—and take their entire split-screen couch party online together.
 * Kilobyte-Level Bare-Metal Engineering: A strict separation between the pure C99 game simulation and tiny platform Hardware Abstraction Layers (hal.h) lets weak devices run full multiplayer at 60 FPS while PCs can optionally enhance visuals without breaking crossplay.
2. Core Gameplay Loop & The In-Game Day Cycle
The entire game operates on a crisp, tension-building Day Cycle that eliminates endless-grinding fatigue and solves multiplayer dungeon resets cleanly.
2.1 The Four-Stage Loop
 * Morning — Village Preparation: Players wake in their customizable village homes. They check the village notice board, eat hot soup at the stall for temporary delving buffs, forge or upgrade swords/pickaxes at the smithy, spar in the Village Gym, or invite a qualified villager to join their expedition.
 * Midday — The Dungeon Heist: Players descend into static, hand-crafted ancient temples and subterranean ruin floors. Using Sword (A) and Pickaxe (B), they fight minor ruin creatures, break cracked walls to uncover hidden treasure rooms, collect gems and ancient relics, and evade 2 to 3 relentless Stalkers.
 * Dusk — Greed vs. Survival: As the sun drops, dungeon lighting shifts via palette tinting and Stalkers grow bolder. Players must decide whether to push one room deeper for a rare vault or sprint back to the exit staircase with their unbanked haul.
 * Midnight — Return Home or Faint: Players who reach the village and enter their home (or safely exit the dungeon before midnight) bank all loot and advance cleanly to the next day. Anyone still inside a dungeon at 00:00 Midnight faints from exhaustion, wakes up in their village bed the next morning, and drops their unbanked loot from that run.
2.2 Clock Mathematics
 * 1 In-Game Day: 12 real-world minutes (from 06:00 Dawn to 00:00 Midnight = 18 in-game hours).
 * Clock Rate: 1 in-game minute = 0.666 real seconds (40 simulation frames at 60 FPS).
 * Time Phases (Visual & Mechanical Shifts):
   * 06:00 – 11:59 (Morning): Bright sunlit palette; shops open; villagers walk to morning stations.
   * 12:00 – 17:59 (Afternoon): Peak warmth; Gym tournaments active; village companions available at town square.
   * 18:00 – 21:59 (Dusk): Warm amber palette swap; village lanterns illuminate (palette cycling); villagers gather at the soup stall and temple steps.
   * 22:00 – 23:59 (Late Night Warning): Deep indigo palette; urgent low-pulse audio motif in dungeons; 2-minute warning indicator on HUD.
   * 00:00 (Midnight Reset): Dungeon faint trigger; all freshly entered dungeon instances reset/refill for Day N + 1.
3. World Architecture, Elevation & Multi-Room Simulation
3.1 The Five Core Zones
 * The Village Overworld (64×64 Tiles): A handcrafted, spacious, non-congested town with wide cobblestone roads, a central river with animated water tiles, a market plaza, residential cottages, a soup pavilion, a blacksmith forge, and terraced hills.
 * The Ancient Village Temple (Multi-Elevation Interior + Exterior): Positioned on the northern cliff. Players climb stone staircases across 3 elevation levels (Z = 0, 1, 2), walk behind towering carved pillars (Y-sorting), and enter an interior sanctuary housing lore tablets, relic vaults, and the main descent gate into the Endless Ruins.
 * Player Houses (16×12 Tile Interiors): Each player owns a customizable cottage. Furniture is placed on a strict tile grid (beds, wallpapers, floor rugs, weapon racks, relic pedestals, lanterns). Every key fixture grants a tangible morning bonus (e.g., upgraded bed grants +2 Temporary Stamina/Speed charges; relic pedestal unlocks special villager dialogue and Gym invitations).
 * The Village Gym (24×20 Tile Arena): Because the dungeons are endless, boss-free heists, the Village Gym delivers structured Boss Combat with zero loot-loss risk. Players (solo, 4-player split-screen, online squads, or with recruited villagers) challenge multi-phase Ancient Guardians for mastery ranks, gold, and cosmetic gear.
 * The Endless Hand-Crafted Dungeons (Floor 1 to Floor ∞ via Modular Hand-Crafted Wing Library):
   * Rather than messy random noise mazes, the game ships with a rich library of hand-crafted 48×48 Zelda-style Temple Floors designed by hand for maximum architectural beauty, secret wall placements, loop-around corridors (crucial for Pac-Man-style chases), and elevation staircases.
   * Daily Refill: Every floor has a deterministic base layout in ROM/Flash. Diggable dirt seams, cracked secret walls, trapped boulders, and treasure chests refill cleanly every new in-game day.
   * Endless Depth: Deeper floors remix hand-crafted temple wings with higher-tier stone hardness, richer relic tables, faster Stalkers, and tighter light radii.
3.2 Elevation & Stairs System (True 2D Depth)
Every tile stores a 2-bit Elevation Layer (z = 0, 1, 2, 3) and a Tile Flag:
 * Characters can only collide with walls, entities, or Stalkers on their same elevation z (allowing bridges where one player walks under an archway at z = 0 while another sprints across the bridge at z = 1).
 * Stepping onto a TILE_STAIRS_UP or TILE_STAIRS_DOWN smoothly transitions the entity's z value while slightly slowing vertical movement speed (from 12 frames/tile to 16 frames/tile) so climbing temple stairs physically feels weighty.
 * 3-Pass Renderer per Viewport:
   * Ground & Lower Elevation Pass: Floor tiles, water, shadows, elevation walls.
   * Y-Sorted Entity & Architecture Pass: Players, villagers, Stalkers, chests, pillars, and temple facades sorted by (elevation_z * 1024) + pixel_y.
   * Overhead Canopy Pass: Roof eaves, upper bridge undersides, temple archways, floating dust motes, and light beams.
4. Movement, Controls & Combat Specification
4.1 Grid-Locked Smooth Movement (Pokémon GBA Precision)
Every actor occupies an authoritative integer tile (tile_x, tile_y) and smoothly interpolates across the 16×16 pixel grid at 60 FPS using 8.8 fixed-point math (zero floating-point CPU cost).
 * Standard Walk: Crosses 1 tile (16 pixels) in 12 frames (0.20 seconds = 5.0 tiles/sec).
 * Dash / Sprint (Village or Stamina Burst): Crosses 1 tile in 6 frames (0.10 seconds = 10.0 tiles/sec).
 * Input Buffering (Zero Clunkiness): If a player presses a new direction during the last 4 frames of their current tile step, the engine buffers that turn and immediately chains the next step on the exact arrival frame—producing silky, responsive movement with zero stutter.
 * Tap-to-Turn: Tapping a direction for fewer than 3 frames pivots the character's facing direction without stepping off the tile, allowing precise sword aiming and wall digging in narrow corridors.
4.2 Universal Context-Sensitive Controls (NES / GBA Pattern)
To guarantee identical mastery on a JioPhone keypad, a TV remote (where Back is often hijacked by the OS), a smartwatch, and a PC keyboard, every game action maps to D-Pad + A + B + Start.
| Context | D-Pad | Button A | Button B | Start / Select |
|---|---|---|---|---|
| Dungeon | Smooth Grid Move | Sword (Tap: 3-Hit Combo / Open Chest / Revive Ally) | Pickaxe (Dig soft earth / Break cracked stone) | Pause / Floor Map |
| Village | Smooth Grid Move | Interact (Talk, Drink Soup, Enter Door, Recruit) | Dash / Sprint | Inventory / Sync / House Mode |
| Village Gym | Smooth Grid Move | Sword Combo | Dodge Roll (1-Tile I-Frame Dash) | Arena Menu |
| Menus / Shops | Move Cursor | Confirm / Buy | Back / Cancel | Close All Menus |
Device-Specific Input Mapping
 * PC 4-Player Split-Screen Keyboard (Zero Controllers Required):
   * P1: WASD + F (A) / G (B) + Tab (Start)
   * P2: IJKL + U (A) / O (B) + P (Start)
   * P3: Arrow Keys + RCtrl (A) / RShift (B) + Enter (Start)
   * P4: Numpad 8456 + Numpad 7 (A) / Numpad 9 (B) + Numpad 0 (Start)
   * USB/Bluetooth Gamepads automatically bind to any active player slot.
 * JioPhone (KaiOS): Physical D-Pad (or 2/4/6/8), OK/5 = A, #/Soft-Right = B, */Soft-Left = Start.
 * TV / Set-Top Box: Remote D-Pad, OK/Enter = A, Play/Pause or Info (or mapped secondary key) = B, Menu = Start.
 * Smartwatch: Tight 7×7 tile zoomed camera (no cluttered on-screen D-pad). Tap/hold invisible screen edges (or swipe) to step; tap center = A (Sword/Interact); physical side button or double-tap = B (Pickaxe/Dash).
4.3 Combat Feel: 3-Hit Sword Combo, Hitstop & Smear Frames
Because characters stay crisp on the grid, combat feels explosive through frame-accurate timing and visual weight:
| Combo Step | Input Window | Startup | Active Hitbox | Recovery | Visual & Feel |
|---|---|---|---|---|---|
| Hit 1: Quick Slash | Press A | 2 frames | 4 frames (1×3 tile arc in front) | 6 frames | Crisp white 2-frame smear arc; 1.0× weapon damage. |
| Hit 2: Cross Cut | Press A during frames 4–12 | 2 frames | 4 frames (reverse 1×3 arc) | 7 frames | Golden-tinted smear; slight forward lunge animation; 1.2× damage. |
| Hit 3: Relic Thrust / Spin | Press A during frames 4–13 | 4 frames | 6 frames (2-tile reach or 3×3 spin) | 10 frames | High-impact flash + directional sparks + knockback; 1.8× damage. |
 * Hitstop: Whenever a sword strikes an enemy or a pickaxe shatters a gem vein, the attacker and target freeze for 3 frames (50 ms) while the viewport triggers a 2-pixel micro-shake. This gives 2D pixel combat unmistakable AAA weight.
 * Tool Overlay Architecture: Swords and pickaxes render as separate animated overlay sprites on top of the character's lunge pose, meaning upgrading from an Iron Sword to an Ancient Relic Blade updates all combat animations using just a few hundred bytes of sprite data.
4.4 Pickaxe Digging & Destructible Tile Tiers
Swinging B strikes the tile directly in front of the player:
| Tile Material | Hits Needed (Tier 1 / 2 / 3 / 4 Pickaxe) | Noise Radius | Notes |
|---|---|---|---|
| Soft Ruin Earth | 1 / 1 / 1 / 1 | 4 tiles | Fast tunneling; hides coins and minor traps. |
| Cracked Sandstone | 3 / 2 / 1 / 1 | 7 tiles | Frequently hides secret gem chambers. |
| Dense Basalt | Unbreakable / 4 / 2 / 1 | 10 tiles | Loudest to break—draws Stalkers quickly. |
| Ancient Obsidian Vault | Unbreakable / Unbreakable / 4 / 2 | 12 tiles | Guards rare Relic Chests; encourages veteran + beginner teamwork. |
| Structural Temple Wall | Unbreakable | — | Preserves floor architecture and elevation stability. |
4.5 Downed State, Revives & 5-Second Forfeit
When a player's Hearts reach 0:
 * Downed State: The player collapses onto their current tile, emitting a pulsing distress beacon visible on teammate HUDs and minimaps. Stalkers immediately lose aggro on downed players and resume patrolling (preventing cheap spawn-camping).
 * Rescue & Revive: Any human teammate (local split-screen or online) or any recruited dungeon-going villager can walk adjacent to the downed player and hold A for 2.0 seconds (120 frames) to revive them at 3 Hearts.
 * 5-Second Forfeit Option: Starting the instant the player goes down, a 5-second timer counts down (5... 4... 3... 2... 1). Once it reaches 0, a prompt unlocks: Hold B to Forfeit & Return to Village.
   * Choosing Forfeit drops all unbanked loot from the current dungeon run onto the dungeon floor (where living teammates can still pick it up!) and wakes the player up at their village home.
5. Progression, Village Activities & The Village Gym
5.1 Bounded Zelda-Style Progression (Anti-Inflation Design)
To prevent high-level players from breaking co-op balance with beginners, progression is bounded and tactile, never inflated to thousands of HP:
 * Health: Starts at 6 Hearts (12 HP). Maximum 12 Hearts (24 HP) earned by finding Ancient Heart Shards in deep ruins and clearing Village Gym milestones.
 * Swords (4 Tiers):
   * Bronze Blade (2 DMG)
   * Forged Iron Sword (3 DMG)
   * Temple Knight Blade (4 DMG, wider Hit 3 arc)
   * Sun-Forged Relic Blade (5 DMG, fires a short 2-tile shockwave at full Hearts)
 * Pickaxes (4 Tiers): Copper, Steel, Ruin-Breaker, Obsidian Cleaver (unlocks harder wall tiers and faster dig swing recovery).
 * Armor / Tunics (4 Tiers + Cosmetics): Reduces minor mob damage and trims Stalker damage slightly (never making a player invincible to Stalkers). Visual outfits swap via 32-byte 16-color palettes—allowing dozens of unlockable tunics and cloaks at almost zero RAM cost.
5.2 Village Activities (Tangible Pre-Run Rituals)
Instead of a complex village economy simulation, the village offers quick, rewarding rituals before every dive:
 * The Soup Pavilion: Buy and drink freshly cooked bowls with friends (with an animated slurping scene). Each soup grants a 1-Day Buff:
   * Spiced Root Soup: +25% Pickaxe speed.
   * Whisper-Herb Broth: -35% digging/combat noise radius (stealth runs).
   * Iron-Bone Stew: +2 Temporary Shield Hearts.
   * Swift-Ginger Tea: Faster Dash recharge.
 * House Customization: Spend banked gems to buy wallpapers, tiled floors, beds, lanterns, trophy pedestals, and gear racks. Visiting friends can physically walk inside your house and admire your relic collection.
 * Temple Shrine: Donate duplicate ancient relics to unlock permanent lore entries and reveal secret wall hints on dungeon maps.
5.3 The Village Gym (Co-op Boss Arena)
Located on the eastern side of the village, the Gym hosts 5 Multi-Phase Ancient Guardians (e.g., The Stone Warden, Twin Sand Serpents, The Clockwork Automaton, The Hollow Sentinel, The Obsidian Champion).
 * Zero Loot Risk: Fainting in the Gym simply resets you to the Gym lobby with zero dropped items.
 * Solo, Couch, Online, or Villager Squads: Bring up to 3 recruited villagers or human friends into the arena.
 * Dynamic Scaling: Players select a Challenge Rank (Bronze / Silver / Gold / Master). Guardian HP scales cleanly by Base_HP * (1.0 + 0.45 * (Party_Size - 1)), ensuring 4-player split-screen fights stay intense and tactical.
6. Living Village: NPC Roster, Deterministic Schedules & Companion AI
6.1 Exact NPC Roster (20 Named Villagers)
Twenty distinct villagers give the town rich life while consuming only 1,280 bytes of active RAM (20 × 64 bytes). Each villager has a unique modular sprite + hair/hat overlay + 16-color palette, a personal home, a daily schedule, and reactive dialogue flags.
| Category | Count | Named Roster & Role |
|---|---|---|
| Village Services | 6 | Bram (Blacksmith), Nani Tara (Soup Pavilion Chef), Oren (House Carpenter & Wallpapers), Elder Vael (Village Temple Keeper), Master Kael (Village Gym Director), Lina (Tailor & Tunic Dyer) |
| Recruitable Dungeon Companions | 6 | Rohan (Shield Knight — tanks mobs, prioritizes revives), Mira (Tunnel Scout — fast pickaxe, spots hidden cracked walls), Dax (Relic Hunter — aggressive 3-hit sword combos), Sera (Lantern Bearer — widens light radius & quiets footsteps), Tovin (Trapper — places stun caltrops to slow Stalkers), Yuki (Temple Duelist — high agility, excels in Village Gym bosses) |
| Townsfolk & Story Villagers | 8 | Old Jorin (Retired miner who hints at secret rooms), Kavi & Meera (Village kids chasing frogs near the river), Scribe Arin (Catalogs donated relics), Fenn (Fisherman by the bridge), Garrick (Gate watchman who tracks the midnight bell), Hana (Herbalist supplying soup ingredients), Milo (Traveling rumor-monger) |
6.2 Deterministic Schedule Engine
Every villager has a compact ROM schedule table of 4 to 6 daily waypoints. Their position is a pure deterministic function of the Authoritative World Clock, meaning zero network bandwidth is wasted constantly syncing idle villagers.
typedef struct {
    uint16_t start_minute;   // Minutes since 06:00 (0 to 1080)
    uint8_t  room_id;        // Village, Temple, Soup Stall, Home, Gym
    uint8_t  target_x;
    uint8_t  target_y;
    uint8_t  facing_dir;     // 0=N, 1=E, 2=S, 3=W
    uint8_t  activity_anim;  // IDLE, HAMMERING, COOKING, SWEEPING, READING, SPARRING
} ScheduleEntry;

typedef struct {
    uint8_t  npc_id;
    uint8_t  room_id;
    int16_t  tile_x, tile_y;
    uint8_t  move_progress;  // 0..15 sub-pixel step interpolation
    uint8_t  ai_state;       // SCHEDULE, DIALOGUE, FOLLOW_PLAYER, COMBAT, MINE, REVIVE
    uint8_t  assigned_owner; // Player ID if recruited into a dungeon (0xFF = free)
    uint8_t  hp, max_hp;
    uint8_t  friendship_lvl; // 0..10 (loaded per player interaction)
} NpcRuntime; // ~24-64 bytes total

 * World-Aware Dialogue: Instead of one static sentence, dialogue selection checks a 32-bit bitmask of recent events (FLAG_ESCAPED_STALKER_TODAY, FLAG_FOUND_RUBY_VAULT, FLAG_CLEARED_GYM_SILVER, FLAG_FAINTED_LAST_NIGHT). Walking past Bram the morning after you barely escaped a Stalker makes him comment on the dents in your blade.
6.3 Dungeon-Going Villager Companion AI
When a player recruits one of the 6 Recruitable Companions (requiring Friendship Level 1+, or simply talking to them at the Village Square), they physically follow the player through the Temple Gate into the Dungeon and run a compact Priority Utility State Machine:
 * Priority 1 — Emergency Revive: If any allied player within 10 tiles enters the Downed State and no Stalker is within 2 tiles, the companion navigates via flow-field to the downed player and performs the 2-second revive.
 * Priority 2 — Stalker Evasion: If a Stalker enters HUNT within 5 tiles, the companion drops mining, shouts a short speech-bubble warning ("! STALKER!"), and retreats toward the player or nearest pillar (Tovin drops a stun trap to buy 3 seconds).
 * Priority 3 — Combat Assist: If a minor dungeon mob is within 3 tiles, the companion engages using their role's sword combo.
 * Priority 4 — Smart Mining & Looting: Mira automatically highlights and digs nearby cracked sandstone walls; other companions follow 2 tiles behind their recruiting player in clean grid-step formation.
7. The Stalkers: Sensory Stealth & Flow-Field AI
Stalkers are what elevate the dungeon from a standard tile-crawler into a heart-pounding Pac-Man-meets-Zelda heist. Every dungeon floor spawns 2 Stalkers (Floors 1–3) or 3 Stalkers (Floor 4+).
7.1 The Three Stalker Archetypes
| Archetype | Visual Identity | Target Selection Rule | Behavioral Signature |
|---|---|---|---|
| 1. The Hunter | Tall crimson-robed sentinel with glowing eyes | Always pursues the strongest noise source or closest visible player via shortest path. | Relentless direct pursuer; accelerates slightly when in straight corridors. |
| 2. The Trapper | Lean shadow-masked stalker with dual sickles | Computes a target 4 tiles ahead of the pursued player's facing vector (classic Pac-Man Pinky ambush math). | Actively loops around side tunnels to cut off exits and trap greedy miners. |
| 3. The Lurker | Ancient stone-armored phantom | Patrols a tight circuit around the highest-value Relic Vault on the floor. | Dormant/silent until a player breaks a vault wall or crosses its 5-tile cone of vision. |
7.2 Three-State Sensory Machine
Each Stalker transitions cleanly across three states, triggering immediate audio shifts in the C99 procedural synthesizer:
 * STATE_PATROL: Moves at 16 frames/tile (slower than the player's 12 frames/tile) along floor waypoints. Music stays atmospheric and tense.
 * STATE_INVESTIGATE: Triggered whenever a player swings a pickaxe or clashes swords within the tile's Noise Radius (sound travels through walls via fast Manhattan distance + wall attenuation). The Stalker moves at 13 frames/tile directly to the noise coordinate, pauses for 1.5 seconds, and scans 4 directions. Freezing behind a pillar lets you survive undetected.
 * STATE_HUNT: Triggered by direct Line-of-Sight (Bresenham grid raycast within 7 tiles) or touching a player. Speed jumps to 10 frames/tile (slightly faster than base walk, forcing players to use Dash, corners, traps, or newly dug shortcuts). The C synth dynamically fades in heavy tribal percussion and bass ostinato. If Line-of-Sight is broken for 6 full seconds, the Stalker drops back to INVESTIGATE at the player's last seen tile.
7.3 Shared Flow-Field (Dijkstra Grid) for Destructible Mazes
Running individual A* pathfinding for 3 Stalkers while 4 players are actively digging new tunnels every second wastes CPU cycles on weak set-top boxes and JioPhones. Instead, each active Dungeon Room computes a Shared Flow Field:
 * A single uint8_t dist_map[48 * 48] (2,304 bytes of RAM!) stores the exact shortest step distance from every walkable tile to the active target (loudest player or noise coordinate).
 * Whenever a tile is dug open or a target moves to a new tile, a fast C99 Breadth-First Search (BFS) using a fixed integer ring buffer (uint16_t queue[2304]) refreshes the flow field in less than 0.2 milliseconds.
 * Every Stalker (and reviving villager) simply checks its 4 neighboring tiles (N, E, S, W) and steps onto the lowest dist_map number—meaning Stalkers immediately adapt to freshly dug shortcuts with zero lag.
8. Multiplayer Asymmetry & State Authority Architecture
(How the engine resolves every conflict when players have different unlocks, levels, gear, scenes, and villager positions.)
This is where most multiplayer RPGs break. Project Relic solves every single edge case cleanly through Four Strict Architectural Laws.
Law 1: Strict Split Between SessionWorldState and PlayerProfile
Every piece of data in the game belongs strictly to ONE of two buckets—never blurred:
| Bucket | Who Owns It? | What Lives Inside It? |
|---|---|---|
| SessionWorldState (Shared Truth) | The Session Authority (Host device in LAN/Room Code, or Dedicated Server) | Current day_number, world_minute clock, physical Village buildings/bridges unlocked, exact positions and states of all 20 NPCs, active Dungeon Room tile deltas (which walls are dug, which chests are opened), Stalker states. |
| PlayerProfile (Personal Truth) | Each Individual Player (saved to their own save.bin) | Player's Max Hearts, owned Swords/Pickaxes/Armor/Outfits, personal Gems & Banked Relics, personal House furniture layout, personal Villager Friendship levels, unlocked Shop Tiers, personal Gym Mastery Ranks. |
Law 2: How Villager X Is NEVER at Two Places at Once
 * The Problem: What if Player A's single-player save had Villager Mira in the dungeon, while Player B's save had Mira at the Soup Stall?
 * The Exact Solution: The moment players connect to a multiplayer session, every client switches to the Session Authority's world_minute clock and NpcRuntime table.
   * Because all 20 villagers follow deterministic schedules driven by the Authority's clock, Mira is at the exact same (room_id, tile_x, tile_y) for every player in the session.
   * If Player A walks up to Mira and recruits her into Dungeon Floor 2, the Authority sets mira.assigned_owner = Player_A and moves her out of the Village. If Player B walks into the Village Square looking for Mira, she isn't there—and another villager (or the village notice board) tells Player B: "Mira descended to Floor 2 with Player A."
   * When Player B disconnects and returns to offline solo play, Player B's own solo world clock resumes seamlessly.
Law 3: Handling Different Unlocks, Open Stores & Rendered Scenes
 * Physical Unlocks (Bridges, Temple Gates, Building Construction):
   * The physical overworld layout always reflects the Host's SessionWorldState. This guarantees zero "invisible wall" desyncs where Player A walks across a repaired bridge that doesn't exist on Player B's screen.
   * Guest Protection Rule: Even if a brand-new Level 1 Guest visits a Veteran Host's fully unlocked village, the Guest can freely explore the Temple, enter the Village Gym, and dive into deep floors with the Host. Every gem, relic, and XP/rank the Guest earns saves directly to the Guest's own PlayerProfile (save.bin).
 * Personal Store Inventory (Why Stores Can Differ Safely):
   * The Blacksmith's physical door is open based on the Host's world_minute (08:00–20:00).
   * However, when Player A and Player B both talk to Bram the Blacksmith, the Shop UI menu is evaluated locally against each player's own PlayerProfile. Player A (who already unlocked the Steel Blueprint) sees Tier 3 upgrades; Player B sees Tier 1–2 upgrades and universal consumables (Soups, Torches). Neither player's screen breaks the other's world.
 * Player Houses in Multiplayer:
   * The Village has 4 designated Player Cottage plots (Plot 0–3). When up to 4 players (split-screen or online) join a session, the Host loads each player's tiny 256-byte HouseLayout packet into their assigned cottage plot—so everyone can physically walk into each other's customized houses in the exact same village!
 * Simultaneous Different Scenes (Multi-Room Active Simulation):
   * What if in 4-way split-screen (or online), P1 is in the Village, P2 is inside the Temple, P3 is in Dungeon Floor 1, and P4 is in the Village Gym?
   * The C99 engine maintains a fixed Active Room Pool (RoomInstance active_rooms[4] on local/split-screen devices; up to 16 on dedicated servers).
   * Each player's viewport camera holds a pointer to their current room_id. Every frame (60 Hz), the simulation loops only over the currently occupied active_rooms (max 4 on a TV/PC, max 1 on a solo JioPhone). Each room occupies just ~6 KB of RAM, so simulating 4 completely different scenes simultaneously takes ~24 KB of RAM total.
   * Online Midnight Instance Rule: If the clock hits 00:00 while P1 is still on Dungeon Floor 2 and P2 is entering Floor 2 from the Village, the server marks P1's Floor 2 instance as EXPIRING (P1 faints cleanly) and allocates a fresh, refilled Floor 2 (Day N+1) instance for P2. Zero forced kicks, zero corrupted tile states.
Law 4: Balancing High-Level Gear vs. Basic Gear in Co-Op
When a veteran with a Tier 4 Relic Sword & Obsidian Pickaxe plays beside a beginner with a Tier 1 Bronze Sword & Copper Pickaxe:
 * Bounded Damage Curve: Starter Sword deals 2 DMG; Max Relic Sword deals 5 DMG (2.5× difference, not 500×). Both players meaningfully contribute to fights and combos.
 * The Stalker Equalizer: Stalkers deal heavy flat damage (4 Hearts) and trigger stealth panic regardless of gear tier. A veteran cannot mindlessly steamroll a Stalker—both players rely on each other for callouts, baiting, traps, and revives.
 * Complementary Digging Roles: On deep floors, the veteran's Obsidian Pickaxe breaks tough vault walls while the beginner digs soft earth shortcuts, collects scattered gems, scouts Stalker sightlines, and stays ready to revive.
 * Optional "Fair Play" Toggle: In the Village Gym or Room Host settings, hosts can toggle Normalize Gear, temporarily equalizing all players to the same Sword/Heart tier for pure skill-based boss runs or friendly speedruns.
9. Universal Networking, Save Files & Cross-Device Sync
9.1 Transport-Agnostic C99 Packet Protocol
The game engine (src/net/) never contains Wi-Fi, Bluetooth, or WebSocket code. It strictly produces and consumes compact binary frames (16 to 32 bytes), handed off to whichever transport layer the platform HAL supports.
// 12-byte Player Input/State Packet (Sent at 20 Hz; interpolated smoothly at 60 FPS)
typedef struct __attribute__((packed)) {
    uint8_t  pkt_type;       // 0x01 = PLAYER_STATE, 0x02 = TILE_DIG, 0x03 = NPC_SYNC
    uint8_t  player_id;      // Global player slot (0..15)
    uint8_t  room_id;        // Current room/instance ID
    uint8_t  elevation_z;    // 0..3
    int16_t  tile_x;
    int16_t  tile_y;
    uint8_t  dir_and_move;   // bits 0-1: facing, bits 2-5: move_progress (0..15), bit 6: dashing
    uint8_t  action_flags;   // sword combo step, digging, downed, reviving
    uint8_t  hp_and_buffs;   // packed HP + active soup icon
    uint8_t  seq_num;        // packet ordering / jitter guard
} NetPlayerPacket;

 * Bandwidth Footprint: Even with 4 players + 3 Stalkers + tile dig events syncing at 20 Hz, total traffic is less than 2.5 KB/second—running smoothly on congested 2G/Edge JioPhone connections, Bluetooth links, and local hotspots.
9.2 Supporting Every Connection Method (Including 4-Way Split-Screen Online)
 * Split-Screen Multiplexing: When 4 friends play split-screen on one PC or TV and join an online Room Code, that device opens one single network socket and sends a tiny Multiplexed Bundle containing up to 4 NetPlayerPacket structs (48 bytes total). The server assigns them 4 player slots seamlessly.
 * Connection Modes:
   * Direct Wire-to-Wire / Wi-Fi / Phone Hotspot LAN: Native UDP broadcast discovery on port 47474 (finds nearby hosts automatically with zero internet).
   * Bluetooth Local Link: Native RFCOMM / BLE GATT byte stream via hal_bt.c on PC, Linux, and Android. (Technical Reality Note: On KaiOS 2.5/2.6 JioPhones, browser apps cannot access raw Bluetooth sockets; Bluetooth works on packaged privileged KaiOS builds, while standard web JioPhone builds connect effortlessly via Wi-Fi Hotspot or Relay Server.)
   * Online Room Code / Self-Hosted Server: A lightweight, open-source C99/WebSocket relay binary (relic_server). Players tap Host Online to get a 4-character Room Code (e.g., R4K9) that PC, TV, JioPhone, and Smartwatch players type in to crossplay through any firewall/NAT.
9.3 Save Files (save.bin) & Cross-Device Sync Codes
 * Offline Binary Save: Each player's entire profile fits inside a single ~3 KB checksummed binary file (save.bin on PC/Linux/STB, IndexedDB/localStorage binary blob on JioPhone/WASM) verified with CRC32 to prevent corruption if a phone battery dies mid-save.
 * Cross-Device Sync Code (PC ↔ JioPhone):
   * No mandatory email or heavy login required. From the Start Menu, select Sync Save → Upload.
   * The client sends the 3 KB binary + a 4-digit PIN to the lightweight Sync API and receives a short Sync Code (e.g., 7A2F-91C).
   * On your JioPhone or PC, enter 7A2F-91C + PIN to download your exact character, house, relics, and gear in under 1 second—even on 2G.
10. Bare-Metal Technical Execution Spec (C99 Engine, Graphics & Audio)
10.1 Strict Runtime RAM Budget
Everything in the active C99 core fits comfortably inside under 512 KB of RAM (leaving massive headroom even on ultra-low-end set-top boxes, smartwatches, and KaiOS WebAssembly heaps):
| Subsystem | Data Contents | RAM Budget |
|---|---|---|
| Software Framebuffer | 320 × 240 × 2 bytes (RGB565 16-bit color) | 150.0 KB |
| Active Room Pool (4 Rooms) | 4 × (48×48 tile IDs + flags + elevation + flow-field dist_map) | ~28.0 KB |
| On-Demand Sprite & Tile Cache | Active 4bpp tileset + streamed current animation frames for visible entities | ~64.0 KB |
| Palette Bank | 64 palettes × 16 colors × 2 bytes (RGB565) for day/night & outfit swaps | 2.0 KB |
| Entities (Players, 20 NPCs, Stalkers, Mobs, Particles) | Fixed-size static C arrays (zero malloc/free during gameplay!) | ~16.0 KB |
| Procedural C99 Audio Synth | 8 DSP channels + Karplus-Strong delay buffers + 22 kHz audio ring buffer | ~32.0 KB |
| Netcode & Input Buffers | Packet ring buffers + room sync deltas | ~16.0 KB |
| TOTAL ENGINE FOOTPRINT | Complete running game (1 to 4 simultaneous scenes!) | ~308.0 KB |
10.2 Graphics Architecture: 4-Way Split-Screen at Zero Extra Pixel Cost
 * Internal Resolution: Fixed 320×240 RGB565 (GBA-proportioned crispness). Hardware scaling stretches it cleanly with sharp nearest-neighbor pixels to 720p/1080p/4K TVs or shrinks cleanly to 240×320 JioPhone screens.
 * 4-Way Split-Screen Math:
   * 1 Player: 1 × (320×240) = 76,800 pixels/frame.
   * 4 Players: 4 × (160×120) = 76,800 pixels/frame (each player sees a crisp 10 × 7.5 tile viewport with a thin 2-pixel dark stone divider).
   * Drawing 4 split-screen players touches the exact same pixel count as drawing 1 player—keeping frame times locked at 60 FPS on weak set-top boxes.
 * 4bpp Indexed Color & On-Demand Frame Streaming:
   * Every sprite is stored as 4 bits per pixel (2 pixels per byte; color 0 = transparent). A 16×16 sprite frame is only 128 bytes.
   * Characters can have 60+ rich animation frames stored in ROM/Flash, while RAM only holds the single active frame currently on screen—streamed on tick into the active sprite cache.
 * Anti-Congestion Visual Rule: Background ground tiles use lower-contrast harmonious palettes without harsh black outlines; interactive entities (players, Stalkers, cracked walls, gems, villagers) use high-contrast dark outlines and soft drop shadows so small screens remain 100% readable at a glance.
10.3 100% Procedural C99 Audio Engine (Zero Audio Files)
All music and sound effects are synthesized live from integer/fixed-point math at 22,050 Hz (16-bit mono/stereo):
 * Channel 1–2 (Melody — 2-Operator FM Synthesis): Produces expressive flute, ocarina, brass, and ancient bell tones using lookup-table sine waves (int16_t sin_lut[256]) and ADSR envelopes.
 * Channel 3–4 (Harmony — Karplus-Strong Plucked Strings): Uses a tiny ring-buffer low-pass filter (~20 lines of C) to synthesize hyper-realistic acoustic harps, lutes, and dungeon pizzicato strings.
 * Channel 5 (Bass — Filtered Triangle/Saw Synth): Drives emotional village warmth and deep dungeon tension.
 * Channel 6–7 (Percussion & Ambience — LFSR Filtered Noise + Pitch-Swept Sine): Generates crisp snares, deep temple war drums, crackling torch fire, sword steel clashes, and pickaxe stone crunches.
 * Dynamic Layering: Songs are stored as tiny C byte arrays (2–5 KB per full track). When any Stalker switches from PATROL to HUNT, the C sequencer seamlessly unmutes the percussion and tension bass channels on the very next musical beat—with zero audio cuts.
10.4 Hardware Abstraction Layer (hal.h)
95% of the codebase (src/core/, src/gfx/, src/audio/, src/net/) is strictly portable ISO C99 with zero external dependencies. Porting to a new device requires implementing only one ~150-line file matching hal.h:
 * hal_pc_sdl.c — PC (Windows/Linux/macOS) via minimal SDL2 window/audio/gamepad/sockets.
 * hal_linux_fb.c — Bare-metal Linux Set-Top Boxes & Smart TVs directly via /dev/fb0 (or DRM/KMS) + ALSA + /dev/input/event*.
 * hal_wasm.c — JioPhone (KaiOS) & Web via Emscripten compiling to .wasm + HTML5 Canvas + WebAudio + WebSockets.
 * hal_watch.c — Smartwatches using zoomed 7×7 tile viewport + edge-touch/crown input mapping.

I want also generic villagers to be intheg game

So save these documentation exactly and also even you analyse and remember it
````

### ASSISTANT (Verbatim)

````markdown
Saved [docs/01_GDD.md](file:///home/antigravity/zaid-asim/Stormofkings/docs/01_GDD.md) verbatim with your **Generic Villagers** requirement recorded as a locked addendum, added a cross-spec reconciliation in [docs/01_GDD_ANALYSIS.md](file:///home/antigravity/zaid-asim/Stormofkings/docs/01_GDD_ANALYSIS.md), updated the verbatim logs, and pushed everything to `origin/main`.

### Files Added / Updated
- [docs/01_GDD.md](file:///home/antigravity/zaid-asim/Stormofkings/docs/01_GDD.md): Exact v1.0 GDD plus the `Owner Addendum (2026-12-29): Generic Villagers` section enforcing modular 4bpp/palette reuse, deterministic `world_minute` scheduling, zero talking blips, and Tier 1 RAM limits.
- [docs/01_GDD_ANALYSIS.md](file:///home/antigravity/zaid-asim/Stormofkings/docs/01_GDD_ANALYSIS.md): Full conflict matrix reconciling `01_GDD.md` against the higher-priority [AGENTS.md](file:///home/antigravity/zaid-asim/Stormofkings/AGENTS.md) constitution, plus technical risks and generic villager constraints.
- [logs/chat_transcript.md](file:///home/antigravity/zaid-asim/Stormofkings/logs/chat_transcript.md) & [logs/action_log.md](file:///home/antigravity/zaid-asim/Stormofkings/logs/action_log.md): Verbatim Turn 2 record, commands, files, and high-level rationale.

### Key Analysis Takeaways (Constitution Always Wins)
- **Exact `MediaArena` fit:** `01_GDD.md`'s media numbers (`150 KB` framebuffer + `64 KB` sprite cache + `2 KB` palette bank + `32 KB` audio) total exactly `248 KB`, matching [AGENTS.md](file:///home/antigravity/zaid-asim/Stormofkings/AGENTS.md)'s `MediaArena` ceiling.
- **Deltas to enforce when coding:**
  - Simulate `step_progress` internally as `255..0` (`step_speed`: 21/43/16) and quantize `>> 4` only when packing the 12-byte network frame.
  - Use `AGENTS.md`'s 32-bit Y-sort key `((uint32_t)elevation_z << 16) | (uint16_t)(world_y & 0xFFFF)` instead of `(elevation_z * 1024) + pixel_y`.
  - Keep `src/core/` free of pixel constants (`320`, `240`, `16`), `float` formulas (use integer clock `40` ticks/min and integer Gym HP scaling `(base_hp * (100 + 45 * (party_size - 1))) / 100`), and `__attribute__((packed))` (use explicit Little-Endian byte packers).
  - Keep `Actor ≤ 48 B`, `TileCell = 4 B`, zero instant audio channel unmutes (slew via `vol_lut[256]`), visual-only `! STALKER!` bubbles (no talking blips), and double-buffered A/B CRC32 saves.
  - Note on `docs/01_GDD.md` combo table: Hit 1 (`2+4+6 = 12`), Hit 2 (`2+4+7 = 13`), Hit 3 (`4+6+10 = 20`) match [AGENTS.md](file:///home/antigravity/zaid-asim/Stormofkings/AGENTS.md) exactly; map active frames onto normalized `anim_phase` (`48..144`).
- **Generic Villagers notes:**
  - Best kept strictly ambient/non-recruitable so the 20 named villagers (and 6 companions) keep clear identity.
  - Driven deterministically by `world_minute` + compact ROM route tables (zero extra 20 Hz bandwidth, zero A*), reusing modular 4bpp body/hair/hat layers + 32-byte palette swaps.
  - Need two quick details when you send the next specs (no guesswork yet): target count/cap of generic villagers, and whether they can share/avoid player tiles on narrow village paths and stairs.

### Still Missing From Spec Suite
`docs/02_ENGINE_SPEC.md`, `docs/03_SYNTH_SPEC.md`, and `docs/04_ART_AND_ANIM.md` — send them whenever ready (no stub files created).
````
