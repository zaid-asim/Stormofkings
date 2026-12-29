# Phase 0 Master Review: Issues, Open Questions, Art/Audio Workflow & Execution Plan

Created: 2026-12-29  
Status: **Awaiting Owner Decisions — Do NOT assume answers before coding.**  
Environment Verified: `gcc 13.3.0`, `clang`, `make`, `cmake`, `python3`, `node` installed. `libsdl2-dev` (SDL2), Emscripten (`emcc`), Android NDK, and KaiOS SDK are **not** currently installed.

---

## 1. Confirmed Bugs, Contradictions & Design Gaps Found Across All 5 Docs

### 1.1 Memory & Data Structure Bugs
1. **`RoomInstance` exceeds RAM budgets:**
   - `tiles[64*64]` (`16,384 B`) + `flow_dist[48*48]` (`2,304 B`) ≈ `18,696 B/room`.
   - `4` rooms = **`74.8 KB`** → exceeds **`SessionArena = 54 KB`** before adding `SessionWorldState`, 20 named NPCs, generic villagers, 16 players, Stalkers, mobs, loot piles, traps, or net buffers.
   - `16` server rooms = **`299 KB`** → exceeds **headless server `≤ 128 KB`** by >2.3×.
2. **Single `TileCell` per `(x, y)` cannot represent multi-layer bridges:**
   - `01_GDD.md` & `04_ART_AND_ANIM.md` describe walking under a bridge (`z = 0`) while another player sprints on top (`z = 1`) at the same `(x, y)`. A flat `TileCell tiles[W*H]` array stores only **one** cell per `(x, y)`. Needs either a compact overlay/bridge layer or `TileCell` multi-layer rule.
3. **Missing simulation arrays in `RoomInstance`:**
   - No defined storage yet for: Stalkers (3/floor), minor dungeon mobs, Gym Guardians, dropped unbanked loot piles (from forfeit/midnight), Tovin's stun caltrops, torches/emitters, or tall props/pillars.
4. **Full `TileCell.flags` bitfield (all 8 bits used):**
   - `z` (0–1), `solid` (2), `diggable` (3), `stairs_up` (4), `stairs_down` (5), `chest` (6), `dug_open` (7).
   - No room left in `flags` for stair orientation (N/S/E/W to stop oscillation), `water`, `forge`, `soup_pot`, `torch`, `tall_grass`, `doorway`, or `secret_hint`. (Can live in a ROM table indexed by `base_tile_id`.)
5. **Single `flow_dist[48*48]` cannot track multiple simultaneous goals:**
   - Hunter chases loudest noise/closest player, Trapper targets 4 tiles ahead of facing, Lurker patrols Relic Vault, and Companions path to downed players. If they share one `flow_dist` array, they overwrite each other's goal unless rebuilt per distinct goal or given temporary scratch buffers inside `FrameScratchArena`.
6. **Missing `Actor` fields (32 B used, 16 B headroom under 48 B limit):**
   - Still need slots for: `tap_turn_ticks`, `combo_step`, `combo_queued`, `invuln_ticks`, `revive_target`, `revive_progress`, `dash_cooldown`, `owner_id` (for recruited companions), `ai_state` / `stalker_kind`, `noise_cooldown`, `hit_flash_ticks`.

### 1.2 Gameplay & Control Contradictions
7. **NO Dash button in Dungeon controls! (Major contradiction):**
   - `01_GDD.md` §4.2 maps Dungeon buttons to: `D-Pad = Move`, `A = Sword`, `B = Pickaxe`, `Start = Pause/Map`.
   - Yet §7.2 sets Stalker `HUNT` speed to `10 ticks/tile` (faster than normal walk `12 ticks/tile`), saying *"forcing players to use Dash, corners, traps, or newly dug shortcuts"*. How does a player Dash inside a Dungeon?
8. **`step_speed = 21` takes 13 ticks, not 12:**
   - Starting from `step_progress = 255`: `255 - 12×21 = 3` (arrives on tick 13). (`step_speed = 43` hits `0` on tick 6 ✓; `step_speed = 16` hits `0` on tick 16 ✓). Fix: either `start = 252` (`252 / 12 = 21`) or `step_speed = 22` / `step_progress` exact integer formula.
9. **Hitbox phase vs tick table mismatch:**
   - Hit 1 (`2/4/6 = 12t`) → active ≈ `anim_phase 42..127`; Hit 2 (`2/4/7 = 13t`) → `39..118`; Hit 3 (`4/6/10 = 20t`) → `51..128`. `AGENTS.md` locks `48..144`.
