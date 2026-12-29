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

---

## Session 001 — Turn 3 — 2026-12-29T17:07:49Z

### USER (Verbatim)

````text
Here is the doc 2
PROJECT RELIC — Bare-Metal Modular C99 Engine & Persistence Specification (docs/02_ENGINE_SPEC.md)
Document Status: v1.0 — Technical Architecture Specification
Language Standard: Strict ISO C99 (-std=c99 -Wall -Wextra -Werror, zero external core dependencies)
Architectural Mandate: 100% Modular Subsystems | Crash-Safe Universal Persistence | Tiered Multi-Quality Rendering with 100% Crossplay Determinism
1. The Prime Architectural Law: Complete Separation of Logic and Visuals
To allow a high-end PC (64×64 HD pixel sprites, 16-frame fluid animations, real-time dynamic torch shadows, 144 Hz visual glide) to play live in the exact same dungeon with a JioPhone (16×16 4-bit sprites, flat palette lighting, kilobyte-scale RAM) and a Smartwatch (zoomed 7×7 viewport, minimal memory footprint), the engine enforces one unbreakable rule:
> The Simulation Core (mod_sim) has ZERO knowledge of pixels, screen resolutions, sprite sizes, color formats, or animation frame counts.
> 
Every cross-device mismatch is eliminated by three mathematical abstractions:
1.1 Logical World Units (Resolution Independence)
All positions, hitboxes, ranges, and speeds inside the simulation use 8.8 Fixed-Point Logical Tile Units (int32_t or int16_t, zero floating-point math):
 * 1 Logical Tile = 256 × 256 World Units (TILE_UNITS = 256).
 * Every client translates logical units into its own native pixel resolution using a single bit-shift inside its renderer:
   * Tier 0 / Tier 1 (16×16 sprites — Smartwatch, JioPhone, Weak TV/STB): pixel = world_unit >> 4 (divide by 16).
   * Tier 2 (32×32 sprites — Android, Mid-Range TV): pixel = world_unit >> 3 (divide by 8).
   * Tier 3 (64×64 HD sprites — PC, High-End Mobile): pixel = world_unit >> 2 (divide by 4).
 * Result: A player standing at world_x = 1408 (Tile 5, halfway to Tile 6) is at the exact same physical place on every screen, regardless of whether that screen draws 16-pixel tiles or 64-pixel HD tiles.
1.2 Normalized Animation Phases (0..255)
The simulation never tells a renderer "draw frame 4 of the sword swing." Instead, every entity stores:
 * uint16_t anim_id (e.g., ANIM_SWORD_COMBO_1, ANIM_PICKAXE_SWING, ANIM_WALK_EAST).
 * uint8_t anim_phase (progress from 0 = start of animation to 255 = end of animation).
Each client maps anim_phase to however many frames its local asset pack contains:
// Executed strictly inside the client renderer — NEVER inside core gameplay logic
uint8_t frame_index = (uint8_t)(((uint16_t)entity->anim_phase * asset->frame_count) >> 8);

 * A Smartwatch asset pack with 4 frames renders frames 0..3.
 * A JioPhone asset pack with 8 frames renders frames 0..7.
 * A PC HD asset pack with 20 frames renders frames 0..19 with extra cape sway and metallic blade glints.
 * Competitive Fairness: Combat hitboxes, hitstop triggers, and combo cancel windows are checked purely against anim_phase inside mod_sim (for example, sword damage activates strictly between phase 48 and phase 144). Every device has frame-identical timing.
1.3 Semantic Asset IDs & Graceful Fallbacks
No sprite file path ever crosses the network or enters a save file. Every visual object (hero body, tunic dye, sword tier, pickaxe tier, villager hair, wall tile, particle effect) is identified by a uint16_t semantic_id and uint8_t palette_id.
 * When a PC player equips the Sun-Forged Relic Blade (ASSET_SWORD_RELIC), the PC renders an HD animated glowing sprite, while the connected JioPhone renders the exact same ASSET_SWORD_RELIC from its lightweight 4bpp sprite sheet.
 * If a low-storage device does not have an optional cosmetic ID in its local pack, its asset table points to a built-in fallback_id (e.g., ASSET_SWORD_GOLD) so nothing ever renders invisible or crashes.
2. Modular Subsystem Architecture (Zero Global State)
Every feature in Project Relic lives inside an isolated C99 module. Modules never include each other's internal headers and never use mutable global variables. Instead, a single root struct EngineContext *ctx holds pointers to each module's public VTable (interface of function pointers) and state arena.
This allows any module to be swapped at compile time—or even at runtime (such as switching from Software Renderer to OpenGL Renderer on PC, or swapping Wi-Fi UDP for Bluetooth RFCOMM).
| Module | Directory | Responsibility | Dependencies |
|---|---|---|---|
| Core Simulation | src/core/ | Fixed 60 Hz world tick, grid movement, 3-hit combat, digging, 20 NPC schedules, companion AI, 3 Stalkers, flow-field BFS, multi-room pool. | Standard C99 headers (stdint.h, stddef.h, stdbool.h) ONLY. |
| Persistence Engine | src/persist/ | Crash-safe A/B save slots, TLV chunk serialization, endian-safe binary encoding, CRC32 integrity, world snapshots, Sync Code packaging. | src/core/ types + hal_storage_* callbacks. |
| Render Interface | src/gfx/ | Defines RendererVTable (begin_frame, draw_room_viewport, draw_ui, end_frame) + houses swappable backends (Tier 0, Tier 1 Software, Tier 2/3 Hardware). | Read-only snapshot of src/core/ + src/assets/. |
| Tiered Asset Loader | src/assets/ | Parses .rpak tiered packs, maps semantic_id to local quality tier, streams active sprite frames into a fixed LRU RAM cache. | hal_storage_* callbacks. |
| Procedural Synth | src/audio/ | Pure C99 DSP music & SFX engine (FM synthesis, Karplus-Strong strings, filtered noise, beat-synced Stalker layering). Scalable sample rate & channel count. | stdint.h ONLY + hal_audio_* ring buffer. |
| Netcode Core | src/net/ | Transport-agnostic 12–32 byte packet framing, 4-player split-screen multiplexing, room delta sync, client interpolation. | src/core/ + NetTransportVTable. |
| Input Hub | src/input/ | Maps keyboards, 4-player split keys, USB/BT controllers, TV remotes, JioPhone keypads, and smartwatch touch gestures into 16-bit virtual pads (uint16_t pad[4]). | hal_input_* callbacks. |
| Platform HAL | src/hal/ | Thin ~150–250 line OS wrappers (hal_pc_sdl.c, hal_linux_fb.c, hal_wasm.c, hal_android.c, hal_watch.c). | Platform OS SDKs only. |
Module VTable Pattern (Example: Swappable Renderer)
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

3. Hardware Quality Tiers: Visual Scaling vs. RAM Discipline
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
Why High-End PCs Gain Zero Unfair Camera Advantage
Even on a wide 16:9 PC monitor, dungeon fog-of-war / torch visibility radius and Stalker line-of-sight are governed strictly by the logical tile radius (e.g., 7 tiles around the player in dark vaults). A PC player gets richer pixels, smoother shadows, and crisp UI framing—never free x-ray vision into rooms a JioPhone player cannot see.
4. Zero-Fragmentation Memory Architecture (Static Arenas)
Dynamic heap allocation (malloc / free) during gameplay causes memory fragmentation, GC stalls (in WebAssembly), and sudden out-of-memory crashes on low-RAM devices. Project Relic allocates memory exactly once at startup and partitions it into four deterministic linear arenas:
| Arena Name | Lifetime | Contents | Tier 1 Budget |
|---|---|---|---|
| PermanentArena | Boot → Shutdown | Core EngineContext, VTables, ROM lookup tables (sine LUT, tile hardness table, 20 NPC schedules, Stalker rules). | 32 KB |
| SessionArena | World Load → Disconnect | SessionWorldState, 20 NpcRuntime slots, up to 16 PlayerState slots, RoomInstance active_rooms[4], BFS dist_map buffers, netcode ring buffers. | 54 KB |
| MediaArena | Tier-Dependent | Software framebuffer (150 KB on Tier 1), on-demand 4bpp sprite LRU cache (64 KB), palette banks (2 KB), audio synth buffers (32 KB). | 248 KB |
| FrameScratchArena | Reset every 16.6 ms | Temporary Y-sort index list, BFS ring buffer queue, packet scratch encoder. Reset by setting scratch.offset = 0 in 1 CPU cycle. | 16 KB |
 * Tier 1 Total Verified Footprint: 350 KB (fits entirely inside modern CPU L2 cache on PC/Android and runs effortlessly inside KaiOS/STB memory ceilings).
 * Dedicated Headless Server Mode: Omits MediaArena completely—running a full 16-player, 16-room authoritative server in under 128 KB of RAM.
5. Core C99 Data Structures & Fixed-Timestep Loop
5.1 Fixed-Timestep Simulation Loop (Decoupled from Refresh Rate)
Whether a smartwatch renders at 30 Hz, a JioPhone/TV at 60 Hz, or a gaming monitor at 144 Hz, mod_sim always advances in exact 1/60th second (16,666 µs) ticks:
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

5.2 Core Simulation Structs (Cache-Aligned & Compact)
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

6. Multi-Room Simulation, 4-Way Split-Screen & Rendering Pipeline
6.1 Simultaneous Multi-Scene Execution
Because EngineContext maintains an Active Room Pool (RoomInstance active_rooms[4] on local split-screen devices), four local friends sharing one PC or TV can simultaneously inhabit four completely different scenes:
 * Viewport 0 (Top-Left): Player 1 in Room 0 (Village Overworld).
 * Viewport 1 (Top-Right): Player 2 in Room 1 (Ancient Temple Interior).
 * Viewport 2 (Bottom-Left): Player 3 in Room 2 (Dungeon Floor 1).
 * Viewport 3 (Bottom-Right): Player 4 in Room 3 (Village Gym Boss Arena).
Each Viewport binds directly to (player_id, screen_rect, camera_x, camera_y, shake_x, shake_y). When a player walks through a door or climbs down temple stairs, the engine checks if another player already has that destination room_id loaded in the pool; if yes, it joins them instantaneously; if no, it allocates a free slot and loads the room from ROM + any active multiplayer tile deltas.
6.2 Viewport-Clipped 3-Pass Rendering & Y-Sorting
Regardless of whether the device runs the Tier 1 Software Blitter (src/gfx/render_sw_4bpp.c) or the Tier 3 Hardware GPU Renderer (src/gfx/render_hw_hd.c), every viewport draws in three strict depth passes clipped to its screen_rect:
 * Pass 1 — Ground & Elevation Walls: Iterates only over the visible tile rectangle (cam_tile_x .. cam_tile_x + vis_w, cam_tile_y .. cam_tile_y + vis_h) to draw floor tiles, animated palette-cycled water, stair treads, and cliff faces. Zero off-screen tiles are ever touched.
 * Pass 2 — Y-Sorted Entities & Tall Architecture: Collects all visible actors (players, villagers, Stalkers, mobs, chests) plus tall architectural props (temple pillars, trees, doorways) in the current room into FrameScratchArena, and sorts them using Insertion Sort (near-O(N) because entity order barely changes frame-to-frame!) by:
   uint32_t sort_key = ((uint32_t)obj.elevation_z << 16) | (uint16_t)obj.world_y;

   Draws soft drop shadows first, then base character body, then animated hair/hat overlay, then directional Sword/Pickaxe overlay and smear arc.
 * Pass 3 — Overhead Canopy, Lighting & Per-Viewport HUD: Draws upper roof eaves, overhead bridges, dynamic darkness/torch light (palette darkening on Tier 1; real-time raycast shadow mask on Tier 3), and crisp compact Hearts + Active Soup Icon + Minimap Ping inside each player's corner.
6.3 Fast Tier 1 Software Blitter (Zero-Cost 4-Way Split-Screen)
On Tier 1 hardware (JioPhone, Linux /dev/fb0 Set-Top Boxes), sprites are stored as packed 4bpp (2 pixels per byte). Unpacking a byte draws two RGB565 pixels directly into the 150 KB framebuffer:
// Inner loop of Tier 1 4bpp sprite blitter (color index 0 = transparent)
uint8_t packed = src_row[x >> 1];
uint8_t idx = (x & 1) ? (packed & 0x0F) : (packed >> 4);
if (idx != 0) {
    dst_row[x] = active_palette_rgb565[idx];
}

Because 4-way split-screen splits 320×240 into four 160×120 viewports, total pixel writes per frame stay locked at 76,800 pixels whether 1 player or 4 players are playing.
7. Tiered Virtual Asset Pack Format (.rpak) & On-Demand Streaming
To keep storage tiny on smartwatches/JioPhones while delivering rich HD art on PC/Android, all visual assets compile into a clean binary container: assets_tierX.rpak.
7.1 .rpak Binary Layout
 * Header (32 bytes): Magic bytes ("RPAK"), format_version, quality_tier (0..3), tile_px_size (16/32/64), asset_count, palette_count, crc32.
 * Asset Directory (16 bytes per entry): Sorted by semantic_id for O(log N) binary search. Stores data_offset, compressed_size, frame_count, width_px, height_px, pixel_format (4bpp, 8bpp, RGBA), and fallback_id.
 * Payload Blob: RLE or LZ4-compressed sprite/tile sheets + RGB565/RGBA8888 palette tables.
7.2 On-Demand Frame Streaming (GBA VRAM Model)
A hero or villager can have 60 to 120 animation frames stored inside .rpak without wasting RAM:
 * mod_assets maintains a fixed LRU Sprite Slot Cache inside MediaArena (e.g., 64 KB on Tier 1 = ~512 cached 16×16 4bpp frames).
 * When render_frame() requests (semantic_id, frame_index):
   * Cache Hit: Returns direct pointer in O(1) via tiny open-addressed hash table.
   * Cache Miss: Streams and decompresses ONLY that single frame from .rpak into the least-recently-used cache slot.
 * Result: Unlimited visual richness and smooth 60 FPS animation counts on disk/flash while active RAM never exceeds the strict tier ceiling.