10. **4-Way Split-Screen camera vs 7-tile torch radius:**
    - On Tier 1 `4-way split-screen` (`160×120` per quadrant = `10×7.5` tiles), horizontal view is only `±5` tiles and vertical is `±3.75` tiles (smaller than the 7-tile radius). On Tier 1 full-screen (`20×15` tiles) and Tier 2/3 widescreen (`16:9`), 7 tiles is smaller than the screen — undecided whether out-of-radius tiles render pure black, stone-framed, or dimmed "explored memory".
11. **Undocumented core gameplay details:**
    - Minor dungeon mobs (types, HP, damage, speed, AI, drops) are not specified anywhere.
    - Stalker post-hit invulnerability frames (4 Hearts = 8 HP vs starting 6 Hearts = 12 HP → 2 touches = Downed with no i-frame spec!).
    - Player-vs-player collision in 1-tile dungeon corridors (solid blocking vs soft pass-through).
    - Friendly fire (sword/shockwave).
    - Diagonal keyboard input handling (WASD/Arrows).
    - Exact Gym Dodge Roll distance, duration, i-frame window, and cooldown.
    - Sword Hit 3: `2-tile thrust` vs `3×3 spin` (`01_GDD.md` says "or").
    - Economy numbers (gem values, soup costs, forge costs, house furniture prices, Heart Shard thresholds).
    - Exact floor count/wing library scope for v1.0 + endless scaling formula past Floor 4.

### 1.3 C99, DSP & Serialization Bugs
12. **`soft_clip_q15()` overflows `int16_t` at `x = 32767`** → returns `32768`, wraps to `-32768` (speaker pop).
13. **`engine_fm_step()` signed left-shift UB** (`<< 9` / `<< 11` on negative `int32_t`).
14. **`engine_ks_step()` buffer length too short at 44.1 kHz:** `ks_buf[256]` minimum pitch = `44100/256 ≈ 172 Hz` (F3) — cannot play low harp/lute/bass notes (`C3`/`D2`) without larger buffer or octave down-sampling.
15. **`svf_process()` cutoff coefficient `f_q12` is sample-rate dependent** — must compute tables per tier sample rate (`11,025 / 22,050 / 44,100 / 48,000 Hz`).
16. **`lfsr` unary minus on unsigned** (`-(lfsr & 1u)`) — replace with ternary for strict portability.
17. **`engine_step_frame()` `alpha` wraps `uint8_t`** when `MAX_CATCHUP_TICKS` hits with `accumulator_us >= SIM_TICK_US`.
18. **`room_rebuild_flow_field()` OOB & elevation gaps** (48×48 vs 64×64, missing `tail < 2304`, missing `elevation_z`/stairs, `-Wconversion` casts).
19. **`__attribute__((packed))` used in docs 1/3/4** — violates `AGENTS.md`; use explicit Little-Endian byte readers/writers.
20. **Cross-doc mismatches:** `RpakEntry` `16 B` (`02_ENGINE`) vs `24 B` (`04_ART`); Tier 1 audio `8 ch` (`01/02`) vs `10 ch` (`03` v2.0); Sync Code `7A2F-91C` (`01_GDD`) vs `K7M2-9P4X` (`02_ENGINE`); hash `CRC32` vs `SHA-256`; save file single `save.bin` vs A/B `save_a.bin`/`save_b.bin`.
21. **4-digit PIN Sync Code security:** Only 10,000 combinations — vulnerable to brute force without server rate-limiting, salt/KDF, and TTL expiry.

### 1.4 Multiplayer & Multi-Room Edge Cases
22. Sleeping / advancing the day when players are in different rooms (all in bed vs host override vs only 00:00).
23. Disconnect/forfeit while holding a recruited companion (return to village or reassign?).
24. Shared Dungeon Floor instance vs per-party floor instance (if P1 is on Floor 1 and P2 enters Floor 1, same instance or option for private?).
25. Unbanked loot piles on forfeit/midnight if no living player remains on the floor.
26. Mid-run save/resume rules if a solo player exits inside a dungeon (keep snapshot, forfeit, or save-at-entrance only?).
27. `SessionWorldState` host migration vs session ends on host disconnect.

---

## 2. Complete Checklist of Decisions Needed From Owner

Please answer whichever sections you want to lock first (or reply by number):