8. Universal Persistence Engine (mod_persist)
Every meaningful state in the game—personal progress, house layouts, villager friendships, world unlocks, and even mid-day hosted session states—is persistently stored through a single, rock-solid modular serializer.
8.1 Three Rules of Bulletproof Persistence
 * Endian-Safe Explicit Serialization: ARM chips (smartwatches, JioPhones, Android) and x86_64 chips (PCs) can differ in struct padding or endianness. mod_persist never dumps raw C structs with fwrite(&struct, sizeof(struct)). Every field is packed explicitly in Little-Endian via write_u16_le() / write_u32_le() helpers—making a save.bin generated on a Windows PC 100% byte-identical and loadable on a JioPhone or Linux TV.
 * Modular TLV (Tag-Length-Value) Chunks: Every persistent file is a stream of self-describing chunks:
   typedef struct {
    uint32_t chunk_tag;      // e.g. 'PROF', 'GEAR', 'HOUS', 'NPCS', 'WRLD', 'DUNG'
    uint16_t chunk_version;  // Independent schema version per subsystem
    uint16_t payload_bytes;  // Exact byte length (allows older/newer builds to skip unknown chunks!)
} PersistChunkHeader;

   If v1.2 adds a new PET or BADGE module, older saves load smoothly with defaults for the new chunk, and older clients safely skip unknown chunks without crashing.
 * Crash-Safe Double-Buffered A/B Saves + CRC32:
   * Storage maintains two alternating slots: save_a.bin and save_b.bin (each containing a monotonically increasing uint32_t generation_id and trailing uint32_t crc32).
   * On save, the engine writes exclusively to the older slot, flushes to disk/storage, and verifies the CRC32.
   * On boot, the engine checks both slots and loads the highest valid generation_id. Even if power is yanked mid-save on a set-top box or a JioPhone battery dies, zero save corruption is possible.
8.2 What Gets Persisted (Two Clean Files)
| File | Size | Contents (TLV Chunks) | When Saved |
|---|---|---|---|
| player_save.bin (Per Player) | ~2.5 – 4 KB | PROF (name, UUID, max hearts, gems, synced timestamp), GEAR (unlocked swords, pickaxes, armors, cosmetics, equipped loadout), HOUS (16×12 furniture grid, wallpaper/floor IDs, relic pedestals), NPCS (friendship levels & dialogue bitflags for all 20 villagers), GYMS (Guardian ranks & best times). | Automatically on sleeping at home, leaving a shop/house, completing a Gym fight, or exiting to menu. |
| world_state.bin (Solo / Self-Hosted Session) | ~4 – 12 KB | WRLD (day number, world_minute, unlocked bridges/temple gates, village milestones), NPCR (current room, coordinates, and dungeon assignment of all 20 NPCs), DUNG (RLE-compressed bitmask of dug tiles and opened chests for active dungeon instances if a host pauses or reboots a dedicated server mid-day). | Periodically every 60 seconds on hosts/servers, on day rollover, and on graceful shutdown. |
8.3 Cross-Device Sync Code Protocol
To move a player's player_save.bin seamlessly between PC, Android, TV, and JioPhone:
 * Upload: Client computes SHA-256 / CRC32 of player_save.bin, encrypts the 3 KB payload with a key derived from the player's chosen 4–6 digit PIN, and uploads it to the lightweight Sync Relay. Server returns an 8-character Sync Code (e.g., K7M2-9P4X).
 * Download & Conflict Resolution: Target device enters Sync Code + PIN, fetches the 3 KB blob in under 1 second on 2G, decrypts, validates CRC32, and compares generation_id against the local save—prompting the player to keep Local or Cloud if both changed offline.
9. Core Algorithms: Zero-Lag AI & Pathfinding
9.1 Fast BFS Flow-Field (dist_map) for Destructible Dungeons
Whenever a player breaks a wall or steps onto a new tile, the active room refreshes its 2,304-byte flow_dist[48 * 48] grid inside FrameScratchArena:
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

 * Performance: Runs in less than 0.15 ms even on low-clock ARM chips. All 3 Stalkers and all reviving villagers share this single map simultaneously.
9.2 Integer Line-of-Sight Raycast (Stalker Vision)
Stalkers test vision across the tile grid using pure integer Bresenham's Line Algorithm (capped at 7 tiles). Any tile with TILE_FLAG_SOLID and without TILE_FLAG_DUG_OPEN (or on a higher elevation z) immediately breaks Line-of-Sight—making pillars, corners, and half-dug alcoves rock-solid stealth cover.
10. Platform HAL (hal.h) & Pluggable Networking Transports
Everything platform-specific is isolated behind src/hal/hal.h. The game core never sees Win32, Linux syscalls, Android JNI, or KaiOS Web APIs.
10.1 The Complete hal.h Contract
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

10.2 Target Build Matrix (Makefile Targets)
| Build Command | HAL Wrapper | Default Renderer | Default Transports | Output Binary |
|---|---|---|---|---|
| make pc | hal_pc_sdl.c | Tier 3 HW (SDL2/OpenGL) + Tier 1 Toggle | UDP LAN + BT + WebSocket Relay | Native .exe / ELF |
| make stb | hal_linux_fb.c | Tier 1 Bare-Metal 4bpp (/dev/fb0) | UDP LAN + BT + WebSocket Relay | Static ARM/x86 Linux Binary |
| make wasm | hal_wasm.c | Tier 1 4bpp Canvas (Emscripten) | WebSocket Relay (+ Privileged KaiOS BT) | .wasm + minimal .html |
| make android | hal_android.c | Tier 2/3 OpenGL ES 2.0/3.0 | UDP LAN + Android BT + WS Relay | Native .so inside lightweight APK |
| make watch | hal_watch.c | Tier 0 Zoomed 7×7 4bpp | BLE GATT + Companion Relay | Ultra-tiny Native Watch Binary |
| make server | hal_headless.c | None (Headless) | UDP + WebSocket Relay Host | Less than 128 KB Dedicated Server |


Here is the doc 3

PROJECT RELIC — Procedural C99 Synthesizer, Musical Continuity & Spatial Audio Specification (docs/03_SYNTH_SPEC.md)
Document Status: v2.0 — Standalone Master Audio Specification
Language Standard: Strict ISO C99 (-std=c99, zero external audio libraries)
Audio Mandate: 100% Real-Time Code Synthesis | 0 KB of WAV, MP3, or OGG Files | Zero Dynamic Allocations | Seamless Organic Fading & Zero Abrupt Track Cuts
1. Core Audio Philosophy & Modular Architecture (mod_audio)
1.1 The Four Audio Laws
 * True Instrumental Expression From Pure Math: Classic retro games sounded harsh because they relied on unfiltered square waves with instant on/off gates. Project Relic generates warm, breathing instruments—acoustic harps, medieval lutes, hollow flutes, bronze temple bells, cello basslines, and war drums—strictly through fixed-point C99 DSP equations (FM Synthesis, Karplus-Strong physical string modeling, State-Variable Filters, and exponential ADSR envelopes).
 * Organic Continuity (Zero Jarring Music Cuts): Music must never snap abruptly when a player walks through a doorway, crosses a bridge, or steps into a shop. Local interior transitions (e.g., Village Overworld to Player House or Soup Pavilion) keep the exact same song playing continuously while smoothly sweeping a warm acoustic low-pass filter to simulate wooden walls. Major world transitions (e.g., Village to Endless Dungeon) always execute a slow logarithmic fade-out → brief environmental breath → gentle musical entrance.
 * Clean, Classic Zelda Text & UI Audio: Dialogue boxes print quietly over the living music and river soundscape—zero repetitive or robotic speech chatter. Only soft, tactile UI confirms (a muted harp pluck or gentle woodblock tap) mark page turns and menu choices.
 * Zero-Click, Lock-Free Determinism: All audio memory is statically allocated once inside MediaArena. Every gain change, pan shift, and filter cutoff sweeps per-sample (de-zippering) so the speaker never clicks, pops, or clips on any hardware from a ₹1,500 JioPhone to a studio PC setup.
1.2 Lock-Free Simulation-to-Audio Pipeline
Audio hardware pulls PCM blocks on a real-time high-priority thread (hal_audio_init). Blocking on mutexes or calling malloc() inside that callback causes audible crackles. mod_sim (running at 60 Hz) communicates with mod_audio exclusively through a lock-free Single-Producer Single-Consumer (SPSC) Ring Buffer (AudioCmd queue[128] = 1,024 bytes):
typedef enum {
    AUD_CMD_NONE = 0,
    AUD_CMD_SET_MAJOR_ZONE,     // Village, Temple, Dungeon, Gym (triggers organic fade pipeline)
    AUD_CMD_SET_ACOUSTIC_SPACE, // Outdoor, Wooden Interior, Stone Chamber (smooth filter slew)
    AUD_CMD_SET_TIME_PHASE,     // Morning, Afternoon, Dusk, Night (gradual arrangement drift)
    AUD_CMD_SET_TENSION,        // 0..255 continuous Stalker/Boss tension target
    AUD_CMD_UPDATE_AMBIENCE,    // Spatial emitter distance & pan updates (sent at 6 Hz)
    AUD_CMD_PLAY_SFX,           // Trigger material-aware combat, digging, or pickup SFX
    AUD_CMD_UI_FEEDBACK,        // Clean menu confirm, cancel, or companion alert chime
    AUD_CMD_TRIGGER_FANFARE     // Rare relic chest sting (ducks music gently, never stops it)
} AudioCmdType;

// Exact 8-byte lock-free command packet
typedef struct {
    uint8_t  cmd_type;   // AudioCmdType
    uint8_t  id;         // Song ID, SFX ID, Space ID, or Ambience Emitter ID
    uint8_t  param_a;    // Intensity / target level (0..255) or tile material enum
    uint8_t  param_b;    // Stereo pan (0=Hard L, 128=Center, 255=Hard R) or pitch offset
    uint16_t extra;      // Combo count, viewport bitmask, or fade duration in ms
    uint16_t reserved;
} AudioCmd;

1.3 Hardware Tier Scaling Matrix
The exact same C99 song data, instrument patch tables, and transition state machine run on every device. Only sample rate, channel polyphony, and reverb complexity scale to protect low-end CPUs and RAM budgets:
| Capability | Tier 0: Ultra-Lite (Smartwatch) | Tier 1: Bare-Metal Classic (JioPhone / Weak TV / STB) | Tier 2: Enhanced 2D (Android / Mid-Range TV) | Tier 3: Master Edition (PC / Flagship Mobile) |
|---|---|---|---|---|
| Sample Rate & Output | 11,025 Hz Mono | 22,050 Hz Mono or Stereo | 44,100 Hz Stereo | 44,100 Hz or 48,000 Hz Stereo |
| Audio Block Size | 256 samples (23.2 ms) | 512 samples (23.2 ms) | 512 samples (11.6 ms) | 512 samples (10.6 ms) |
| Channel Allocation | 6 (4 Music + 1 SFX + 1 Amb) | 10 (6 Music + 2 SFX + 2 Amb) | 16 (10 Music + 4 SFX + 2 Amb) | 24 (12 Music + 6 SFX + 6 Amb) |
| Spatial & Reverb FX | Soft saturator only | Soft saturator + 1-tap echo | Stereo pan + 2-tap temple delay | Full Schroeder Hall Reverb (4 Comb + 2 Allpass) |
| Indoor Wall Filter | Single-pole 6 dB/oct LP | 12 dB/oct SVF Low-Pass | Stereo 12 dB/oct SVF Low-Pass | Stereo SVF + early room reflection |
| Total Audio RAM | ~13 KB | ~30 KB | ~92 KB | ~248 KB |
2. Fixed-Point DSP Foundation & Core Math
To guarantee deterministic speed across ARM microcontrollers, WebAssembly (KaiOS), and x86_64 PCs without floating-point stalls, the entire audio kernel runs in strict integer arithmetic.
2.1 Number Formats & Shared ROM Lookup Tables
 * Audio Samples (Q15): Signed 16-bit integers (-32768 to +32767). Internal mixing buses accumulate in 32-bit signed integers (int32_t) to provide 16 bits of headroom before soft-clipping, eliminating digital distortion.
 * Phase Accumulators (Q0.32): Every oscillator tracks wave position with an unsigned 32-bit integer uint32_t phase. Adding phase_inc wraps automatically at 2^32 with zero branch or modulo instructions:
   * Exact pitch increment formula: phase_inc = (uint32_t)(((uint64_t)freq_hz << 32) / sample_rate)
   * Precomputed in ROM as const uint32_t midi_inc_lut[128] (512 bytes) for every MIDI note 0..127 so note triggers cost a single array lookup.
 * Linearly Interpolated Sine Table (sin_lut[256] = 512 bytes): Instead of raw table truncation (which adds metallic quantization hiss), Tier 1–3 linearly interpolate between sin_lut[idx] and sin_lut[(idx + 1) & 255] using the next 8 bits of phase:
   static inline int16_t lut_sin_interp(uint32_t phase) {
    uint8_t idx  = (uint8_t)(phase >> 24);
    uint8_t frac = (uint8_t)(phase >> 16);
    int32_t a = sin_lut[idx];
    int32_t b = sin_lut[(uint8_t)(idx + 1)];
    return (int16_t)(a + (((b - a) * frac) >> 8));
}

 * Logarithmic Perceptual Fade Curve (vol_lut[256] = 512 bytes): Human ears perceive volume logarithmically—a linear fade from 255 down to 0 sounds loud until the last 15%, then drops off a cliff. Every fade-in, fade-out, ambience distance falloff, and ducking ramp indexes vol_lut[level] (mapping 0..255 to a smooth -60 dB to 0 dB Q15 multiplier 0..32767).
2.2 Per-Sample Parameter De-Zippering (Zero Clicks)
Whenever a fade target, indoor filter cutoff, or stereo pan changes, the DSP never jumps immediately to the new value. Instead, a 1-line integer slewing filter smoothly glides current toward target every sample (or every 8 samples):
// Smoothly moves cur_q16 toward target_q16 without clicks; shift controls speed (e.g., 7..12)
static inline int32_t slew_param(int32_t cur_q16, int32_t target_q16, uint8_t shift) {
    int32_t diff = target_q16 - cur_q16;
    if (diff == 0) return cur_q16;
    int32_t step = diff >> shift;
    if (step == 0) step = (diff > 0) ? 1 : -1; // Prevents stalled asymptotic tails
    return cur_q16 + step;
}

2.3 Universal 4-Stage Exponential ADSR Envelope
Natural instruments decay exponentially, not in straight lines. Each active channel updates a compact 16-byte AdsrState (ticked at control rate, once every 16 samples, to cut CPU cost by 16× while maintaining silky transitions):
typedef enum { ENV_OFF, ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE } EnvStage;

typedef struct {
    uint8_t  stage;
    int32_t  level_q15;      // Current amplitude 0..32767
    int32_t  attack_rate;    // Linear rise per control tick
    int32_t  decay_coeff;    // Exponential decay shift/multiplier toward sustain
    int32_t  sustain_q15;    // Target sustain level 0..32767
    int32_t  release_coeff;  // Exponential fade to 0 on note-off
} AdsrState;

static inline int16_t adsr_tick(AdsrState *e) {
    switch (e->stage) {
        case ENV_ATTACK:
            e->level_q15 += e->attack_rate;
            if (e->level_q15 >= 32767) {
                e->level_q15 = 32767;
                e->stage = ENV_DECAY;
            }
            break;
        case ENV_DECAY:
            e->level_q15 -= ((e->level_q15 - e->sustain_q15) * e->decay_coeff) >> 12;
            if (e->level_q15 <= e->sustain_q15 + 8) {
                e->level_q15 = e->sustain_q15;
                e->stage = ENV_SUSTAIN;
            }
            break;
        case ENV_SUSTAIN:
            break;
        case ENV_RELEASE:
            e->level_q15 -= (e->level_q15 * e->release_coeff) >> 12;
            if (e->level_q15 <= 4) {
                e->level_q15 = 0;
                e->stage = ENV_OFF;
            }
            break;
        default:
            return 0;
    }
    return (int16_t)e->level_q15;
}

2.4 Fixed-Point Chamberlin State-Variable Filter (SVF)
A single 12-byte filter struct yields simultaneous Low-Pass (lp), Band-Pass (bp), and High-Pass (hp) outputs in 6 integer operations—powering the indoor wall muffler, warm cello pads, river shore waves, and percussion shaping:
typedef struct {
    int32_t lp, bp;     // Filter state integrators (Q15)
    int32_t f_q12;      // Cutoff coefficient (clamped 8..3400 for guaranteed stability)
    int32_t q_q12;      // Damping / inverse resonance (higher = softer, lower = resonant)
} SvfFilter;

static inline void svf_process(SvfFilter *s, int32_t input, int32_t *out_lp, int32_t *out_bp, int32_t *out_hp) {
    int32_t hp = input - s->lp - ((s->q_q12 * s->bp) >> 12);
    s->bp += (s->f_q12 * hp) >> 12;
    s->lp += (s->f_q12 * s->bp) >> 12;
    // Clamp integrators to prevent overflow on high resonance
    if (s->bp > 65535) s->bp = 65535; else if (s->bp < -65535) s->bp = -65535;
    if (s->lp > 65535) s->lp = 65535; else if (s->lp < -65535) s->lp = -65535;
    if (out_lp) *out_lp = s->lp;
    if (out_bp) *out_bp = s->bp;
    if (out_hp) *out_hp = hp;
}

3. The Four Pure-C99 Instrument Synthesis Engines
Every instrument in the game is defined by a 24-byte InstrumentPatch stored in ROM—allowing dozens of expressive orchestral, folk, and atmospheric timbres in under 1 KB total.
3.1 Engine A: 2-Operator FM Synthesis with Feedback & Breath Layer
Used for Temple Ocarina/Flute, Ancient Bronze Bells, Heroic Brass Horns, Cathedral Dungeon Organ, and Soft Celesta.
 * Modulator Self-Feedback: Feeding a fraction of the modulator's previous sample back into its own phase adds rich brassy/woodwind harmonics without needing extra operators.
 * Subtle LFO Vibrato & Breath: Flute and horn patches enable a delayed 5.2 Hz sine vibrato (ramps in 250 ms after note attack, just like a real player's breath) plus an 8% band-passed LFSR breath puff during the first 35 ms of note onset.
static inline int16_t engine_fm_step(SynthChannel *ch) {
    // 1. Modulator with optional self-feedback
    ch->mod_phase += ch->mod_inc;
    uint32_t fb_offset = (uint32_t)((ch->mod_prev * ch->feedback_amt) << 9);
    int32_t mod_raw = lut_sin_interp(ch->mod_phase + fb_offset);
    ch->mod_prev = (int16_t)mod_raw;

    int32_t mod_env = (mod_raw * ch->mod_env.level_q15) >> 15;

    // 2. Carrier modulated by shaped modulator + gentle delayed vibrato
    ch->car_phase += ch->car_inc + ch->vibrato_delta;
    uint32_t fm_shift = (uint32_t)((mod_env * ch->mod_index) << 11);
    int32_t out = lut_sin_interp(ch->car_phase + fm_shift);

    // 3. Apply amplitude envelope
    return (int16_t)((out * ch->amp_env.level_q15) >> 15);
}

| Patch Name | Ratio (Car:Mod) | Feedback | Mod Envelope | Musical Role |
|---|---|---|---|---|
| Pastoral Ocarina / Flute | 1 : 1 | 0 | Soft 45 ms attack, gentle decay + 8% breath noise | Soaring Zelda-style Village & Temple lead melodies |
| Cathedral Organ | 1 : 2 | 2 | Steady sustain with 35 ms soft onset | Majestic chords inside the Ancient Village Temple |
| Ancient Bronze Bell | 2 : 7 (inharmonic) | 1 | High spike decaying over 1.4 s, long ring-out | Temple sanctuary chimes, relic vaults, midnight bells |
| Heroic Brass Horn | 1 : 1 | 5 | 65 ms brassy swell into warm mid-sustain | Village Gym Guardian battles & dawn fanfares |
| Hollow Dungeon Flute | 1 : 3 | 1 | Slow 120 ms attack, dark low-pass filter | Haunting, sparse echoes in subterranean vaults |
3.2 Engine B: Karplus-Strong Physical String Modeling
Used for Acoustic Harp, Medieval Lute, and Dungeon Pizzicato Strings.
Instead of mimicking a string with oscillators, Karplus-Strong simulates an actual wave bouncing down a taut string inside a tiny circular buffer (int16_t ks_buf[256] = 512 bytes per voice).
 * Pick-Position Coloring: Exciting the buffer with low-pass filtered noise simulates soft fingertips plucking a harp; brighter white noise shaped by a comb offset simulates a wooden lute pick.
 * Accurate High-Note Tuning (1-Pole Allpass Fractional Delay): On lower sample rates (like 22,050 Hz), integer period lengths N = sr / freq can sound slightly sharp on high harp notes. A 3-line linear fractional interpolation at the read pointer keeps every high note in exact concert pitch (A4 = 440 Hz).
static inline int16_t engine_ks_step(KsVoice *v) {
    uint16_t idx0 = v->read_pos;
    uint16_t idx1 = (idx0 + 1 >= v->period_int) ? 0 : idx0 + 1;

    // 2-point low-pass averaging models natural high-frequency string damping
    int32_t avg = (v->buf[idx0] + v->buf[idx1]) >> 1;
    // Fractional interpolation for razor-accurate tuning across all octaves
    int32_t tuned = avg + (((v->prev_avg - avg) * v->frac_q8) >> 8);
    v->prev_avg = avg;

    // Damping factor: 254/256 = shimmering harp; 244/256 = woody pizzicato
    int16_t out = (int16_t)((tuned * v->damping_q8) >> 8);
    v->buf[idx0] = out;
    v->read_pos = idx1;
    return out;
}

3.3 Engine C: Subtractive Multi-Wave + SVF Engine
Used for Warm Cello Bass, Detuned Sub-Pads, and Village Gym Boss Leads.
 * Generates rich harmonic bases (Triangle, Band-Limited Sawtooth, or Pulse-Width-Modulated Square) and shapes them through a dedicated SvfFilter whose cutoff frequency sweeps with a secondary filter envelope—giving basslines warm acoustic body and boss leads sharp bite.
3.4 Engine D: LFSR Noise & Pitch-Swept Percussion
Uses a zero-cost 16-bit Galois LFSR (lfsr = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u)) paired with a pitch-sweeping sine body:
 * Temple War Drum / Kick: Sine sweeps 145 Hz → 44 Hz over 75 ms + short low-pass thump (180 Hz).
 * Wooden Frame Drum / Snare: Band-pass noise burst (1,150 Hz) + crisp 210 Hz body resonance.
 * Soft Shakers & Brush Hi-Hats: High-pass noise (4,800 Hz) with delicate 22 ms decay and velocity accenting on off-beats.
4. Seamless Music Continuity & Organic Fading Engine (Anti-Abruptness System)
Abrupt track switching—where walking two steps across a doorway or map border instantly kills one song and slams into another—breaks immersion immediately. Project Relic treats music as a continuous living atmosphere governed by four seamless transition mechanisms.
4.1 Rule 1: Continuous Regional Music + Indoor Acoustic Filtering (No Song Switching!)
Walking from the Village Overworld into a Player House, the Blacksmith Forge, or the Soup Pavilion NEVER stops or swaps the Village score.
 * The exact same Village composition keeps playing seamlessly on the exact same beat.
 * Crossing the doorway simply fires AUD_CMD_SET_ACOUSTIC_SPACE(SPACE_WOOD_INTERIOR).
 * Over a silky 0.85-second slew, mod_audio applies an Indoor Acoustic Envelope:
   * Smoothly lowers the Music Bus Low-Pass Filter cutoff from 18,000 Hz down to 2,600 Hz (creating the unmistakable warm sound of music heard softly through timber walls).
   * Gently attenuates outdoor percussion channels by -9 dB while leaving the acoustic harp and bass warm and present.
   * Smoothly crossfades outdoor bird/river ambience down (1.2 s) while bringing cozy hearth fire / soup-pot simmer ambience up (1.2 s).
 * Stepping back outside opens the filter smoothly back to 18,000 Hz like pushing open a real wooden door into sunlight.
4.2 Rule 2: Major Threshold Transitions (The 4-Stage Organic Fade Machine)
Only when a player crosses a major world boundary (e.g., Village Overworld → Ancient Temple Sanctuary, Temple → Endless Dungeon Descent, or Village → Village Gym Arena) does the engine transition to a new composition. It never hard-cuts; instead it runs a deterministic 4-stage state machine:
typedef enum {
    MTRANS_PLAYING = 0,       // Normal steady playback
    MTRANS_FADING_OUT,        // Logarithmic S-curve fade-out (1.8s to 2.8s)
    MTRANS_ATMOSPHERIC_BREATH,// Brief music silence (0.8s to 1.5s) where ONLY ambience plays
    MTRANS_FADING_IN          // New score enters gently on Bar 1 (1.2s to 2.2s)
} MusicTransState;

 * Stage 1 — Soft Logarithmic Fade-Out (1.8 s – 2.8 s): The outgoing score does not abruptly halt note releases. The sequencer stops triggering new notes while the Music Bus gain glides smoothly down vol_lut from 255 → 0, allowing ringing harp strings, bell tails, and reverb decay to dissolve naturally into the room.
 * Stage 2 — The Atmospheric Breath (0.8 s – 1.5 s): For roughly one full second, only the new zone's environmental ambience is heard—a gust of cavern wind and an echoing water drip as you step off the dungeon staircase, or the gentle lap of the village river as you emerge back into daylight. This sonic "palate cleanser" makes the arrival of the next score feel deeply cinematic and prevents key-signature clashes.
 * Stage 3 — Gentle Entrance (1.2 s – 2.2 s): The new composition begins cleanly at Bar 1 (its dedicated sparse intro—e.g., a single quiet harp arpeggio or low dungeon drone) while Music Bus gain rises smoothly along vol_lut.
 * Rapid-Doorway Hysteresis Guard: If a player steps into the Temple and immediately steps back out 0.5 seconds later while still in MTRANS_FADING_OUT, the state machine cancels the pending switch and smoothly swells the original Village score right back up to 100%—zero song restarts, zero stutter!
4.3 Rule 3: Gradual Time-of-Day Drift (Morning → Dusk → Night)
The village music never snaps at 18:00. Between 17:45 and 18:15 (30 full real-world seconds), mod_seq performs a continuous musical evolution:
 * Tempo Glide: Sequencer BPM drifts imperceptibly by -0.6 BPM per second (108 BPM → 90 BPM).
 * Instrumentation Fade: Light morning shakers and high twin-flute flourishes fade out softly over 8 musical bars via per-channel gain slewing.
 * Harmonic Shift: At the very next natural 4-bar cadence boundary, the arrangement pointer shifts to the Dusk harmony section (warm solo lute, muted flute, and soft cello sustain) while dusk crickets gently swell beneath.