### A. Project Identity & Scope
1. **Official title:** `Project Relic`, `Storm of Kings`, or something else?
2. **v1.0 MVP target:** Which exact playable slice proves the game first?
   - Option A: Small Village slice + 1 Dungeon Floor + 2 Stalkers + Sword/Pickaxe + 1 Companion + Audio
   - Option B: Full Village (all 20 named + generic villagers) + Temple + Gym + 4+ Floors
   - Option C: Core engine modules + unit tests first, content second
3. **Platform priority order:** e.g. (1) Headless C99 tests → (2) PC (SDL2) or Browser/WASM preview → (3) Linux STB `/dev/fb0` → (4) JioPhone KaiOS → (5) Android → (6) Smartwatch?

### B. Controls & Gameplay Feel
4. **How do players Dash/Sprint inside the Dungeon** (with only `D-Pad + A + B + Start`)?
   - Double-tap direction?
   - Hold `Select` / modifier?
   - Context-smart `B` (Pickaxe if facing diggable/breakable wall, Dash otherwise)?
   - Raise base walk speed or lower Stalker `HUNT` speed?
5. **Sword Hit 3:** 2-tile thrust, 3×3 spin, or varies by Sword Tier (e.g. Bronze/Iron = thrust, Knight/Relic = spin)?
6. **Diagonal input (WASD / Arrow keys):** Ignore diagonals, last-pressed axis wins, or alternate X/Y?
7. **Co-op player-vs-player collision:** Solid blocking or soft pass-through in dungeons/narrow stairs?
8. **Friendly fire:** Off? (Recommended for co-op.)
9. **Stalker combat fairness:** Invulnerability frames after being hit (e.g., 60–90 ticks = 1.0–1.5 s) + knockback?
10. **Fog-of-war outside 7-tile torch radius on widescreen PC/Tier 2–3:** Pitch black, stone-framed vignette, or dimmed explored map memory?
11. **Minor dungeon mobs:** What creatures do you want (e.g., slime, scarab, skeleton/ruin guard, bat) — HP, speed, damage, drops?
12. **Village Gym Guardians (5 bosses):** Keep all 5 names from `01_GDD.md`, and start with 1 Guardian in v1.0?

### C. Generic Villagers & Living Village
13. **Generic villager count/cap:** Fixed count (e.g., 8 / 12 / 16 / 20) or scaled by tier (e.g., 4 on Tier 0 Watch, 12–16 on Tier 1–3)?
14. **Generic villager interactivity:** Purely ambient (walk + animations, no dialogue) or short 1-line flavor text on `A` (no portrait, no talking blips)?
15. **Generic villager collision:** Soft pass-through / sidestep yield (so they never trap players in doorways/stairs), or solid confined to wide roads only?
16. **Generic villager locations:** Outdoor Village only, or also Soup Stall / Temple steps / Gym crowd?
17. **Appearance pool:** Fixed deterministic ROM roster (seeded IDs) or randomized daily?
18. **Villager homes & 4 Player Cottages:** Can players enter named villagers' homes? In solo mode, what sits on the other 3 player cottage plots?

### D. Architecture & RAM Reconciliation
19. **`RoomInstance` RAM strategy:**
    - Approve Option A: **ROM base maps (read-only) + compact mutable tile delta / typed room slots** (`1` Village `64×64` + `3` Dungeon `48×48` or delta-only on headless server) so Tier 1 stays `≤ 350 KB` and Headless Server stays `≤ 128 KB`?
    - Or Option B: **Raise `SessionArena` ceiling** slightly (e.g., 96 KB)?
20. **Multi-layer bridge representation:** Add a compact per-room bridge/overhead list (tile coords where `z=1` crosses over `z=0`)?
21. **Flow-field strategy for multiple Stalkers:** Rebuild sequentially into `FrameScratchArena` per unique goal inside the 60 Hz tick (zero extra persistent RAM!)?
22. **Exact `step_progress` math:** Start at `252` (`12 × 21 = 252`, exact 12 ticks!) or keep `255` with `step_speed = 22`?

### E. Visuals & Art Production Pipeline (How Art Actually Gets Made)
23. **Primary art creation method for Tier 1 (`16×16` / `16×24`):**
    - Option A: **Deterministic Python/C99 procedural pixel-art generators** (100% grid-aligned, exact ≤16 hue-shifted colors, binary alpha, zero mixels, zero AI blur — best for rapid playable milestones and clean modularity!).
    - Option B: **AI image concepting (`generate_image`) → Python pixel-snap + hard 16-color quantization + cleanup** (higher organic variety, needs manual cleanup pass for animation frames & anchors).
    - Option C: **Hand-authored Aseprite/PNGs supplied by you/artist**, while code uses crisp Option A art matching final `.rpak` specs.