4.4 Rule 4: Continuous Stalker Tension Slew (Zero Panic-Switch Jarring)
Inside the Endless Dungeons, encountering a Stalker never replaces the dungeon music with a jarring separate "chase track." Instead, all three tension states live inside the same beat-locked composition controlled by a continuous slewed value tension_current (0..255):
 * 0 – 40 (Exploration): Only the atmospheric flute, pizzicato strings, and cavern drone are audible.
 * 41 – 150 (Stalker INVESTIGATE): As tension_current slews upward over 2.0 seconds, a muted low heartbeat war drum and quiet creeping bass tick gradually materialize underneath the existing melody.
 * 151 – 255 (Stalker HUNT): On the next rhythmic beat, driving tribal percussion and tense string ostinatos ramp smoothly over 0.6 seconds (never snapping in mid-waveform).
 * Slow Adrenaline Cooldown: Once Line-of-Sight breaks and the Stalker loses you, tension_current decays gradually over 4.5 full seconds—letting the percussion dissolve back into silence organically as you catch your breath behind a temple pillar.
5. Long-Form Musical Scores & Sequencer Format (mod_seq)
To prevent listener fatigue during long play sessions, every major score is composed as a 2.5 to 4.5 minute evolving piece rather than a repetitive 8-bar loop, while consuming only 3 to 6 KB of ROM per song.
5.1 Three-Tier Compact Score Architecture
// 3 bytes per note event inside a 4-bar Pattern
typedef struct __attribute__((packed)) {
    uint8_t delta_ticks;   // 16th-note steps since previous event (0 = simultaneous chord)
    uint8_t midi_note;     // 0..127 pitch (0xFE = smooth note-off, 0xFF = pattern end)
    uint8_t vel_and_dur;   // bits 0-3: velocity (0..15), bits 4-7: quantized duration
} NoteEvent;

// Macro-Arrangement Row (chains 4-bar patterns across 8 logical tracks)
typedef struct {
    uint16_t pattern_id[8];  // Pattern index per track (0xFFFF = silent track this bar)
    int8_t   transpose[8];   // Semitone shift (reuses melodies in new keys for free!)
    uint8_t  layer_mask;     // Which tracks belong to Base, Dusk, Investigate, or Hunt
    uint8_t  repeat_count;
} SongSection;

 * Deterministic Humanization: On every note trigger, the sequencer applies subtle musical phrasing—accenting downbeats by +8% velocity, softening off-beats by -6%, adding subtle 2–5 ms strumming stagger across harp chords so chords roll like real fingers across strings instead of firing robotically on the same sample, and alternating occasional ornament passes on the second loop.
5.2 Complete Zone-by-Zone Score Catalog
| Major Score | Cycle Length | Tempo & Key | Instrumentation & Long-Form Musical Narrative |
|---|---|---|---|
| 1. Village Overworld Suite (Covers Village, Houses, Shops, Soup Pavilion via acoustic filtering) | 3 min 45 sec | 108 BPM (Day) → 90 BPM (Dusk), D Major / B Minor | Intro (8 bars): Sunlit solo Karplus-Strong harp arpeggio rolling gently over river ambience. Theme A (16 bars): Warm FM Ocarina enters with a noble, memorable Zelda-style adventure melody supported by triangle cello bass. Theme B (16 bars): Key lifts into bright Lydian harmony with twin flute counter-melody and soft frame-drum groove. Quiet Bridge (12 bars): Drums and bass drop away for an intimate medieval lute solo where you clearly hear the village breeze and river shore. Reprise & Gentle Cadence (16 bars): Full melody blooms back before settling smoothly into the loop. |
| 2. Ancient Temple Sanctuary Suite | 3 min 10 sec | 74 BPM, E Dorian (Ancient Modal) | Intro (8 bars): Deep sustained FM Cathedral Organ fifths echoing through temple delay. Main Theme (24 bars): Sparkling descending acoustic harp patterns answered by resonant bronze temple bells on phrase boundaries. Sanctuary Bridge (16 bars): Haunting solo low flute melody reflecting ancient history, swelling briefly with brass warmth before dissolving back to organ and chimes. |
| 3. Endless Dungeon Atmospheric Suite | 4 min 15 sec | 92 BPM (Base), C Minor / Phrygian | Designed with intentional breathing space (30% rhythmic rests) so players never get a headache and can hear pickaxe echoes, water drips, and Stalker movement clearly. Base Layers: Hollow low FM flute, sparse plucked pizzicato strings, and a deep breathing sub-bass drone. Tension Layer 1 (INVESTIGATE): Muted heartbeat war drum + uneasy chromatic cello tick fading smoothly in. Tension Layer 2 (HUNT): Driving double-time percussion, sharp brass stabs, and urgent staccato string ostinato. |
| 4. Village Gym Guardian Suite | 2 min 50 sec | 138 BPM, A Minor → B Minor (Phase 2) | Phase 1 (100%–41% Boss HP): High-energy heroic FM brass fanfare over driving temple war drums, crisp snare grooves, and agile sawtooth lead runs. Phase 2 Transition (≤ 40% Boss HP): Waits cleanly for the current 2-bar boundary, fires a dramatic 1-bar drum fill, and smoothly modulates up a whole step into B Minor with blazing harp arpeggios and triumphant lead harmonies. |
6. Spatial Environmental Soundscape (mod_ambience)
Rather than cluttering the world with artificial chatter, Project Relic makes every square inch of the world feel physically alive through continuous procedural nature and craft sounds.
6.1 Proximity Scanning & Smooth Distance Fading
Every 10 simulation ticks (6 Hz), mod_sim scans a 10-tile radius around the active camera(s), computes the inverse Manhattan distance and left/right stereo offset to the closest environmental tiles (TILE_WATER, TILE_FORGE, TILE_SOUP_POT, TILE_TORCH), and sends smooth target levels via AUD_CMD_UPDATE_AMBIENCE. Inside mod_audio, each ambience channel slews its gain over 400 ms so walking toward the riverbank smoothly swells the sound of rushing water without stepping or popping.
6.2 Procedural Ambience Sound Recipes
| Environmental Sound | Spatial Trigger | Pure C99 DSP Recipe |
|---|---|---|
| River Flow & Shore Waves | Within 9 tiles of TILE_WATER; swells smoothly as distance drops to 1 tile. | Dual-Layer Filtered Pink Noise: (1) Steady band-pass river current (380–850 Hz). (2) Higher shore-lapping band (1,300–2,400 Hz) whose volume and cutoff are modulated by two asynchronous slow sine LFOs (0.17 Hz and 0.29 Hz)—producing organic, never-repeating shore waves that sync directly to AudioVisSync.water_swell. |
| Village Breeze & Morning Songbirds | Outdoor Village tiles (06:00 – 17:59). | Whisper-soft low-pass wind (220 Hz) swelling slowly every 9–14 seconds + sparse, distant 2-note FM sine bird chirps (2,300 Hz → 3,150 Hz over 40 ms) panned gently left and right. |
| Village Dusk & Night Crickets | Outdoor Village tiles (18:00 – 00:00). | Soft, warm rhythmic pulse-modulated 4,100 Hz sine chirps (3 rapid pulses, 650 ms pause), slightly detuned in stereo so dusk feels cool and peaceful. |
| Blacksmith Forge & Anvil | Within 8 tiles of Bram's Smithy during working hours (08:00 – 19:00). | Warm low-pass hearth crackle + crisp metallic anvil strikes (FM bell ratio 1:2.76 at 1,650 Hz, damped over 180 ms) triggered directly by Bram's animation frame so sight and sound match identically. |
| Soup Pavilion Hearth | Within 5 tiles of Nani Tara's Soup Stall or inside Player Houses with a lit lantern. | Gentle low-mid pot simmer (160 Hz filtered noise bursts) + subtle soft fire pops (3,200 Hz 1 ms micro-impulses). |
| Dungeon Cavern Wind & Water Drips | Continuous inside all Endless Dungeon floors. | Deep low-passed subterranean air rumble (65–120 Hz) + randomized echoing Water Drips (a tiny 30 ms sine sweeping upward 880 Hz → 1,620 Hz routed into the temple/cavern delay tap). |
| Temple Midnight & Dusk Bells | Global Village & Dungeon time milestones (18:00, 22:00, 00:00). | Deep, solemn FM bronze bell (220 Hz fundamental, 2:7 ratio, 3.2-second decay) ringing once at Dusk, twice at 22:00 Warning, and three resonant tolls at Midnight—quietly ducking music by -4 dB during the bell strike. |
7. Procedural Gameplay SFX & Clean Classic UI Audio
Every gameplay sound effect runs on dedicated SFX channels with subtle deterministic ±4% pitch variation per trigger so digging 10 tiles in a row feels tactile and organic, never mechanical.
7.1 Combat, Digging & Exploration SFX Recipes
| Gameplay Event | Pure C99 DSP Recipe | Tactile Purpose |
|---|---|---|
| Sword Hit 1 (Quick Slash) | Fast band-pass noise sweep 1,900 Hz → 580 Hz (55 ms). | Light, crisp wind-cut feel. |
| Sword Hit 2 (Cross Cut) | Tighter noise sweep 2,150 Hz → 650 Hz (50 ms) + subtle pitch lift. | Signals combo escalation cleanly. |
| Sword Hit 3 (Relic Finish) | Deep low-mid whoosh + shimmering FM steel ring (1,180 Hz, 140 ms). | Audible payoff for landing the finisher. |
| Blade Hit Impact | Short 130 Hz → 55 Hz thump + 25 ms bright crunch synced to the 3-frame hitstop. | Gives pixel combat unmistakable weight. |
| Pickaxe — Soft Earth | Warm low-pass thud (240 Hz, 65 ms) + brief sandy crumble noise. | Instant feedback that tile breaks in 1 hit. |
| Pickaxe — Cracked Sandstone | Mid-frequency stone crack (680 Hz) + 3 staggered 8 ms pebble clicks. | Signals fragile secret wall. |
| Pickaxe — Dense Basalt / Obsidian | Sharp FM metallic TINK! (1,850 Hz, ratio 1:2.76) + low stone groan. | Communicates heavy armor & large noise radius. |
| Pickaxe — Unbreakable Wall | Flat, dull hollow CLANK (420 Hz) with fast 35 ms cutoff. | Tells the player immediately without text popups. |
| Gems & Coins Pickup | Bright 2-note FM chime (E6 → B6). Rapid pickups climb a pentatonic scale (C6, D6, E6, G6, A6, C7) over a 1.5 s streak window. | Classic Zelda treasure-rush satisfaction. |
| Relic Chest Fanfare | 4-note ascending brass & harp arpeggio (1.8 s). Gently ducks background music by -6 dB over 250 ms, then restores smoothly over 1.2 s. | Celebrates rare finds without killing the song. |
| Surface-Aware Footsteps | Ultra-subtle (-18 dB) 16 ms filtered taps: soft brush (Grass), crisp click (Temple Stone), hollow knock (Stairs/Wood), tiny splash (Water Edge). | Grounds grid movement in physical space. |
| Downed & Revive | Downed: soft muted heartbeat (55 Hz double-thump every 0.85 s) + faint beacon chime. 5s Forfeit Unlock: single quiet bell. Revive Complete: warm rising harp chord. | Clear urgency without harsh sirens. |
7.2 Clean Classic Zelda UI & Dialogue Audio
 * Dialogue Text Printing: Silent by default so players enjoy the Village music, river shore, and temple ambience cleanly with zero vocal fatigue (an optional Settings toggle enables a barely audible soft paper-scroll tick).
 * Page Advance / Confirm (A): Single soft Karplus-Strong harp pluck or muted wooden marimba tap (18 ms, warm pentatonic pitch).
 * Menu Cancel / Back (B): Soft descending muted woodblock tap (15 ms).
 * Menu Cursor Move: Tiny low-volume tactile click (8 ms, band-passed at 900 Hz).
 * Dungeon Companion Alert ("! STALKER!"): Clean, urgent 2-note metallic alert chime (A5 → E6, 90 ms) — immediately readable in chaotic co-op without robotic speech.
8. Master Mixing Bus, Reverb & 4-Way Split-Screen Governance
8.1 Fixed-Point Signal Routing Pipeline
Every block of PCM samples flows through six strictly ordered integer stages inside audio_mix_block():
 * Music Sub-Bus (int32_t mus_L, mus_R): Sums all active melodic, harp, bass, and percussion channels → applies the Indoor Acoustic SVF Filter (smoothly slewed cutoff) → applies the Organic Fade & Ducking Multiplier (vol_lut[fade_level]) → sends a configurable wet fraction (0% outdoors, 25% dungeon, 40% ancient temple) into the Reverb/Delay Bus.
 * Ambience Sub-Bus (int32_t amb_L, amb_R): Sums spatial river, breeze, forge, and cavern emitters with per-sample distance and stereo pan slewing.
 * SFX & UI Sub-Bus (int32_t sfx_L, sfx_R): Sums combat, digging, footsteps, and clean UI confirms with viewport stereo panning and subtle temple delay send.
 * Reverb / Delay Processor (Tier 1–3):
   * Tier 1 (JioPhone / STB): Lightweight 1-tap circular echo buffer (4,096 samples = 8 KB RAM, ~185 ms slapback damped by a 1-pole low-pass filter) creating rich cavern and temple depth for almost zero CPU.
   * Tier 3 (PC / Flagship): Fixed-point Schroeder Hall Reverb (4 mutually prime parallel Comb filters + 2 series Allpass diffusers, ~48 KB RAM) giving the Ancient Temple lush concert-hall air.
 * Master Sum & Soft-Clip Limiter: Sums Music + Ambience + SFX + Reverb into a 32-bit master signal and passes through a fast integer cubic soft-clipper so even 4 players swinging swords simultaneously in a boss fight stays warm and punchy with zero harsh digital clipping:
   static inline int16_t soft_clip_q15(int32_t x) {
    if (x > 32767)  return 32767;
    if (x < -32768) return -32768;
    // Gentle cubic warmth above 75% headroom: y = x - (x^3 / 3) scaled in fixed-point
    int32_t x_sq = (x * x) >> 15;
    int32_t x_cu = (x_sq * x) >> 15;
    int32_t out  = x - (x_cu >> 2);
    return (int16_t)((out * 4) / 3);
}

 * Hardware Output Write: Interleaves final int16_t stereo (or averaged mono on Tier 0) straight into the HAL DMA buffer.
8.2 4-Way Split-Screen Audio Policy (Zero Cacophony)
When 4 local friends share one PC or TV screen across different rooms, mod_audio enforces three strict rules so the soundtrack always feels composed and intentional:
 * Single Smooth Music Bed with 4-Second Hysteresis: Only ONE major score plays at a time, automatically selecting the highest-drama active zone (Stalker HUNT → Village Gym Boss → Dungeon Explore → Ancient Temple → Village). A 4-second hysteresis lock prevents the music from ping-ponging back and forth if players walk rapidly in and out of doorways. (Players may also lock music ownership strictly to Viewport 1 in Pause Settings.)
 * Spatial Viewport Stereo Panning: Gameplay SFX pan subtly toward the active player's side of the screen (P1/P3 Left Viewports: pan = 86, P2/P4 Right Viewports: pan = 170) so couch co-op players instinctively hear whose pickaxe hit basalt or whose blade triggered a Stalker. Global alerts (Midnight Bell, Downed Player Beacon, Relic Chest) remain dead-center (pan = 128).
 * Same-Frame SFX Deduplication: If two local players strike sandstone on the exact same 60 Hz tick, the mixer automatically staggers the second trigger by 10 ms and shifts its pitch by +3%—producing a crisp double-strike instead of muddy phase-cancellation.
9. Audio-to-Visual Synchronization Bus (AudioVisSync)
To fuse sight and sound across every hardware tier, mod_audio updates a lock-free 8-byte telemetry struct at the end of every audio block, which mod_gfx reads during render_frame():
typedef struct {
    uint8_t beat_pulse;        // Spikes to 255 on every musical downbeat, decays smoothly to 0
    uint8_t bass_energy;       // 0..255 real-time low-frequency RMS energy
    uint8_t stalker_heartbeat; // 0..255 synchronized directly to the Stalker tension drum
    uint8_t water_swell;       // 0..255 driven directly by the river shore wave LFO crest
    uint8_t impact_flash;      // Spikes on Hit 3 finishers and vault wall shatters
    uint8_t reverb_depth;      // 0..255 reflects current room echo (drives dungeon dust/mist)
    uint8_t padding[2];
} AudioVisSync;

 * River & Shore Waves: Riverbank foam tiles advance their palette-cycle frames directly on water_swell crests so the white foam rolls onto the grass in exact lockstep with the shore sound.
 * Living Torches & Temple Glow: Torchlight brightness halos (Tier 2–3) and palette-cycled firelight (Tier 1) gently breathe with bass_energy and beat_pulse.
 * Stalker Dread Vignette: Subtle dark-crimson corner pulses breathe strictly with stalker_heartbeat during HUNT tension—never flashing randomly.
 * Combat Weight: Hitstop micro-shakes fire on the exact frame of impact_flash.
10. Verified Tier 1 RAM & CPU Performance Budget
Every byte of mod_audio on Tier 1 hardware (JioPhone KaiOS / Linux /dev/fb0 Set-Top Box at 22,050 Hz) is accounted for statically inside MediaArena:
| Audio Subsystem | Exact Allocation | Tier 1 RAM |
|---|---|---|
| Lock-Free Command Ring Buffer | 128 × 8 bytes (AudioCmd) | 1.0 KB |
| 10 Synth Channels + ADSR + SVF State | 10 × 96 bytes | ~1.0 KB |
| Karplus-Strong String Delay Buffers | 4 string voices × 256 × int16_t | 2.0 KB |
| Sequencer & Transition State Machine | Track cursors, humanizer RNG, hysteresis timers | ~1.5 KB |
| 1-Tap Cavern/Temple Echo Ring Buffer | 4,096 × int16_t (~185 ms @ 22.05 kHz) | 8.0 KB |
| ROM Lookup Tables (Cached / Static) | sin_lut + midi_inc_lut + vol_lut + Patch Table | 2.5 KB |
| Double-Buffered HAL PCM Mix Buffers | 2 × 512 frames × 2 ch × int16_t | 4.0 KB |
| Ambient Filter & SFX Pool Scratch | Spatial LFOs + 2 Ambience + 2 SFX generators | ~2.0 KB |
| TOTAL TIER 1 AUDIO FOOTPRINT | Complete music, ambience, SFX & echo engine | ~22.0 KB (8 KB headroom under 30 KB cap) |
 * Estimated CPU Cost (Tier 1, 22,050 Hz): Roughly 120–180 integer instructions per output sample across all 10 active channels (~3.5 million simple integer ops/sec)—consuming less than 3% of a single 1.1 GHz JioPhone Cortex-A7 core and less than 0.1% of a desktop PC core.

Here is the doc 4

PROJECT RELIC — Multi-Tier Pixel Art, 60 FPS Animation & .rpak Asset Pipeline Specification (docs/04_ART_AND_ANIM.md)
Document Status: v1.0 — Standalone Master Visual & Animation Specification
Visual Mandate: 100% Hand-Crafted 2D Pixel Art (Zero 3D Pre-Renders, Zero Generic Flat Shapes)
Aesthetic Pillar: Pure Classic Legend of Zelda Ancient Adventure — Crisp GBA/64-Bit-Grade 2D Detail at Locked 60 FPS
Cross-Device Law: Identical Logical Silhouette & Readability Across Smartwatch (Tier 0), JioPhone/STB (Tier 1), Android (Tier 2), and PC HD (Tier 3)
1. Visual Direction & The Anti-Congestion Law
1.1 Aesthetic Identity
Project Relic looks and feels like a lost flagship 2D Legend of Zelda adventure pushed to its absolute artistic peak: weathered limestone temples overgrown with emerald moss, sun-dappled riverbanks with foaming stones, warm lantern-lit village cottages, hammered steel blades, and subterranean vaults carved from sandstone, basalt, and obsidian.
 * Zero Pre-Rendered 3D Models: Every tile, temple column, villager, Stalker, and weapon arc is hand-crafted 2D pixel art with crisp pixel clusters, deliberate silhouettes, and clean shading.
 * Zero "Cozy Pastel" Fluff & Zero Neon Slop: Colors are rich, earthy, ancient, and grounded—deep forest greens, warm terracotta roofs, sunlit sandstone, cool slate shadows, and vibrant gemstone accents (ruby, sapphire, gold) that pop instantly against dungeon stone.
1.2 The Three-Tier Contrast Rule (Zero Screen Congestion)
The single biggest reason 2D pixel games look ugly or unreadable on a 160×120 4-way split-screen TV quadrant, a JioPhone, or a smartwatch is background noise fighting the foreground. Every single asset in Project Relic obeys a strict visual hierarchy:
| Visual Layer | Saturation & Value Range | Outline Rule | Purpose |
|---|---|---|---|
| Layer 1: Walkable Ground & Distant Floors | Low-to-mid contrast, harmonious earthy values (never pure white or pure black). | No dark outlines. Soft internal texture clusters only. | Lets the player's eye glide effortlessly without visual fatigue. |
| Layer 2: Architecture, Walls, Trees & Stairs | Medium-high contrast with clear top-down lighting (bright top caps, cool shaded front faces). | Soft colored outlines (20–30% darker than base hue) separating wall tops from vertical cliff faces. | Clearly defines walkable boundaries, elevation jumps, and diggable cracks at a glance. |
| Layer 3: Interactive Entities (Players, 20 Villagers, Stalkers, Mobs, Gems, Chests, Cracked Seams) | High contrast, rich saturated accents, bright specular highlights. | Crisp dark hue-shifted outlines + a soft grounding drop shadow directly underneath. | Guarantees 0.1-second target recognition even in chaotic 4-player split-screen combat. |
1.3 Perspective Geometry (Classic 3/4 Oblique Top-Down)
Like The Legend of Zelda: The Minish Cap and Pokémon Emerald, the world uses a crisp 3/4 oblique top-down projection:
 * Every logical floor tile is a perfect 1 : 1 square (16×16 on Tier 0/1, 32×32 on Tier 2, 64×64 on Tier 3).
 * Vertical walls, temple pillars, and characters project upward above their base ground tile (1.5× to 2.0× tile height), creating rich architectural volume and allowing characters to physically walk behind pillars, temple arches, and rooftops via Y-sorting.
2. Multi-Tier Resolution & Anchor Scaling Matrix
Because mod_sim operates exclusively in 8.8 fixed-point Logical World Units (1 Tile = 256 Units), artists can craft ultra-detailed HD sprites for PC/Android while weak devices render crisp 16×16 GBA-grade sprites—with 100% identical hitboxes and alignment.
2.1 Asset Dimension Table by Hardware Tier
| Asset Category | Logical Footprint | Tier 0 & Tier 1 (Watch / JioPhone / STB) | Tier 2 (Android / Mid TV) | Tier 3 (PC HD / Flagship) |
|---|---|---|---|---|
| Standard Floor / Wall Tile | 1 × 1 tile | 16 × 16 px (4bpp) | 32 × 32 px (8bpp/RGBA) | 64 × 64 px (RGBA + Normal) |
| Player / Villager Sprite | 1 × 1 tile | 16 × 24 px (head overlaps tile above) | 32 × 48 px | 64 × 96 px |
| Weapon / Pickaxe Overlay | 2 × 2 arc box | 32 × 32 px | 64 × 64 px | 128 × 128 px |
| Stalker Sentinel | 1 × 1 tile | 24 × 32 px (imposing silhouette) | 48 × 64 px | 96 × 128 px |
| Village Gym Guardian (Boss) | 2 × 2 or 3 × 3 tiles | 48 × 48 px to 64 × 64 px | 96 × 96 px to 128 × 128 px | 192 × 192 px to 256 × 256 px |
| Temple Pillar / Tree Canopy | 1 × 1 base, 1 × 3 tall | 16 × 48 px | 32 × 96 px | 64 × 192 px |
2.2 Universal Foot-Center Anchor Law
Every entity sprite—regardless of tier or canvas size—defines its Origin Anchor at the exact center-bottom of its logical ground tile (foot_x = sprite_w / 2, foot_y = sprite_h - foot_pad).
 * On Tier 1 (16×24 character): Anchor is (8, 22) — leaving 2 pixels below the soles for the grounding shadow.
 * On Tier 3 (64×96 character): Anchor is (32, 88) — exact 4× scale.
 * When mod_gfx draws an entity at logical position (world_x, world_y), it converts (world_x, world_y) to tier pixels and subtracts (anchor_x, anchor_y). A character standing directly in front of a cracked wall touches that wall to the exact pixel on every device on Earth.
3. Color Palette Architecture, Hue-Shifting & Dynamic Lighting
3.1 The 16-Color (4bpp) Palette Standard (Tier 0 & Tier 1)
To match and surpass classic GBA visuals in kilobytes of RAM, Tier 0 and Tier 1 sprites use 4 bits per pixel (2 pixels packed per byte), indexing into 64 shared RGB565 Palette Banks (64 × 16 × 2 bytes = 2 KB total RAM).
Every 16-color sprite palette follows a strict slot layout so runtime outfit swaps and hit-flashes work identically on every sprite:
| Palette Index | Role | Artistic & Technical Rule |
|---|---|---|
| 0 | Transparent | Skipped by blitter (if (idx != 0)). Never drawn. |
| 1 | Deep Hue-Shifted Outline | Never pure #000000 black—use rich deep indigo (#1A1423) or warm umber (#241612). |
| 2 – 4 | Skin / Neutral Base Ramp | 3-step ramp (cool shadow → midtone → warm highlight). |
| 5 – 8 | Primary Tunic / Armor Ramp | 4-step swappable ramp! Changing just these 4 colors turns a Hero tunic from Forest Green to Crimson, Royal Cobalt, or Obsidian Gold for 0 extra sprite bytes. |
| 9 – 11 | Secondary Trim / Leather / Wood | Boots, belts, shields, and pack straps. |
| 12 – 14 | Metallic / Accent / Gem Ramp | Bright steel highlights, gold buckles, glowing Stalker eyes. |
| 15 | Pure Specular / Impact White | Crisp blade glints, sparkle centers, and shield gleams. |
3.2 Mandatory Hue-Shifting Discipline
Amateur pixel art shades colors by sliding brightness straight down toward gray/black, making sprites look muddy and lifeless. Project Relic enforces strict Hue-Shifting across all tiers:
 * Toward Shadows: Shift hue cooler (toward deep blue, teal, or violet) while slightly raising saturation.
 * Toward Highlights: Shift hue warmer (toward golden yellow or ivory) while gently lowering saturation.
 * This single rule gives even a 16×16 Tier 1 stone block rich, sunlit three-dimensional warmth.
3.3 Dynamic Time-of-Day Palette Interpolation (Zero Extra Art!)
Rather than authoring 4 separate village tilesets for Morning, Afternoon, Dusk, and Night, the engine stores 4 Master Palette Tables in ROM (2 KB each) and smoothly interpolates RGB565 channels every few seconds as world_minute advances:
 * 06:00 – 08:30 (Dawn): Crisp rose-gold highlights, cool misty blue shadows.
 * 08:30 – 17:30 (Sunlit Day): Vibrant emeralds, warm sunlit limestone, clear azure river water.
 * 17:30 – 20:30 (Golden Dusk): Rich amber highlights, lengthening purple shadows; village lantern indices (13–15) crossfade from muted brass to glowing warm orange.
 * 20:30 – 00:00 (Deep Night): Cool moonlit indigo wash across outdoor tiles while lantern halos and dungeon torch palettes stay blazing warm—creating dramatic classic Zelda contrast.