24. **Tier rollout order:** Lock **Tier 1 (`16×16` / `16×24` 4bpp)** completely first before investing in Tier 2 (`32×32`) or Tier 3 (`64×64` + normal maps)?
25. **Map authoring format:** Hand-written ASCII/CSV/JSON maps compiled by a Python/C99 tool into ROM C arrays, or Tiled (`.tmx` / `.tmj`) exported to C arrays?
26. **Portrait & UI style:** Build crisp 32×32 Tier 1 static villager bust portraits now, or text-box-only first?
27. **Language / font:** English ASCII only (`5×7` = 640 B ROM) for v1.0, or plan multi-script/Unicode?

### F. Audio & Music Production
28. **Score composition workflow:** AI writes the 4 long-form C99 pattern suites (`Village`, `Temple`, `Dungeon`, `Gym`) + a dev-only CLI tool exports offline `.wav` preview files so you can actually listen and critique them before finalizing (game itself remains **0 KB** audio files)?
29. **Karplus-Strong low notes:** Approve bumping `ks_buf` / downsampling low octaves on Tier 2/3 (`44.1 kHz`) so deep harp/lute/bass notes (`E2–C3`) stay in tune?
30. **Dialogue paper-scroll tick toggle:** Default OFF (silent text per `AGENTS.md`), optional toggle in settings?

### G. Multiplayer, Relay Server & Persistence
31. **Networking rollout:** Build **local 1–4 split-screen** first → **UDP LAN** → **WebSocket Relay (`relic_server`)** → **Bluetooth** last?
32. **Online Relay & Sync Code hosting:** Do you plan to self-host `relic_server`, or use a cloud host? (Also confirm 6-digit PIN + server-side rate-limit/TTL, and 8-char Sync Code `K7M2-9P4X`.)
33. **Solo mid-dungeon save/quit:** Safe exit saves entrance/day, or allow saving mid-dungeon snapshot?
34. **Multiplayer sleep / day advance:** Unanimous sleep (all players enter beds), or host-triggers vote, or 00:00 auto-rollover only?
35. **Dungeon instances:** Same shared Floor N for all players in a session on Day D (with `EXPIRING` rule at 00:00)?

### H. Multi-Agent Repo, Logging & Testing Workflow
36. **How you want to inspect/play builds from this remote Linux VM:**
    - Headless C99 unit tests + framebuffer PNG snapshots + offline WAV previews?
    - Emscripten/WASM HTML5 browser build (requires installing Emscripten)?
    - SDL2 PC binary build (requires `sudo apt-get install libsdl2-dev`)?
37. **Git branching for multiple agents:** Direct commits to `main` (pull before start, push after every step), or feature branches + PRs?
38. **Transcript log rotation:** Keep appending to one giant `logs/chat_transcript.md`, or split into `logs/sessions/session_NNN_YYYY-MM-DD.md` so future agents don't burn context reading megabytes of old logs?
39. **Binary artifacts in Git:** Put `build/`, `*.o`, `*.wav`, temporary binaries in `.gitignore` (keeping sources, specs, `assets_src/`, `.rpak` packs if small, and logs in Git)?
40. **Package installs:** Approve installing `libsdl2-dev` (and/or `emscripten`) when we reach Phase 2?

---

## 3. Recommended Execution Roadmap (Phased Vertical Slices)

Each phase ends with **strict ISO C99 compile** (`-std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow`), **ASan/UBSan test pass**, **forbidden-symbol `grep` audit**, **updated `sizeof()` RAM report**, **verbatim logs**, and **Git push**.

### Phase 0 — Lock Architecture Decisions (NOW)
- Owner answers the open questions above.
- Update `docs/` with resolved RAM map (`RoomInstance` fix, `Actor` layout, bridge layer, Generic Villagers spec, Dungeon Dash rule, `RpakEntry` = 24 B, `soft_clip_q15` / FM shift / `alpha` fixes).
- Add `.gitignore` and minimal `Makefile` + directory skeleton (`src/core`, `src/gfx`, `src/audio`, `src/net`, `src/assets`, `src/persist`, `src/input`, `src/hal`, `tools`, `tests`, `assets_src`).