3.4 Zero-RAM Palette Cycling & AudioVisSync Integration
Animated environmental textures cost 0 extra tile frames on Tier 0/1 by rotating 3–4 consecutive indices inside a palette bank:
 * River Flow: Indices 12 → 13 → 14 → 15 cycle every 10 frames (6 Hz) to animate shimmering river currents.
 * River Shore Foam: Driven directly by AudioVisSync.water_swell from docs/03_SYNTH_SPEC.md—as the procedural shore wave LFO crests, white foam indices roll cleanly onto the riverbank grass in exact audiovisual lockstep.
 * Dungeon Torches & Blacksmith Forge: Indices 13–15 flicker subtly using AudioVisSync.bass_energy, making firelight breathe with the dungeon drone.
 * Gem Veins & Relic Chests: A single glint index sweeps diagonally across ruby/sapphire pixels every 2.5 seconds so hidden treasure catches the eye cleanly.
3.5 Tier 2 & Tier 3 Hardware Lighting (Fairness-Locked)
On Android (Tier 2) and PC (Tier 3), the hardware renderer layers real-time GPU atmosphere directly over the crisp pixel art:
 * Tier 2: Additive alpha light halos around torches, player lanterns, gems, and Stalker eyes + soft dynamic drop shadows.
 * Tier 3 (PC HD): Optional 2D Normal Map pass (stored in assets_tier3.rpak) so directional torchlight catches individual carved bricks on temple walls and gleams across sword steel, plus real-time 2D shadow casting behind temple pillars and floating atmospheric dust motes.
 * Crossplay Fairness Lock: Regardless of GPU shaders, dungeon darkness outside the player's logical visibility radius (7 tiles, expanded to 9 tiles with Companion Sera's lantern) remains strictly occluded on all 4 tiers.
4. Tilemap Architecture, Elevation, Stairs & Y-Sorting
4.1 Multi-Elevation (z = 0..3) & Temple Architecture
To deliver genuine verticality—like climbing the terraces of the Ancient Village Temple or crossing a stone bridge while a friend walks beneath it—tilesets include dedicated Elevation Blocks:
 * Vertical Cliff / Wall Faces (height = 1 tile per z step): Distinct top rim (walkable lip), carved stone masonry face, and base shadow line meeting the ground below.
 * North/South Front Stairs: Render receding horizontal stone steps with alternating highlight/shadow treads; stepping onto TILE_STAIRS_UP smoothly increments elevation_z while shifting the character's vertical render offset seamlessly.
 * East/West Side Stairs: Render diagonal stepped stone profiles with low stone banisters so side-climbing temple towers looks crisp and sculptural.
 * Bridges & Archways: The bridge deck lives on elevation_z = 1 (Pass 3 Overhead when viewed by a player on z = 0), while pillars supporting it live on z = 0 (Pass 2 Y-Sorted).
4.2 16-State Bitmask Auto-Tiling
To eliminate repetitive "grid-box" ground textures, terrain edges (grass-to-dirt road, riverbank shore, temple wall caps) use a 4-neighbor cardinal bitmask (N=1, E=2, S=4, W=8 → 16 clean variants) pre-baked into the map compiler so every cobblestone curve, grassy edge, and subterranean tunnel looks hand-sculpted.
4.3 Destructible Dungeon Tile Visual States
Players must read wall material and damage state instantaneously without floating health bars cluttering the maze:
| Material Tier | Visual Identity | Damage Visual Feedback | Break Burst FX |
|---|---|---|---|
| Soft Ruin Earth | Warm packed ochre soil with small roots & pebbles | Breaks in 1 hit | 6 brown dirt clods + soft dust puff |
| Cracked Sandstone | Tan carved blocks with subtle diagonal seam lines | 2 progressive dark fracture overlays (hp_variant) | 8 sandstone chips + golden dust cloud |
| Dense Basalt | Dark blue-gray volcanic brick with iron rivets | Deep jagged cracks + bright glowing impact sparks on strike | 10 heavy dark shards + 2-px viewport micro-shake |
| Ancient Obsidian Vault | Glossy violet-black stone inlaid with faint gold runes | Runes flare bright gold on each valid Tier 3/4 strike | Shimmering purple-gold shard burst + brief light flash |
| Structural Temple Wall | Massive beveled pillar-stone with moss trim | Zero cracks; dull gray spark bounce on pickaxe hit | None (unbreakable) |
 * Dug Floor Persistence: Once broken, a tile flips TILE_FLAG_DUG_OPEN and switches to a recessed excavated rubble floor variant bordered by scattered pebbles, making player-dug shortcuts immediately distinguishable from original temple corridors.
4.4 Exact 3-Pass Render Order & Y-Sorting Key
Inside every active viewport (1 full-screen or 4 split-screen quadrants), mod_gfx renders in exact deterministic order:
 * Pass 1 — Ground & Lower Floors: Draws all floor tiles, animated river tiles, stair treads, dug rubble floors, and vertical wall faces at or below the camera's active elevation.
 * Pass 2 — Y-Sorted Entities & Tall Props: Collects every visible Player, Villager, Stalker, Dungeon Mob, Gym Guardian, Chest, Loot Gem, Temple Pillar, and Tree Trunk into FrameScratchArena and sorts by:
   uint32_t sort_key = ((uint32_t)obj.elevation_z << 16) | (uint16_t)(obj.world_y & 0xFFFF);

   * Draw Stack per Actor: (a) Grounding drop shadow → (b) Base body sprite → (c) Hair/hat overlay → (d) Active sword/pickaxe overlay (drawn behind body when facing North, in front when facing South/East/West) → (e) Smear arc / hit sparks.
 * Pass 3 — Overhead Canopies, Darkness & Per-Viewport HUD: Draws upper roof eaves, treetop crowns, bridge decks above z = 0, dungeon fog-of-war / torchlight, Stalker dread vignette, and crisp viewport UI.
5. Modular Character, Villager & Stalker Silhouette Design
5.1 Modular Sprite Layering (Zero Clone Villagers, Minimal Memory)
Instead of drawing 20 full 80-frame spritesheets for every villager and 16 separate player sheets for every weapon/armor upgrade, characters assemble cleanly at draw time from 4 lightweight modular layers:
[ Layer 4: Tool / Smear Overlay ]   <-- Swapped per Sword/Pickaxe Tier (4 tiers each)
[ Layer 3: Hair / Hat / Beard   ]   <-- Unique per Villager / Player customization (16x16)
[ Layer 2: Base Body + Tunic    ]   <-- Shared agile archetypes (Standard, Tall, Heavy, Child) + 16-color Palette Swap
[ Layer 1: Soft Ground Shadow   ]   <-- Single 16x8 oval sprite reused by every grounded entity

 * Horizontal Flip Savings: Left-facing (DIR_WEST) animations mirror Right-facing (DIR_EAST) pixels directly in the blitter (src_x = width - 1 - x), immediately cutting directional art storage by 25% with zero visual compromise.
5.2 Unmistakable Threat Silhouettes (Stalkers & Gym Guardians)
Even on a tiny 128×128 smartwatch screen or dim dungeon corner, players must recognize every threat within a split second by shape and color accent alone:
 * Stalker 1 — The Hunter: Tall, hunched crimson-hooded silhouette (24×32 on Tier 1) with twin piercing amber eyes and a jagged lantern-staff. Leaves faint fading ember footprints when in HUNT state.
 * Stalker 2 — The Trapper: Lean, predatory charcoal-and-teal cloaked figure holding twin curved silver sickles held wide at its sides—instantly readable as an ambush flanker.
 * Stalker 3 — The Lurker: Broad, ancient moss-covered stone-armored sentinel with a glowing violet rune core in its chest. Appears nearly identical to an ancient temple statue when dormant, then cracks open with glowing seams when awakened!
 * The 5 Village Gym Guardians: Each occupies a commanding 2×2 or 3×3 tile presence with distinct telegraph animations (a crisp 0.5-second bright gold/red wind-up glow before heavy slam or charge attacks so players can time their B Dodge Roll cleanly).
6. Liquid 60 FPS Animation System & Combat Juice
6.1 Normalized Phase Mapping (0..255 Across All Tiers)
Every animation in mod_sim advances a normalized uint8_t anim_phase from 0 to 255 at locked 60 Hz. Each client maps anim_phase to its local .rpak tier frame count:
uint8_t frame_idx = (uint8_t)(((uint16_t)actor->anim_phase * sheet->frame_count) >> 8);

6.2 Master Animation Catalog & Tier Frame Densities
| Animation State (anim_id) | Sim Duration (60 Hz Ticks) | Tier 0 (Watch) | Tier 1 (JioPhone/STB) | Tier 2 (Android) | Tier 3 (PC HD) | Key Visual Details |
|---|---|---|---|---|---|---|
| ANIM_IDLE | 72 ticks (loop) | 2 frames | 4 frames | 6 frames | 8 frames | Gentle chest breath, subtle tunic/cloak sway, occasional eye blink. |
| ANIM_WALK_N/S/E | 12 ticks / tile | 4 frames | 6 frames | 8 frames | 12 frames | Smooth stride + 1-px (Tier 1) / 4-px (Tier 3) rhythmic shoulder bob; crisp foot placement. |
| ANIM_DASH | 6 ticks / tile | 2 frames | 4 frames | 6 frames | 8 frames | Forward lean + trailing dust cloud + brief 1-frame motion afterimage on Tier 2/3. |
| ANIM_SWORD_1 (Quick Slash) | 12 ticks | 3 frames | 5 frames | 8 frames | 12 frames | 2-tick windup → 2-tick crisp white smear arc → lunge follow-through. |
| ANIM_SWORD_2 (Cross Cut) | 13 ticks | 3 frames | 5 frames | 8 frames | 12 frames | Reverse torso twist → golden-tinted sweeping smear arc → blade recovery. |
| ANIM_SWORD_3 (Relic Finisher) | 20 ticks | 4 frames | 7 frames | 10 frames | 16 frames | Deep crouch anticipation → explosive 2-tile thrust or 360° spin arc + spark burst. |
| ANIM_PICKAXE_DIG | 16 ticks | 3 frames | 6 frames | 8 frames | 12 frames | High overhead raise (anticipation) → rapid snap downward strike → recoil bounce. |
| ANIM_STAIRS_CLIMB | 16 ticks / tile | 2 frames | 4 frames | 6 frames | 8 frames | Elevated knee-lift cycle matching slower stair climb cadence. |
| ANIM_DRINK_SOUP | 90 ticks | 2 frames | 4 frames | 6 frames | 8 frames | Raising warm steaming clay bowl, rising steam particles, satisfied wipe + buff aura flash. |
| ANIM_DOWNED | 60 ticks (loop) | 2 frames | 3 frames | 4 frames | 6 frames | Kneeling/collapsed pose with slow pulsing beacon ring visible through darkness. |
| ANIM_REVIVE_CHANNEL | 120 ticks | 2 frames | 4 frames | 6 frames | 8 frames | Kneeling beside teammate with rising emerald healing motes circling both players. |
6.3 Combat Weight & "Liquid Feel" Micro-Polish
Even more than raw frame counts, four micro-techniques make 60 FPS pixel combat feel truly AAA:
 * Smear Frames (Zero Stiff Sticking): A sword never teleports from pose A to pose B. During active hitbox frames (anim_phase 48..144), the tool overlay renders a wide, tapering crescent smear arc (white core, steel-blue or gold trailing edge) spanning 140° across the strike zone.
 * 3-Frame Hitstop (hitstop_ticks = 3): On landing a blade hit or shattering a rock, both attacker and target freeze animation for 50 ms while particles continue moving—giving every strike physical crunch.
 * 2-Frame Impact Flash & Micro-Shake: Struck enemies flash pure Palette Index 15 (crisp white) for 2 frames (33 ms), emit 4–8 directional spark pixels, and nudge the local viewport camera by ±2 logical pixels for 4 frames synced to AudioVisSync.impact_flash.
 * Grid-Turn Dust & Grass Rustle: Executing a buffered 90° turn while sprinting kicks up a tiny 3-frame ground dust puff; stepping onto tall village grass tiles triggers a 4-frame blade-parting rustle animation directly under the feet.
7. UI, HUD, Dialogue & Multi-Screen Ergonomics
7.1 Zero-Clutter HUD Adaptation Across Screens
HUD widgets sit strictly inside the outer corners using crisp, high-contrast framed pixel icons so the center playfield always stays completely open:
| Screen Mode | Viewport Size | Visible HUD Elements |
|---|---|---|
| Full-Screen (Tier 1 / 2 / 3) | 320×240 to 4K | Top-Left: Classic segmented Hearts (6–12 half-heart precision) + Active Soup Buff icon. Top-Right: Compact Stone Clock Dial (06:00–00:00 sun/moon arc) + Gem Counter. Bottom-Right: Minimal A [Sword] / B [Pickaxe] context badges. |
| 4-Way Split-Screen | 4 × (160×120) (or 4× 960×540 on PC) | Minimalist Per-Quadrant HUD: Compact Hearts bar (top-left of each quadrant), small Soup/Tool icon (bottom-left), and one shared central Stone Clock Emblem placed directly at the intersection of the 4 viewport divider lines (x=160, y=120)—saving huge screen real estate! |
| Smartwatch (Tier 0) | 128×128 (7×7 tiles) | Ultra-clean curved/top-edge mini Hearts strip + single pulsing corner indicator when Midnight approaches or a Stalker enters HUNT. All menus open as clean full-screen 3-row lists. |
7.2 Classic Zelda Dialogue Box (Clean, Zero Chatter)
 * Framed in dark carved stone with thin gold corner filigree (80% opacity background box anchored cleanly at the bottom of the active viewport).
 * Optional Bust Portrait: On full-screen viewports (Tier 1–3), a crisp, static expressive 32×32 (Tier 1) or 128×128 (Tier 3) pixel portrait of the speaking villager (Neutral, Smiling, Urgent, Thinking) sits cleanly in the left frame—zero artificial mouth-flapping (consistent with docs/03_SYNTH_SPEC.md v2.0).
 * Typewriter Reveal: Prints smoothly at 45 characters/second (pressing A finishes the line instantly; pressing A again advances with a single soft harp/woodblock confirm and a gently bobbing golden diamond cursor).
 * Pixel Typography:
   * Tier 0 & Tier 1: Hand-tuned 5×7 crisp pixel bitmap font (with 1-px dark drop shadow for instant legibility over bright grass or dark stone; entire ASCII set fits in 640 bytes of ROM).
   * Tier 2 & Tier 3: Crisp 12×16 / 24×32 ancient serif pixel font keeping classic adventure character.
7.3 AudioVisSync Reactive Visual Hooks
During Pass 3, mod_gfx reads the 8-byte AudioVisSync struct published by mod_audio:
 * water_swell (0..255): Advances riverbank shore foam palette cycling in exact lockstep with rolling water audio.
 * stalker_heartbeat (0..255): Pulses a subtle, semi-transparent dark-crimson vignette strictly in the four outer corners of any viewport where a Stalker is actively in HUNT state—never obstructing center visibility.
 * beat_pulse & bass_energy: Gently modulates dungeon torch glow intensity and ancient temple rune shimmer.
 * impact_flash: Triggers directional camera micro-shake and Hit 3 white rim-flash.
8. The .rpak Asset Pipeline & Compiler Tool (tools/rpak_packer)
Artists never hand-convert PNGs into C byte arrays. A lightweight, deterministic command-line compiler (tools/rpak_packer, written in portable C99) builds all 4 tier packs automatically during make assets.
8.1 Source-to-Binary Workflow
assets_src/
├── manifest.json             # Maps semantic_id -> file paths, anchor, frame_count, fallback_id
├── palettes/                 # Master .pal / .png 16-color palettes (Day, Dusk, Night, Tunics)
├── tier1_16px/               # Hand-crafted 16x16 / 16x24 master GBA-grade PNGs (strict <=16 colors)
├── tier2_32px/               # Hand-crafted 32x32 / 32x48 enhanced Android PNGs
└── tier3_64px/               # Hand-crafted 64x64 / 64x96 PC HD PNGs + optional _normal.png maps
        │
        ▼  [ tools/rpak_packer --tier 0..3 ]
        ├──> build/assets_tier0.rpak   (~180 KB total — Watch)
        ├──> build/assets_tier1.rpak   (~450 KB total — JioPhone / Weak TV / STB)
        ├──> build/assets_tier2.rpak   (~4.5 MB total — Android / Mid TV)
        ├──> build/assets_tier3.rpak   (~18 MB total — PC Master Edition)
        └──> src/assets/asset_ids.h    (Auto-generated C99 enum of every semantic_id!)

8.2 Exact .rpak Binary Container Structs (Little-Endian)
#define RPAK_MAGIC 0x4B415052U // "RPAK"

typedef enum {
    PIXFMT_4BPP_INDEXED = 0,   // Tier 0 & Tier 1 (2 pixels per byte; color 0 transparent)
    PIXFMT_8BPP_INDEXED = 1,   // Tier 2 (1 byte per pixel; 256-color palette)
    PIXFMT_RGBA8888     = 2,   // Tier 2 / Tier 3 full-color HD
    PIXFMT_RGBA_NORMAL  = 3    // Tier 3 HD albedo + tangent-space normal map pair
} RpakPixelFormat;

// 32-byte File Header
typedef struct __attribute__((packed)) {
    uint32_t magic;            // RPAK_MAGIC
    uint16_t format_version;   // 1
    uint8_t  quality_tier;     // 0, 1, 2, or 3
    uint8_t  base_tile_px;     // 16, 32, or 64
    uint16_t asset_count;      // Total semantic entries sorted ascending by semantic_id
    uint16_t palette_count;    // Total 16-color/256-color palette banks included
    uint32_t palette_offset;   // Byte offset to Palette Table
    uint32_t payload_offset;   // Byte offset to compressed sprite/tile frames
    uint32_t payload_size;
    uint32_t header_crc32;
    uint32_t payload_crc32;
} RpakHeader;

// 24-byte Asset Directory Entry (Supports O(log N) binary lookup + frame-level streaming)
typedef struct __attribute__((packed)) {
    uint16_t semantic_id;      // Matches enum in asset_ids.h
    uint16_t fallback_id;      // Guaranteed present ID if optional cosmetic omitted on Tier 0
    uint16_t width_px;         // Single frame width
    uint16_t height_px;        // Single frame height
    uint8_t  anchor_x;         // Foot-center anchor X
    uint8_t  anchor_y;         // Foot-center anchor Y
    uint8_t  frame_count;      // 1..32 frames for this tier (mapped via anim_phase 0..255)
    uint8_t  pixel_format;     // RpakPixelFormat
    uint8_t  default_palette;  // Default palette index
    uint8_t  compression;      // 0=Raw, 1=RLE4 (ultra-fast on Tier 0/1), 2=LZ4 (Tier 2/3)
    uint16_t flags;            // bit 0: has_palette_cycle, bit 1: y_sort_tall, bit 2: flip_east_to_west
    uint32_t frame_table_off;  // Offset to array of uint32_t frame_offsets[frame_count]
    uint32_t unpacked_frame_sz;// Exact byte size of ONE decompressed frame (for LRU cache slot sizing)
} RpakEntry;

8.3 On-Demand Frame-Level Compression & Automated Build Validation
 * Per-Frame Independent Compression: Each animation frame inside an RpakEntry is compressed independently using RLE4 (a 25-line C99 decoder achieving 40–65% compression on 4bpp pixel art with zero scratch RAM) on Tier 0/1, or LZ4 on Tier 2/3. When mod_assets suffers a cache miss on Frame 5 of a 12-frame sword slash, it seeks directly to frame_offsets[5] and unpacks only Frame 5 (192 bytes) into the 64 KB LRU Sprite Cache—never decompressing the whole sheet!
 * Hard Compile-Time Guardrails in rpak_packer: The build immediately fails with a clear error message if:
   * Any Tier 0 or Tier 1 PNG contains more than 16 unique colors (including transparency).
   * Any sprite violates its tier's even-width requirement (width_px % 2 == 0 for clean 4bpp byte packing).
   * Any semantic_id referenced in manifest.json lacks a valid fallback_id on Tier 0/1.
   * Any single decompressed Tier 1 frame exceeds the LRU cache slot limit.
All four Phase 0 master specifications (01_GDD.md, 02_ENGINE_SPEC.md, 03_SYNTH_SPEC.md v2.0, and 04_ART_AND_ANIM.md) are now complete and cross-checked. Every gameplay mechanic, memory byte, networking edge case, musical fade, and pixel pipeline rule is locked in and ready to translate directly into pure ISO C99 code.
````

### ASSISTANT (Verbatim)

````markdown
All five master specifications are now stored in the repository and cross-audited—no stub code written yet, and nothing stored in the Antigravity brain directory.