### Phase 1 — Bare-Metal Core Foundation (Pure C99, Zero OS Deps)
1. `src/core/engine_types.h` + `src/core/arena.c` + `src/hal/hal.h` (exact `sizeof()` compile-time checks, 4 arenas, `SIM_TICK_US` loop with clamped `alpha`).
2. `src/core/mod_flowfield.c` (bounds-safe, elevation-aware BFS flow-field + Bresenham LOS + unit test proving 48×48 update < 0.2 ms with zero `malloc`).
3. `src/core/mod_sim_move.c` (grid-locked movement, destination reservation, 4-frame input buffer, tap-to-turn, stairs/elevation, bridge layer, generic + named villager deterministic `world_minute` scheduler).
4. `src/core/mod_sim_combat.c` (3-hit combo, `anim_phase` hitboxes, 3-frame hitstop, pickaxe material tiers, noise emission, 3 Stalker archetypes, companion priority AI, downed + 2 s revive + 5 s forfeit).
5. `src/persist/mod_persist.c` (Little-Endian readers/writers, TLV chunks, CRC32, double-buffered A/B slots, crash-recovery unit test).

### Phase 2 — Asset Pipeline, Tier 1 Art & Software Renderer (`320×240` RGB565)
1. `tools/rpak_packer` (portable C99 compiler: validates ≤16 colors, even width, `fallback_id`, frame limits, RLE4 encoding, CRC32, generates `src/assets/asset_ids.h`).
2. Master 16-color hue-shifted palette bank (Dawn / Day / Dusk / Night + tunic swaps + palette cycling).
3. Modular Tier 1 art (`16×16` tiles, `16×24` body/hair/hat layers, weapons/pickaxes/smear arcs, 3 Stalkers, 1st Gym Guardian, UI icons, `5×7` bitmap font) packed into `assets_tier1.rpak`.
4. Map compiler (`assets_src/maps/` → ROM C arrays) for Village (`64×64`), Temple (`Z=0..2`), 4 Cottages (`16×12`), Gym (`24×20`), and Dungeon Floors (`48×48`).
5. `src/assets/mod_assets.c` (`.rpak` binary search + 64 KB LRU frame streaming cache).
6. `src/gfx/render_sw_4bpp.c` (3-pass viewport-clipped blitter, elevation+Y insertion sort, 4-way split-screen `160×120`, torch radius mask, `AudioVisSync` hooks, HUD & dialogue box).
7. Framebuffer-to-PNG headless test harness to visually inspect every tile, sprite, split-screen border, and Y-sort layer!

### Phase 3 — Procedural C99 Synthesizer (`mod_audio`)
1. `src/audio/dsp_tables.h` + `dsp_core.c` (`sin_lut`, `vol_lut`, `midi_inc_lut`, `slew_param`, `adsr_tick`, sample-rate-scaled `svf_process`, fixed `soft_clip_q15`, safe `engine_fm_step`, `engine_ks_step`, LFSR percussion).
2. `src/audio/mod_audio.c` (SPSC lock-free ring buffer, Indoor LPF sweep, 4-stage organic fade + doorway hysteresis, Stalker tension slew, 4-way split-screen single-music-bed + stereo SFX pan, 1-tap echo, `AudioVisSync`).
3. Long-form score composition (`Village`, `Temple`, `Dungeon`, `Gym`) + SFX recipes + **dev-only offline WAV exporter** so owner listens and signs off on every song/SFX before shipping.

### Phase 4 — Playable Vertical Slice HALs (PC SDL2 & Optional WASM)
1. `src/input/mod_input.c` (D-Pad + A + B + Start, 4-player keyboard mapping, gamepads).
2. `src/hal/hal_pc_sdl.c` (window, nearest-neighbor scaling, audio callback, atomic file storage).
3. Optional `src/hal/hal_wasm.c` (browser/JioPhone preview build if Emscripten installed).

### Phase 5 — Networking, Relay Server & Remaining Content
1. `src/net/mod_net.c` (Little-Endian 12 B framing, 4-way split-screen multiplexing, `SessionWorldState` vs `PlayerProfile` firewall, midnight `EXPIRING` instance rule).
2. `src/hal/hal_headless.c` + `relic_server` (≤ 128 KB RAM dedicated server + UDP LAN + WebSocket Relay + Sync Code API).
3. Remaining Dungeon Floors/Wings, all 5 Village Gym Guardians, full 20-named + generic villager dialogues/schedules, house customization & Soup Pavilion polish.

### Phase 6 — Tier 0 (Watch), Tier 2 (Android), Tier 3 (PC HD), Linux STB (`/dev/fb0`) & KaiOS Porting
- Implement thin HALs + Tier 2/3 renderer + `.rpak` packs (`32×32`, `64×64` + normal maps, Schroeder hall reverb).