### Files Added & Pushed
- [docs/02_ENGINE_SPEC.md](file:///home/antigravity/zaid-asim/Stormofkings/docs/02_ENGINE_SPEC.md) — Bare-metal modular C99 engine, arenas, VTables, `.rpak`, TLV A/B persistence, BFS flow-field, and `hal.h`.
- [docs/03_SYNTH_SPEC.md](file:///home/antigravity/zaid-asim/Stormofkings/docs/03_SYNTH_SPEC.md) — Procedural C99 DSP synth v2.0 (FM, Karplus-Strong, SVF, 4-stage organic fades, ambience, `AudioVisSync`, zero villager voices).
- [docs/04_ART_AND_ANIM.md](file:///home/antigravity/zaid-asim/Stormofkings/docs/04_ART_AND_ANIM.md) — Multi-tier pixel art, 16-color hue-shifted palettes, 60 FPS normalized animations, modular layering, and `.rpak` packer spec.
- [docs/SPEC_SUITE_AUDIT.md](file:///home/antigravity/zaid-asim/Stormofkings/docs/SPEC_SUITE_AUDIT.md) — Full cross-spec audit reconciling all 5 documents (`01_GDD.md` through `05_AI_RULES_AND_GUARDRAILS.md`).
- [logs/chat_transcript.md](file:///home/antigravity/zaid-asim/Stormofkings/logs/chat_transcript.md) & [logs/action_log.md](file:///home/antigravity/zaid-asim/Stormofkings/logs/action_log.md) — Verbatim Turn 3 log and high-level rationale.

### Critical Issues Caught Before Writing Code
Full details are in [docs/SPEC_SUITE_AUDIT.md](file:///home/antigravity/zaid-asim/Stormofkings/docs/SPEC_SUITE_AUDIT.md), including:
1. **`RoomInstance` blows RAM ceilings as drafted:** `tiles[64*64]` (`16 KB`) + `flow_dist[48*48]` (`2.3 KB`) ≈ `18.7 KB/room` → `4` rooms = **`74.8 KB`** (exceeds `SessionArena = 54 KB`), and `16` server rooms = **`299 KB`** (exceeds headless `≤ 128 KB`). We should split static ROM bases + compact mutable deltas / typed dungeon slots (`48×48`).
2. **`soft_clip_q15()` overflows `int16_t` at `x = 32767`:** returns `32768` → wraps to `-32768` (speaker pop). Needs clamping and well-defined integer math.
3. **`engine_fm_step()` signed left-shift UB:** `<< 9` / `<< 11` on potentially negative `int32_t` values fails UBSan under ISO C99; cast to `uint32_t` before shifting.
4. **`room_rebuild_flow_field()` OOB & elevation gaps:** `flow_dist` is `48×48` while `tiles` is `64×64`, needs bounds checks (`width*height <= 2304`, `tail < 2304`), `elevation_z`/stairs checks, and `-Wconversion` casts.
5. **`engine_step_frame()` `alpha` wraparound:** if `MAX_CATCHUP_TICKS` hits, `accumulator_us` can exceed `SIM_TICK_US`, wrapping `uint8_t alpha`.
6. **`.rpak` entry size mismatch:** `02_ENGINE_SPEC.md` says 16 B, while `04_ART_AND_ANIM.md` defines 24 B (with `frame_table_off` + `unpacked_frame_sz` for per-frame streaming). Use the 24 B layout with explicit Little-Endian readers (no `__attribute__((packed))`).
7. **Other verified sizes:** `TileCell` = `4 B` (exact), `Actor` = `32 B` (16 B headroom under `48 B`), `AudioVisSync` = `8 B`, `RpakHeader` = `32 B`, Tier 1 audio = `~22 KB` (10 channels per `03_SYNTH_SPEC.md` v2.0).

### Ready for Phase 1
All 5 specs are now locked and pushed to `origin/main`. Before starting the first vertical C99 module (e.g., `src/core/engine_types.h` + `hal.h` + `src/core/mod_flowfield.c` with strict C99 + ASan/UBSan tests), let me know:
1. Which module you want to build first, and
2. Your preference for **Generic Villagers** (count/cap, ambient vs interactable, and whether they yield/pass through players on narrow tiles).
````

---

## Session 001 — Turn 4 — 2026-12-29T17:12:16Z

### USER (Verbatim)

````text
So now tell me every issue and every problem, questions, doubts, and how the execution should be and everything right in detail, how the visuals are going to be made, how everything is going to work. Ask everything you need to know and everything you are confused with and all the preferences and everything and don't assume anything. So ask me everything, analyze first the whole of the project and ask in details everything, every doubt and how to manage everything.
````

### ASSISTANT (Verbatim)

````markdown
I audited the full 5-document suite end-to-end and checked what is actually installed in this VM (`gcc 13.3.0`, `clang`, `make`, `cmake`, `python3`, `node` are available; `libsdl2-dev`, `emcc`, Android NDK, and KaiOS SDK are **not** installed). Everything below is saved in [docs/PHASE0_OPEN_QUESTIONS_AND_EXECUTION_PLAN.md](file:///home/antigravity/zaid-asim/Stormofkings/docs/PHASE0_OPEN_QUESTIONS_AND_EXECUTION_PLAN.md) and pushed to `origin/main`. I am **not** assuming answers to any of the decisions below before writing engine code.

---

## 1. Every Confirmed Issue, Bug & Contradiction

### A. Structural & RAM Bugs (Will Break Immediately If Coded As-Drafted)
1. **`RoomInstance` blows both RAM budgets:** `tiles[64*64]` (`16,384 B`) + `flow_dist[48*48]` (`2,304 B`) ≈ `18.7 KB/room`.
   - `4` local rooms = **`74.8 KB`** → exceeds `SessionArena` (**`54 KB`**) before adding players, 20 named NPCs, generic villagers, Stalkers, mobs, traps, loot, or net buffers.
   - `16` server rooms = **`299 KB`** → exceeds headless server (**`≤ 128 KB`**) by >2.3×.
2. **Bridges (`z=0` under `z=1`) cannot exist in a single `TileCell` grid:** One `TileCell` per `(x, y)` stores only one layer, so it cannot represent both a floor below (`z=0`) and a bridge deck above (`z=1`) at the same tile.
3. **One `flow_dist` cannot serve multiple distinct goals at once:** Stalker 1 (Hunter → noise/player), Stalker 2 (Trapper → 4 tiles ahead of facing), Stalker 3 (Lurker → Relic Vault), and Companions (→ downed player) all need different goal tiles simultaneously.
4. **Missing per-room entity/object storage:** `RoomInstance` has no defined arrays yet for Stalkers, minor dungeon mobs, Gym bosses, dropped unbanked loot piles, Tovin's stun caltrops, torches/emitters, or tall props/pillars.
5. **`TileCell.flags` is 100% full (8/8 bits used):** No bits remain for stair direction (N/S/E/W to stop oscillation), `water`, `forge`, `soup_pot`, `torch`, `tall_grass`, `doorway`, or `secret_hint`. (Needs a ROM material table keyed by `base_tile_id` or extra byte.)
6. **`Actor` is `32 B` (good — 16 B left under `48 B`),** but still needs explicit fields for `tap_turn_ticks`, `combo_step`, `combo_queued`, `invuln_ticks`, `revive_target`, `revive_progress`, `dash_cooldown`, `owner_id`, `ai_state` / `stalker_kind`, `noise_cooldown`, and `hit_flash_ticks`.

### B. Gameplay & Control Contradictions
7. **NO Dash button in Dungeon controls:** [docs/01_GDD.md](file:///home/antigravity/zaid-asim/Stormofkings/docs/01_GDD.md) maps Dungeon buttons strictly to `A = Sword`, `B = Pickaxe`, `Start = Pause/Map` — no Dash! Yet Stalker `HUNT` is `10 ticks/tile` (faster than base walk `12 ticks/tile`) and relies on players using Dash.
8. **`step_speed = 21` arrives in 13 ticks, not 12:** From `step_progress = 255`, `255 - 12×21 = 3` (arrives on tick 13). (`43` hits 0 on tick 6 ✓; `16` hits 0 on tick 16 ✓.) Fix: start at `252` (`12×21`) or change walk speed rule.
9. **Hitbox phase mismatch:** GDD ticks `2/4/6 (12t)`, `2/4/7 (13t)`, `4/6/10 (20t)` map to slightly different active ranges (`42..127`, `39..118`, `51..128`), while [AGENTS.md](file:///home/antigravity/zaid-asim/Stormofkings/AGENTS.md) locks `anim_phase 48..144`.
10. **4-Way split-screen vs 7-tile torch radius:** On Tier 1 split-screen (`160×120` = `10×7.5` tiles), the screen only shows `±5 × ±3.75` tiles — smaller than the 7-tile torch radius! On Tier 1 full-screen (`20×15`) and Tier 2/3 `16:9`, 7 tiles is smaller than the screen (need rule for outside-radius rendering).
11. **Missing game specs:** Minor dungeon mobs (types/HP/damage/speed/AI/drops), Stalker hit invulnerability frames (4-Heart hit vs 6-Heart start = 2 touches kills you without i-frames!), player-vs-player collision in 1-tile tunnels, friendly fire, diagonal input handling, Gym Dodge Roll distance/i-frames/cooldown, Sword Hit 3 (`2-tile thrust` vs `3×3 spin`), economy prices, and endless Floor 4+ scaling formula.

### C. C99 / DSP / Serialization Bugs
12. `soft_clip_q15()` overflows `int16_t` at `x = 32767` (returns `32768` → wraps to `-32768`, speaker pop).
13. `engine_fm_step()` has signed left-shift UB (`<< 9` / `<< 11` on negative `int32_t`).
14. `engine_ks_step()` `ks_buf[256]` at `44,100 Hz` cannot play below `~172 Hz` (F3) — cuts off low harp/lute/bass notes (`E2–C3`).
15. `svf_process()` cutoff `f_q12` depends on sample rate (`11/22/44.1/48 kHz`) — needs per-rate coefficients.
16. `lfsr` uses unary minus on unsigned (`-(lfsr & 1u)`).
17. `engine_step_frame()` `alpha` wraps `uint8_t` when `MAX_CATCHUP_TICKS` hits early.
18. `room_rebuild_flow_field()` overflows on `64×64` rooms, ignores `elevation_z`/stairs, and fails `-Wconversion`.
19. `__attribute__((packed))` appears in Docs 1, 3, and 4 — banned by [AGENTS.md](file:///home/antigravity/zaid-asim/Stormofkings/AGENTS.md); use explicit Little-Endian byte packers.
20. **Cross-doc mismatches:** `RpakEntry` `16 B` (`02`) vs `24 B` (`04`); Tier 1 audio `8 ch` (`01/02`) vs `10 ch` (`03` v2.0); Sync Code `7A2F-91C` (`01`) vs `K7M2-9P4X` (`02`); `CRC32` vs `SHA-256`; single `save.bin` vs A/B `save_a.bin`/`save_b.bin`.
21. **4-digit PIN security:** Only 10,000 combinations — needs server rate-limiting, salt/KDF, and TTL expiry.

### D. Multiplayer Edge Cases
22. Sleeping to advance the day when players are in different rooms.
23. Companion cleanup if recruiting player forfeits/disconnects.
24. Shared vs private Floor N dungeon instances.
25. Dropped loot cleanup if all living players leave/faint before picking it up.
26. Solo mid-dungeon quit/resume policy vs crash recovery.
27. Host disconnect behavior (end session vs host migration).

---

## 2. How Visuals, Audio & Execution Should Actually Work

### How Visuals Will Be Made (Without "AI Pixel Slop")
The biggest real-world bottleneck in this project is authoring **multi-tier pixel art** across 4 resolutions + normal maps + portraits + 20 named villagers + generic villagers + 3 Stalkers + 5 bosses + 60 FPS animations. Three realistic paths:
- **Path A (Fastest & cleanest for Tier 1):** Deterministic Python/C99 pixel-art generator scripts producing genuine `16×16` / `16×24` sprites strictly on the target grid, exact ≤16 hue-shifted palette colors, hard binary alpha, zero mixels, zero AA blur, modular layers (Body, Hair/Hat, Tool, Smear), compiled through `tools/rpak_packer`.
- **Path B (Concept-assisted):** AI concept generation (`generate_image`) → Python nearest-neighbor grid-snap + hard 16-color quantization + manual/script cleanup → `tools/rpak_packer`. Better organic silhouettes, but needs manual cleanup so feet anchors and walk cycles don't drift.
- **Path C (Hybrid / Artist later):** Build with crisp Path A assets matching final `.rpak` sizes/anchors now, and swap in hand-authored Aseprite PNGs later with zero C code changes.
- **Recommended tier order:** Lock **Tier 1 (`16×16` / `16×24` 4bpp)** completely first before touching Tier 2 (`32×32`) or Tier 3 (`64×64` + normal maps).

### How Audio & Music Will Be Made
- Engine ships **0 KB** of WAV/MP3/OGG files.
- AI composes the 4 long-form C99 pattern suites (`Village`, `Temple`, `Dungeon`, `Gym`) and SFX recipes directly in C tables.
- A **dev-only CLI tool** renders offline `.wav` previews so you can *actually listen* and approve/adjust melodies, fades, indoor LPF sweeps, and Stalker tension layers before locking them.

### Recommended Execution Order (Phased Vertical Slices)
Each phase finishes with strict C99 (`-std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow`), ASan/UBSan tests, forbidden-symbol `grep` check, `sizeof()` RAM report, verbatim logs, and Git push:
- **Phase 0 (Now):** Lock your answers to the questions below, patch spec bugs, add `.gitignore`, `Makefile`, and directory skeleton.
- **Phase 1 — Pure C99 Core (zero OS deps):** `engine_types.h`, static arenas, `hal.h`, fixed `mod_flowfield.c` + LOS, grid movement + stairs + bridges + named/generic villager deterministic scheduler, combat/digging/Stalkers/companions/downed-revive-forfeit, and `mod_persist.c` (Little-Endian TLV A/B CRC32).
- **Phase 2 — `.rpak` Pipeline, Tier 1 Art & Software Renderer:** `tools/rpak_packer`, palettes, modular Tier 1 art, map compiler (`assets_src/maps/` → ROM C arrays), `mod_assets.c` (64 KB LRU cache), `render_sw_4bpp.c` (3-pass, strict viewport clipping, Y-sort, 4-way split-screen, torch mask, HUD/dialogue), plus headless PNG framebuffer dump tests so we can visually inspect real rendered frames.
- **Phase 3 — Procedural C99 Audio:** DSP core (fixed `soft_clip_q15`, safe FM/KS/SVF/LFSR), lock-free SPSC ring buffer, indoor LPF sweep, 4-stage fade + hysteresis, Stalker tension slew, 4 long-form suites + SFX + offline `.wav` review export.
- **Phase 4 — Playable Builds:** `mod_input.c` + `hal_pc_sdl.c` (needs `libsdl2-dev`) and/or `hal_wasm.c` (needs Emscripten for browser/JioPhone preview).
- **Phase 5 — Networking & Full Content:** `mod_net.c` (split-screen multiplexing, `SessionWorldState` vs `PlayerProfile`), `relic_server` (≤128 KB), UDP LAN + WS Relay + Sync Code API, all 5 Gym Guardians, full dungeon wing library, house customization & Soup Pavilion.
- **Phase 6 — Extra Tiers & Platforms:** Tier 0 (Watch), Tier 2 (Android), Tier 3 (PC HD + normal maps + Schroeder reverb), Linux STB (`/dev/fb0`), KaiOS packaging.

---

## 3. Every Question I Need You to Answer (No Assumptions)

Reply by number (or section) — full checklist is also in [docs/PHASE0_OPEN_QUESTIONS_AND_EXECUTION_PLAN.md](file:///home/antigravity/zaid-asim/Stormofkings/docs/PHASE0_OPEN_QUESTIONS_AND_EXECUTION_PLAN.md):

**A. Identity & Scope**
1. Official game title: `Project Relic`, `Storm of Kings`, or another name?
2. v1.0 MVP slice: (A) Small Village + 1 Dungeon Floor + 2 Stalkers + 1 Companion + Audio, (B) Full Village + Temple + Gym + 4+ Floors, or (C) Core engine + tests first?
3. Platform priority order (e.g., Headless tests → PC SDL2 / WASM browser → Linux STB → JioPhone → Android → Watch)?

**B. Controls & Combat**
4. **How do players Dash inside the Dungeon** (with only `D-Pad + A + B + Start`)? Double-tap direction, hold `Select`, context-smart `B` (Pickaxe when facing diggable wall, Dash otherwise), or rebalance walk/Stalker speeds?
5. Sword Hit 3: always 2-tile thrust, always 3×3 spin, or depends on Sword tier?
6. Diagonal keyboard input (WASD/Arrows): ignore, last-pressed axis wins, or alternate X/Y?
7. Co-op player-vs-player collision in 1-tile tunnels: solid or pass-through?
8. Friendly fire: off?
9. Post-hit invulnerability frames + knockback after Stalker hit (e.g., 1.0–1.5 s)?
10. Outside the 7-tile torch radius on Tier 1 full-screen & Tier 2/3 widescreen: pitch black, stone-framed vignette, or dimmed explored map memory?
11. Minor dungeon mobs: which types (slime/scarab/ruin guard/bat?), HP, damage, speed, drops?
12. Village Gym: keep all 5 Guardian names from `01_GDD.md`, starting with 1 boss first?

**C. Generic Villagers & Village**
13. Generic villager count/cap (fixed e.g. 8/12/16, or tier-scaled)?
14. Interactivity: purely visual/ambient, or short 1-line text on `A` (no portrait, no talking blips)?
15. Collision: soft pass-through/yield (never blocks doors/stairs) or solid on wide roads only?
16. Locations: outdoor Village only, or also Soup Stall / Temple steps / Gym crowd?
17. Appearances: fixed deterministic ROM roster or randomized daily?
18. Can players enter named villagers' homes? In solo play, what sits on the other 3 cottage plots?

**D. RAM & Architecture Fixes**
19. `RoomInstance` RAM fix: approve (A) read-only ROM base maps + compact delta / typed room slots so Tier 1 stays `≤ 350 KB` and Server `≤ 128 KB`, or (B) raise `SessionArena`?
20. Approve compact bridge/overhead overlay list per room for `z=0` under `z=1`?
21. Approve sequential `flow_dist` rebuilds inside `FrameScratchArena` per unique goal?
22. Exact walk `step_progress`: start at `252` (`12×21`, exact 12 ticks) or change `step_speed`?

**E. Visuals, Maps & UI**
23. Tier 1 art method: Path A (deterministic procedural pixel-art scripts), Path B (AI concept + snap/quantize/cleanup), or Path C (hand-authored Aseprite/PNGs later with Path A now)?
24. Lock Tier 1 (`16×16`/`16×24`) completely before Tier 2/3?
25. Map authoring format: ASCII/CSV/JSON compiled to C arrays, or Tiled (`.tmx`/`.tmj`)?
26. Villager 32×32 static bust portraits now, or text-box-only first?
27. Language/font: English ASCII `5×7` only for v1.0, or multi-script/Unicode?

**F. Audio**
28. Approve AI-composed C99 pattern scores + dev-only offline `.wav` review exports (0 KB shipped audio)?
29. Approve expanding Karplus-Strong delay buffer / downsampling for low notes (`E2–C3`) on `44.1 kHz`?
30. Optional paper-scroll text tick toggle: default OFF (silent text), toggleable?

**G. Multiplayer & Persistence**
31. Network rollout order: local split-screen → UDP LAN → WS Relay (`relic_server`) → Bluetooth?
32. Relay & Sync Code hosting plan (self-hosted vs cloud)? Confirm 6-digit PIN + rate-limit/TTL + 8-char Sync Code (`K7M2-9P4X`)?
33. Solo mid-dungeon quit/resume: save entrance/day only, or mid-dungeon snapshot?
34. Multiplayer sleep/day advance: unanimous bed, host trigger, or 00:00 rollover only?
35. Same shared Floor N dungeon instance for everyone on Day D (with `EXPIRING` rule)?

**H. Multi-Agent Workflow & Tooling**
36. How do you want to test/preview builds from this VM: (1) headless unit tests + PNG frame dumps + WAV previews, (2) WASM HTML5 build, and/or (3) SDL2 PC binary?
37. Multi-agent Git flow: direct commits to `main` or feature branches + PRs?
38. Transcript log rotation: keep one single `logs/chat_transcript.md` forever, or split per session (`logs/sessions/session_NNN.md`) so agents don't overload context later?
39. `.gitignore` rules: ignore `build/`, `*.o`, temp `.wav`/`.png` previews (keep sources, specs, `assets_src/`, and logs in Git)?
40. Approve installing `libsdl2-dev` (and/or `emscripten`) when we reach Phase 4?
````
