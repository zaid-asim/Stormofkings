# Action Log

All timestamps are UTC. Secrets, tokens, credentials, and raw private chain-of-thought/hidden system prompts are excluded.

---

## Session 001 — 2026-12-29T17:01:29Z (Repository Bootstrap, Constitution & Logging Setup)

### High-Level Rationale
- Established `AGENTS.md` at the repository root with a compulsory preamble enforcing that every AI agent reads and follows the Project Relic v1.0 Engineering Constitution and logs all work inside Git before pushing to `origin main`.
- Mirrored `AGENTS.md` byte-for-byte to `docs/05_AI_RULES_AND_GUARDRAILS.md` so both canonical file paths referenced in the constitution work identically.
- Created `logs/README.md`, `logs/action_log.md`, and `logs/chat_transcript.md` directly inside the repository so multi-agent work stays synchronized in Git without relying on external agent memory/brain directories.
- Did NOT create placeholder stub files for `docs/01_GDD.md`, `docs/02_ENGINE_SPEC.md`, `docs/03_SYNTH_SPEC.md`, or `docs/04_ART_AND_ANIM.md` because they were not provided yet, honoring the Anti-Slop "no stubs" rule.
- Preserved the user's constitution text faithfully, including adding a clarifying inline cross-reference on Section 8 Row 6 where the pasted markdown table cell truncated after `(elevation_z << 16) |`.

### Commands Executed
1. `ls -la && git status && git log -n 5 --oneline` (cwd: `/home/antigravity/zaid-asim/Stormofkings`)
   - Exit code: `128` (expected: `main` branch had no commits yet; directory contained only `.git`).
2. `git remote -v && git config --list --local`
   - Exit code: `0`
   - Remote `origin`: `https://github.com/zaid-asim/Stormofkings.git` (tracking `main`).
3. `mkdir -p docs logs && cp AGENTS.md docs/05_AI_RULES_AND_GUARDRAILS.md && diff -s AGENTS.md docs/05_AI_RULES_AND_GUARDRAILS.md`
   - Exit code: `0`
   - Output: `Files AGENTS.md and docs/05_AI_RULES_AND_GUARDRAILS.md are identical`
4. `git config user.name; git config user.email; whoami`
   - Exit code: `0`
   - Output: `Antigravity`, `noreply@github.com`, `antigravity`

### Files Created
- `AGENTS.md` — Compulsory preamble + multi-agent logging/Git sync protocol + complete Project Relic v1.0 Engineering Constitution.
- `docs/05_AI_RULES_AND_GUARDRAILS.md` — Byte-for-byte mirror of `AGENTS.md`.
- `logs/README.md` — Multi-agent logging and Git sync rules.
- `logs/action_log.md` — This chronological action log.
- `logs/chat_transcript.md` — Verbatim prompt/response record for Session 001.

### Notes on Missing Referenced Docs
- `docs/01_GDD.md` — Not yet provided.
- `docs/02_ENGINE_SPEC.md` — Not yet provided.
- `docs/03_SYNTH_SPEC.md` — Not yet provided.
- `docs/04_ART_AND_ANIM.md` — Not yet provided.

### Git Sync
- Branch: `main` -> `origin/main` (initial commit staged and pushed immediately after writing these log files).

---

## Session 001 — Turn 2 — 2026-12-29T17:05:45Z (Save `docs/01_GDD.md`, Add Generic Villagers Addendum & Cross-Spec Analysis)

### High-Level Rationale
- Checked `git status` and `git log` first per `AGENTS.md` (clean repo at `ee3f237`).
- Saved the full v1.0 `docs/01_GDD.md` document exactly as provided, adding a clearly separated `Owner Addendum (2026-12-29): Generic Villagers` so the user's new requirement is locked in without altering the original v1.0 text.
- Created `docs/01_GDD_ANALYSIS.md` to capture every concrete delta between `01_GDD.md` and higher-priority `AGENTS.md` (`05_AI_RULES_AND_GUARDRAILS.md`) — including the exact `248 KB` `MediaArena` match, `step_progress` `255..0` vs `0..15`, Y-sort key, packed struct ban, integer-only formulas, zero-click audio slewing, A/B save slots, and generic villager RAM/congestion design notes.
- Did NOT create stub files for `02_ENGINE_SPEC.md`, `03_SYNTH_SPEC.md`, or `04_ART_AND_ANIM.md`.
- Kept all files inside the Git repository (nothing written to the Antigravity brain directory).

### Commands Executed
1. `git status && git log -n 5 --oneline` (cwd: `/home/antigravity/zaid-asim/Stormofkings`)
   - Exit code: `0`
   - Clean working tree on `main` at commit `ee3f237`.

### Files Created / Modified
- Created `docs/01_GDD.md` — Complete v1.0 Master Game Design & Technical Architecture Document + Owner Addendum for Generic Villagers.
- Created `docs/01_GDD_ANALYSIS.md` — Cross-spec reconciliation matrix (`01_GDD.md` vs `AGENTS.md`) and Generic Villagers engineering notes.
- Appended `logs/action_log.md` — This Turn 2 log entry.
- Appended `logs/chat_transcript.md` — Verbatim Turn 2 prompt and response.

### Git Sync
- Previous commit: `ee3f237`.
- Staged, committed, and pushed to `origin/main` immediately after updating logs.

---

## Session 001 — Turn 3 — 2026-12-29T17:07:49Z (Save Docs 2, 3, 4 & Full 5-Doc Cross-Spec Audit)

### High-Level Rationale
- Checked `git status` and `git log` first per `AGENTS.md` (clean repo at `18b99d5`).
- Saved `docs/02_ENGINE_SPEC.md` (v1.0), `docs/03_SYNTH_SPEC.md` (v2.0), and `docs/04_ART_AND_ANIM.md` (v1.0) faithfully inside the repository with clean markdown formatting.
- Completed a rigorous cross-spec engineering audit across all five specifications in `docs/SPEC_SUITE_AUDIT.md`, catching critical pre-implementation bugs: `RoomInstance` RAM overflow vs `SessionArena` (74.8 KB > 54 KB) and headless server (299 KB > 128 KB), `soft_clip_q15()` `int16_t` overflow at `x=32767`, `engine_fm_step()` signed left-shift UB, `room_rebuild_flow_field()` 64×64 vs 48×48 OOB & elevation gaps, `engine_step_frame()` `alpha` wraparound, `__attribute__((packed))` wire/disk violations, `RpakEntry` 16 B vs 24 B mismatch, and Tier 1 audio 8 vs 10 channel delta.
- Confirmed `TileCell` = 4 B, `Actor` = 32 B (≤ 48 B), `RpakHeader` = 32 B, `AudioVisSync` = 8 B, and Tier 1 audio ≈ 22 KB.
- Stored zero files in the Antigravity brain directory; kept everything in Git.

### Commands Executed
1. `git status && git log -n 5 --oneline` (cwd: `/home/antigravity/zaid-asim/Stormofkings`)
   - Exit code: `0`
   - Clean working tree on `main` at commit `18b99d5`.

### Files Created / Modified
- Created `docs/02_ENGINE_SPEC.md` — Complete v1.0 bare-metal modular C99 engine & persistence spec.
- Created `docs/03_SYNTH_SPEC.md` — Complete v2.0 procedural C99 synthesizer & musical continuity spec.
- Created `docs/04_ART_AND_ANIM.md` — Complete v1.0 multi-tier pixel art, 60 FPS animation & `.rpak` spec.
- Created `docs/SPEC_SUITE_AUDIT.md` — Cross-spec RAM, UB/overflow, `-Wconversion`, and mismatch audit across all 5 docs.
- Appended `logs/action_log.md` — This Turn 3 entry.
- Appended `logs/chat_transcript.md` — Verbatim Turn 3 prompt and response.

### Git Sync
- Previous commit: `18b99d5`.
- Staged, committed, and pushed to `origin/main` immediately after updating logs.

---

## Session 001 — Turn 4 — 2026-12-29T17:12:16Z (Full Project Analysis, Open Questions, Art/Audio Workflow & Execution Plan)

### High-Level Rationale
- Checked `git status` and `git log` per `AGENTS.md` (clean repo at `d6cdda2`).
- Checked actual installed toolchain in the VM (`gcc 13.3.0`, `clang`, `make`, `cmake`, `python3`, `node` present; `libsdl2-dev` and `emcc` not installed) so execution planning reflects real environment facts.
- Performed a deep end-to-end review across all 5 specs (`01_GDD.md` through `05_AI_RULES_AND_GUARDRAILS.md`) and wrote `docs/PHASE0_OPEN_QUESTIONS_AND_EXECUTION_PLAN.md` covering:
  - Newly identified architectural bugs: single `TileCell` per `(x,y)` cannot represent `z=0` under `z=1` bridges; single shared `flow_dist` cannot simultaneously point to Hunter, Trapper, Lurker, and Companion-revive goals; **no Dash button exists in Dungeon controls** despite Stalker `HUNT` (10t) being faster than walk (12t); `step_speed=21` from `255` arrives on tick 13, not tick 12; `ks_buf[256]` at `44.1 kHz` bottoms out at ~172 Hz (F3); `svf_process()` `f_q12` depends on sample rate; `TileCell.flags` has all 8 bits used; missing `RoomInstance` arrays for Stalkers/mobs/loot/traps/props; missing `Actor` fields; 4-digit PIN brute-force risk; multiplayer edge cases.
  - All 40 concrete owner decisions needed (zero assumptions).
  - Full art production workflow options, audio composition/review workflow, multi-agent repo management, and Phase 0 → Phase 6 execution plan.
- Kept all files inside the Git repository (nothing written to the Antigravity brain directory).

### Commands Executed
1. `git status && git log -n 5 --oneline` (cwd: `/home/antigravity/zaid-asim/Stormofkings`)
   - Exit code: `0`
   - Clean working tree on `main` at commit `d6cdda2`.
2. `which gcc clang cc make cmake emcc sdl2-config python3 node 2>&1 || true; gcc --version | head -n 1; pkg-config --modversion sdl2 2>&1 || true`
   - Exit code: `0`
   - `gcc 13.3.0`, `clang`, `make`, `cmake`, `python3`, `node` installed; `sdl2` (`libsdl2-dev`) and `emcc` not found.

### Files Created / Modified
- Created `docs/PHASE0_OPEN_QUESTIONS_AND_EXECUTION_PLAN.md` — Complete bug/gap inventory, 40-item owner decision checklist, art/audio production workflows, and Phase 0–6 execution plan.
- Appended `logs/action_log.md` — This Turn 4 entry.
- Appended `logs/chat_transcript.md` — Verbatim Turn 4 prompt and response.

### Git Sync
- Previous commit: `d6cdda2`.
- Staged, committed, and pushed to `origin/main` immediately after updating logs.

---

## Session 001 — Turns 5–11 Checkpoint — 2026-12-29T18:17:10Z (Emergency GitHub Sync Before Usage Exhaustion)

### Completed & Verified Modules Ready for Integration
1. **Docs & Constitution (v1.1 + Rules 11–16):**
   - `AGENTS.md` & `docs/05_AI_RULES_AND_GUARDRAILS.md` (byte-for-byte identical)
   - `docs/PHASE0_LOCKED_DECISIONS.md`
   - `docs/06_VISUAL_CRAFTSMANSHIP.md`
   - Patched `docs/01_GDD.md`, `docs/02_ENGINE_SPEC.md`, `docs/03_SYNTH_SPEC.md`, `docs/04_ART_AND_ANIM.md`
2. **Scaffold & Build/Preview Pipeline:**
   - `.gitignore`, `.nojekyll`, root `index.html` (`Zaid Asim` launcher), `builds/v1/index.html`, `Makefile`
   - `src/hal/hal.h`, `src/hal/hal_wasm.c`, `src/hal/hal_pc_sdl.c`
   - `src/core/arena.{h,c}`, `src/core/engine_types.h` (`TileCell=4B`, `Actor=48B`, `PlayerCustomization=8B`, `RoomInstance=744B`, `ARENA_TOTAL_TIER1_BYTES=350KB`)
   - `tests/test_runner.c`, `tools/export_previews.c`
   - Installed toolchain: `emscripten 3.1.6`, `libsdl2-dev 2.30.0`
3. **Subagent 1 — CoreUtil Engineer (`PASSED` strict C99, ASan/UBSan, forbidden-symbol grep):**
   - `src/core/mod_flowfield.{h,c}`
   - `src/persist/mod_persist.{h,c}` (`profile=324 B`, `room_delta=482 B`)
   - `src/input/mod_input.{h,c}`
4. **Subagent 2 — World Data Engineer (`PASSED` strict C99, ASan/UBSan, BFS reachability, forbidden-symbol grep):**
   - `tools/map_compiler.py`
   - `assets_src/maps/{village,dungeon_f1,temple,gym}.json`
   - `src/core/world_maps.{h,c}` (ROM cells = `29,440 B`, zero BSS)
   - `src/core/npc_data.{h,c}` (20 named + 12 ambient = 32 NPCs, 148 verified walkable waypoints)
5. **Subagent 3 — Pixel Art & Rpak Engineer (check status below — in progress or finishing)**
6. **Subagent 4 — DSP Audio Engineer (`PASSED` strict C99, ASan/UBSan, `nm` zero globals, forbidden-symbol grep):**
   - `src/audio/dsp_tables.h`, `src/audio/mod_audio.{h,c}` (`sizeof(AudioState)=14,284 B`, all 4 suites, 10 channels, all 5 DSP fixes)
7. **Subagent 5 — Software Renderer Engineer (`PASSED` strict C99, ASan/UBSan, forbidden-symbol grep):**
   - `src/gfx/render_sw_4bpp.{h,c}` (`sizeof(RendererSwState)=153,632 B`, cast wall/bridge shadows, 640B 5x7 font, zero-portrait dialogue, fog-of-war occlusion, 4-way split-screen, customization UI)
8. **Subagent 6 — Simulation Engineer (`PASSED` strict C99, ASan/UBSan, forbidden-symbol grep):**
   - `src/core/mod_sim.{h,c}` (`sizeof(EngineContext)=10,000 B`, full 60 Hz sim, STEP_MAX=240, double-tap dash, 3-hit combo, digging, Stalkers, mobs, companions, zero-penalty midnight)

### Pending Next Steps (When Next Session Starts)
1. **Recommended model:** **Helium Medium**
2. Check if Subagent 3 (`Pixel Art & Rpak Engineer`) finished `tools/gen_tier1_art.py`, `tools/rpak_packer.c`, `src/assets/mod_assets.{h,c}`, `src/assets/asset_ids.h`, and `builds/v1/assets_tier1.rpak`.
3. Verify `rsw_read_4bpp()` nibble packing matches `tools/rpak_packer.c` / `mod_assets.c` (high-nibble-first vs low-nibble-first).
4. Run `make audit && make test && make san && make previews && make wasm`.
5. Visually inspect `build/visual_audit/*.png` and `build/preview_*.ppm` before finalizing `builds/v1/`.
6. Commit & push `builds/v1/zaid_asim.{js,wasm,data}`, `assets_tier1.rpak`, and final audit report.

---

## Session 001 — Final `builds/v1/` Build, Visual Inspection & Push — 2026-12-29T18:19:56Z

### Subagent 3 Final Report (Pixel Art & `.rpak` Pipeline)
- `88` semantic assets, `2,807` hand-plotted frames (automated pixel-diff check PASSED: 0 duplicate consecutive frames across all 56 animated assets), `26` RGB565 palette banks (zero `#000000` outlines).
- Raw 4bpp payload `790,432 B` → RLE4 `215,789 B` (27.3%). Final `builds/v1/assets_tier1.rpak` = **`218,765 B` (`213.64 KB`)**.
- `sizeof(AssetLruSlot) = 8 B`, `sizeof(AssetManager) = 2,104 B`.
- Passed strict C99, ASan/UBSan, and forbidden-symbol audits.
- 4bpp packing: low nibble = even X, high nibble = odd X (aligned in `src/gfx/render_sw_4bpp.c` `rsw_read_4bpp`).

### Integration Fixes Applied
- `src/gfx/render_sw_4bpp.c`: Flipped `rsw_read_4bpp()` to low-nibble-first matching `rpak_packer.c`/`mod_assets.c`; aligned `rsw_build_custom_palette()` to use built-in RGB565 customization ramps.
- `Makefile`: Compiled all 10 `CORE_SRCS` strictly with `-std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow -O2` and `src/hal/hal_wasm.c` with `-std=gnu99` for Emscripten `EM_ASM_INT`.
- `src/hal/hal_wasm.c`: Replaced single-quoted JS literals inside `EM_ASM_INT` with double quotes to clear clang `-Winvalid-pp-token`.

### Verified Build & Test Results (Exit 0)
- `make audit`: **PASS: zero forbidden symbols**
- `make test`: **ALL UNIT TESTS PASSED**
- `make san` (ASan + UBSan): **ALL UNIT TESTS PASSED**
- `make previews`: Generated `preview_title.ppm`, `preview_customize.ppm`, `preview_village.ppm`, `preview_split4.ppm`, `preview_audio.wav`.
- `make wasm`: Built `builds/v1/` (`zaid_asim.wasm` 244 KB, `zaid_asim.js` 96 KB, `zaid_asim.data` 214 KB, `assets_tier1.rpak` 214 KB, `index.html` 9.1 KB — **784 KB total**).

### Verified `sizeof()` RAM Report
- `TileCell` = `4 B` (exact `== 4`)
- `Actor` = `48 B` (`<= 48`)
- `PlayerCustomization` = `8 B` (exact `== 8`)
- `RoomInstance` = `744 B` (`< 1,536`)
- `AudioCmd` = `8 B` (exact `== 8`)
- `AudioVisSync` = `8 B` (exact `== 8`)
- `RendererSwState` = `153,632 B` (`150.03 KB`)
- `audio_state_size()` = `14,284 B` (`13.95 KB`)
- `ARENA_TOTAL_TIER1_BYTES` = `358,400 B` (`350 KB` exact)

### Visual Inspection Findings (Honest Audit!)
- `audit_anim_strips_8x.png` & `audit_tileset_8x.png`: **PASS** — crisp hand-plotted 16×16 tiles, 16×24 hero walk cycles (S/N/E, locked anchor), white/gold crescent sword smear arcs, pickaxe swings, and all 3 unmistakable Stalkers (Hunter/Trapper/Lurker).
- `preview_village.png`, `preview_split4.png`, `preview_customize.png`: Renderer currently fell back to built-in geometric character sprites/tiles (instead of drawing the loaded `.rpak` frames from `assets_tier1.rpak`). **Top Priority for `builds/v2/`:** Wire `render_sw_4bpp.c` directly to the real `.rpak` frames (`ASSET_BODY_STD`, `ASSET_HAIR_*`, `ASSET_CLOAK_*`, `ASSET_SWORD_*`, `ASSET_PICK_*`, `ASSET_STALKER_*`, `ASSET_TILE_*`) + check `rpak_data` loading, and remove fallback box characters once verified!

---

## Session 002 — 2026-12-30T05:24:31Z–05:29:45Z (`builds/v2/` Real `.rpak` Art + Mobile & Gamepad Controls)

### High-Level Rationale
- Kept full engineering/thinking quality with zero shortcuts, logging everything verbatim and pushing to `origin/main` so any future AI/session can resume seamlessly.
- Wired `src/gfx/render_sw_4bpp.c` directly to `assets_tier1.rpak` (all tiles, tall props, modular character layers, Stalkers, mobs, loot, hearts, and 3× live Customize preview) while keeping standalone fallbacks intact.
- Created `builds/v2/index.html` with full mobile touch controls (persistent `Touch: Auto/On/Off`, slide-to-steer `pointerId` D-Pad, dedicated `DASH` button triggering double-tap dash, multi-touch `A/B/START/SEL`, haptics, `100dvh` + notch safe-area insets, portrait/landscape, Fullscreen, loader overlay) + 4-player Web Gamepad API + P1–P4 keyboard aliases.
- Updated root `index.html` (`v2` newest first, `v1` archived) and parameterized `Makefile` (`BUILD_VER ?= v2`).

### Commands Executed
1. `git status && git log -n 5 --oneline` — exit 0, clean at `5d5ca74`.
2. Subagent B: inline JS `node --check` on `builds/v2/index.html` — exit 0.
3. Subagent A: strict ISO C99 compile of `src/gfx/render_sw_4bpp.c` (both normal and `-DRELIC_RSW_STANDALONE`) — exit 0, 0 warnings.
4. `make audit && make test && make san && make previews && make wasm && ls -lh builds/v2/` — exit 0:
   - `PASS: zero forbidden symbols`
   - `ALL UNIT TESTS PASSED` (both standard and ASan/UBSan)
   - `builds/v2/`: `808 KB` total (`assets_tier1.rpak` 214 KB, `zaid_asim.data` 214 KB, `zaid_asim.js` 96 KB, `zaid_asim.wasm` 250 KB, `index.html` 27 KB).
5. Converted `build/preview_*.ppm` to 3× PNGs and inspected all 4 with `view_file`.

### Visual Audit Findings (`builds/v2/`)
- **PASS:** Real `.rpak` art renders crisply everywhere — Customize 3× hero preview, Village Plaza villagers/pillars/torches/signpost/flowers/HUD, and 4-way split-screen (Village, Dungeon F1 w/ fog-of-war, Temple, Gym) with zero bleed and shared central clock.
- **Polish Backlog for `builds/v3/`:**
  1. Blend ground tile directly beneath Village Plaza torches & signposts with neighboring cobblestone instead of fallback dark/grass square.
  2. Use `.rpak` torch sprite on the Title Screen background.
  3. Slightly soften cobblestone grout contrast for even cleaner `160×120` 4-way split-screen readability on mobile.

### Files Created / Modified
- Modified `src/gfx/render_sw_4bpp.c`
- Created `builds/v2/index.html`, `builds/v2/assets_tier1.rpak`, `builds/v2/zaid_asim.{js,wasm,data}`
- Modified `index.html`, `Makefile`
- Created `logs/sessions/session_002_v2_mobile_and_rpak.md`
- Updated `logs/INDEX.md`, `logs/action_log.md`

---

## Session 002 — Turn 2 — 2026-12-30T05:33:32Z–05:36:30Z (GitHub Pages Fix, Repo Decoration & Mobile Controls Hardening)

### Commands Executed
- `gh api repos/zaid-asim/Stormofkings/pages` → `404 Not Found` (root cause).
- `gh api -X POST repos/zaid-asim/Stormofkings/pages` (`branch: main`, `path: /`) → enabled with `https_enforced: true`, verified `status: "built"`.
- `gh repo edit zaid-asim/Stormofkings` → set description, homepage URL, and 8 topics.
- Subagent 1 (`Repo README & Media Engineer`): generated `docs/media/{title,customize,village,split4,anim_strips,tileset}.png` and `README.md` (`323,290 B` total).
- Subagent 2 (`Mobile Controls & Pages Auditor`): verified relative paths, `.nojekyll`, `node --check`, and flagged 4 mobile edge cases.
- Patched all 4 edge cases in `builds/v2/index.html`; re-verified `node --check` exit `0`.

### Files Created / Modified
- Created `README.md`, `docs/media/{title,customize,village,split4,anim_strips,tileset}.png`
- Modified `builds/v2/index.html`
- Updated `logs/sessions/session_002_v2_mobile_and_rpak.md`, `logs/action_log.md`

---

## Session 002 — Turn 3 — 2026-12-30T05:41:57Z–05:49:40Z (`builds/v3/` Combat Fix, Shake Fix, Mining Quarry, Dialogues & Bright Visuals)

### Subagents Run (Rule 11)
- `Combat & Shake Fix Engineer`: `src/core/mod_sim.c`, `src/audio/mod_audio.c` (exit 0, zero warnings, zero forbidden symbols)
- `Dungeon & Dialogue Designer`: `assets_src/maps/dungeon_f1.json`, `src/core/world_maps.c`, `src/core/npc_data.c` (`587` diggable tiles, `2` open / `10` sealed chests, `148` verified waypoints, all `32` dialogues rewritten)
- `Visual Polish & Shake Fix Engineer`: `src/gfx/render_sw_4bpp.c` (removed `impact_flash` shake, vivid Day/Dungeon palettes, soft cobblestone, neighbor base tiles, real title torches, word-wrapped dialogue box)

### Verification Gates
- `make audit && make test && make san && make previews && make wasm` → **exit 0**
- `builds/v3/`: `812 KB` total (`assets_tier1.rpak` 214 KB, `zaid_asim.data` 214 KB, `zaid_asim.js` 96 KB, `zaid_asim.wasm` 255 KB, `index.html` 27 KB)
- `docs/media/{title,customize,village,split4}.png` refreshed to `v3` and visually inspected.

### Files Created / Modified
- `src/core/mod_sim.c`, `src/audio/mod_audio.c`, `src/gfx/render_sw_4bpp.c`
- `assets_src/maps/dungeon_f1.json`, `src/core/world_maps.c`, `src/core/npc_data.c`
- `builds/v3/*`, `index.html`, `Makefile`, `docs/media/{title,customize,village,split4}.png`
- `logs/sessions/session_002_v2_mobile_and_rpak.md`, `logs/action_log.md`

---

## Session 003 — 2026-12-30T06:51:29Z–07:03:20Z (`builds/v4/`: 15-Pack Audit & OKLab Native C99 4bpp Ingestion)

### High-Level Rationale
- Pulled `origin/main` (`805cf2a`) with 15 uploaded packs (43.24 MB, 18,994 files).
- Saved `docs/07_ASSET_AND_AUDIO_INGESTION.md`, added Rule 17 to `AGENTS.md` (mirrored to `docs/05_AI_RULES_AND_GUARDRAILS.md`), and updated `.gitignore`.
- Audited all 15 packs via 2 parallel subagents → `docs/ASSETS_LICENSES.md` and `docs/INGESTION_PLAN.md` (strictly rejected all `Isometric/` folders).
- Built `tools/ingest_packs.py` (pure Python 3 + PIL, exact OKLab perceptual quantization, RGB565 matching, binary alpha, foot-anchor snapping) and transcoded 19 high-impact real hand-drawn assets into `builds/v4/assets_tier1.rpak` (`212.07 KB`, 27.1% RLE4 ratio).
- Fixed `tools/export_previews.c` & `src/hal/hal_pc_sdl.c` hardcoded `.rpak` path from `builds/v1/` → `builds/v4/`.

### Verification Gates (All Exit 0)
- `make audit`: **PASS: zero forbidden symbols**
- `make test` & `make san` (ASan/UBSan): **ALL UNIT TESTS PASSED**
- `make previews` & `make wasm` (`BUILD_VER=v4`): **`builds/v4/` built (`812 KB` total)**
- Visually inspected `build/ingestion_audit/original_vs_c99_4bpp_8x.png` and all refreshed `docs/media/*.png` `v4` screenshots (transparent signpost, real braziers, real stone pillars, real dungeon stone/bricks, real CraftPix Slimes & Vampires!).

### Files Created / Modified
- `docs/07_ASSET_AND_AUDIO_INGESTION.md`, `docs/ASSETS_LICENSES.md`, `docs/INGESTION_PLAN.md`
- `AGENTS.md`, `docs/05_AI_RULES_AND_GUARDRAILS.md`, `.gitignore`, `Makefile`, `index.html`
- `tools/ingest_packs.py`, `tools/export_previews.c`, `src/hal/hal_pc_sdl.c`
- `assets_src/tier1_16px/*` (19 ingested slots), `builds/v4/*`, `docs/media/{title,customize,village,split4}.png`
- `logs/INDEX.md`, `logs/action_log.md`, `logs/sessions/session_003_v4_pack_ingestion.md`

---

## Session 004 — 2026-12-30T10:47Z (`builds/v5/` Pre-Lock Audit, Exact-Color Pipeline, Camera/Walk & Browser Audio Fixes)

### High-Level Rationale
- Integrated 4 parallel subagent workstreams while honoring the `STOP & SHOW FIRST` gate (Hero/Villager sprites not locked yet).
- Audited all 14 visual packs → `build/ingestion_audit/v5_character_and_house_candidates.png` (70 candidates, exact original PNG colors, gitignored) and `docs/MISSING_ASSETS.md`.
- Expanded `.rpak` palette banks `32 → 128` (`4,096 B`) and added `--exact-palettes` / `--dry-run` exact 1:1 RGB565 preservation to `tools/ingest_packs.py`.
- Fixed hardcoded `.rpak` paths via `-DRPAK_DEFAULT_PATH` in `Makefile`, `tools/export_previews.c`, and `src/hal/hal_pc_sdl.c`.
- Fixed Bug 1 (camera world-pos divergence / jitter) & Bug 2 (`sim_update_player()` never incrementing `anim_phase` during movement!) + added 2 regression tests in `tests/test_runner.c`.
- Fixed browser audio unlock, live status badge, `2048`-sample buffer, sample-rate sync (`_wasm_audio_init` exported in `Makefile`), and 60 Hz frame-pacing deadband in `builds/v5/index.html`, `src/hal/hal_wasm.c`, and `src/audio/mod_audio.c`.
- Created `logs/HANDOFF_STATE.md` for seamless multi-agent continuation.

### Verification Gates (All Exit 0)
- `make audit`: **PASS: zero forbidden symbols**
- `make test` & `make san` (ASan/UBSan): **ALL UNIT TESTS PASSED**
- `build/audio_audit/*.wav`: 0 clipped samples on all 3 dev WAVs.

### Files Created / Modified
- `Makefile`, `src/assets/mod_assets.{h,c}`, `tools/rpak_packer.c`, `tools/ingest_packs.py`
- `tools/export_previews.c`, `src/hal/hal_pc_sdl.c`, `src/hal/hal_wasm.c`, `src/audio/mod_audio.c`
- `src/core/mod_sim.c`, `src/gfx/render_sw_4bpp.c`, `tests/test_runner.c`
- `builds/v5/index.html`, `builds/v5/assets_tier1.rpak` (starting copy pending user sprite pick)
- `docs/MISSING_ASSETS.md`, `logs/HANDOFF_STATE.md`, `logs/INDEX.md`, `logs/action_log.md`, `logs/sessions/session_004_v5_audit_and_fixes.md`

---

## Session 005 — 2026-12-30T11:09Z (RAM/Storage/Controls Audit, Audio Silence Fix, Z-Axis Fix, Mob AI, 116 Dialogues, Renderer Fixes)

### High-Level Rationale
- Ran 6 parallel subagents (strict non-overlapping file ownership, Rule 11) to diagnose and fix every reported runtime/visual/audio/Z-axis/AI issue on **Medium** tier before pausing for the **High**-tier village & dungeon redesign.
- Fixes: `mod_audio.c` (`music_fade_target_q16` never restored!), `mod_sim.c` (bidirectional stairs, river bridge Z-axis, Mob AI & calm `anim_phase` cadence), `npc_data.c` (116 rich ASCII lines across 32 villagers, 8.29 KB ROM), `render_sw_4bpp.c` (removed vivid distortion, `fpal` priority, transparent title braziers, hair eye-overlap fix, split-HUD clock moved, `TILE_FLOWER` underlay), `tests/test_runner.c` (`test_mob_ai_and_anim_cadence`).
- Audited RAM/storage bloat (16 MB WASM heap, 183 KB double-counted arenas, 212 KB duplicate `.data`/`.rpak`, 300 KB `g_rgba_fb`, 26.3 KB duplicate `.rpak` frames) and modular controls (`BTN_DASH` + table-driven `KeyBind` + `SDL_GameController` plan).

### Files Modified
- `src/audio/mod_audio.c`, `src/core/mod_sim.c`, `src/core/npc_data.c`, `src/gfx/render_sw_4bpp.c`, `tests/test_runner.c`, `logs/HANDOFF_STATE.md`, `logs/action_log.md`

---

## Session 005 — 2026-12-30T11:36Z (`builds/v6/` Published — `484 KB` Total, `2 MB` WASM Heap, `119.50 KB` `.rpak`)

### Summary
- Merged remote `4f045c2` + local `04c3729` cleanly (`0d8b54f`), ran 4 parallel High-tier subagents, fixed hair alignment (`eff_hay` `body_tall +2`, idle lift `sub_f 4,5`), grounded market awning with wood posts, offset Customize preview to open facing South (`DIR_SOUTH`), cut WASM `TOTAL_STACK=262144` / `INITIAL_MEMORY=2097152` (`2 MB`), updated `docs/media/*.png` and root `index.html`, verified `make audit && make test && make san && make previews && make wasm BUILD_VER=v6`.
- Key numbers: `builds/v6/` = **`484 KB`** (vs `812 KB` `v4` / `820 KB` `v5`), `assets_tier1.rpak` = **`119.50 KB`** (`2,807 -> 1,089` unique blobs, `-115.33 KB`), Tier 1 block = **`358,400 B` exact**, `g_rgba_fb` `-300 KB` BSS, `zaid_asim.data` `-212 KB` disk/RAM.

---

## Session 006 — 2026-12-30T12:00Z (`builds/v7/` Critical Bugfix Patch + `DESIGN_PIVOT_V7.md`)

### Root Causes Fixed
- **`render_sw_4bpp.c`:** Disappearing actors smoking gun (`RENDER_SW_MAX_DRAW_ITEMS = 96` starved by static trees/pillars in Pass 1!) → `768` `DrawItem`s in `FrameScratchArena` + reserved dynamic slots + clamped negative-Y `sort_key`; Bridge moved from Pass 3 into sorted Pass 2 with crisp wooden rails, slats, nails, posts, pilings, waterline foam & shadow; `rsw_draw_tall_prop_rpak()` now uses exact `(fax, fay)` anchor (fixes 2-px upward shift on trees & pillars).
- **`mod_sim.c`:** All `ACTOR_NPC` villagers pass-through; party/recruit system removed; `BridgeSpan` always promotes `elevation_z` to `upper_z=1` on entry & crossing; rebalanced dungeon contact damage (mobs `1`, Bone Guard/Boss `2`, Stalker `4`, 4-dir fallback knockback, 75t i-frames); snappier `14`-tick Dash cooldown & never stalls against walls.
- **`tests/test_runner.c`:** Updated `test_btn_dash()` cooldown assertion (`24U -> 14U`).
- **Roadmap saved:** [`logs/DESIGN_PIVOT_V7.md`](DESIGN_PIVOT_V7.md) (enterable Home with Mirror+Bed, Community Center, full Blacksmith/Soup/Wizard menus, Dungeon NPC Miners, Dungeon Hideout Barrels, 8–12+ dialogue lines per villager, real re-sliced pack character sprites).

## 2026-12-30 — `builds/v8/` Release (Hero Remake, Home, Community Center, Shops, Fishing, Lava, Barrels & Miners)
- **Session:** Session 007 (`logs/sessions/session_007_v8_release.md`)
- **Files Modified/Added:** `src/core/engine_types.h`, `src/core/mod_sim.c`, `src/core/world_maps.c`, `src/gfx/render_sw_4bpp.c`, `tools/map_compiler.py`, `tools/remake_hero_v8.py`, `assets_src/maps/{home,community,village,dungeon_f1}.json`, `assets_src/palettes/master_palettes.json`, `assets_src/tier1_16px/body_{std,tall}.{idx,png}`, `builds/v8/*`, `docs/media/{title,customize,village,split4,v8_hero_anim_6x}.png`, `index.html`, `logs/INDEX.md`, `logs/sessions/session_007_v8_release.md`.
- **Commands & Exit Codes:**
  - `make audit` → exit 0 (`PASS: zero forbidden symbols`)
  - `./build/rpak_packer --manifest ... --out-rpak builds/v8/assets_tier1.rpak ...` → exit 0 (`129.62 KB`, 88 assets, 2807 frames, 70 palettes)
  - `make test && make san` → exit 0 (`ALL UNIT TESTS PASSED`)
  - `make previews BUILD_VER=v8 && make wasm BUILD_VER=v8` → exit 0 (`builds/v8/` = `536 KB`)
- **Rationale:** Completed the full v8 feature, visual, and activity pass requested by the user: replaced Link-green hero with expressive storm-navy/cobalt v8 hero, added enterable Home & Community Center, removed stray road mirrors, added Traveling Merchant Wagon, full shop menus (Smith/Soup/Arcane/Wagon), River Fishing mini-game, animated Dungeon Lava, 8 Hideout Barrels (`AFLAG_HIDDEN`), and 3 independent non-combat NPC Miners (`ACTOR_MINER`).

## 2026-12-30 — `builds/v9/` Release (Barrel Menu, Barns & Roaming Animals, 5 Gym Bosses + Timer, Bridge/Tree/Water Fixes, Active NPCs & Universal Controls)
- **Session:** Session 008 (`logs/sessions/session_008_v9_release.md`)
- **Files Modified/Added:** `src/core/engine_types.h`, `src/core/mod_sim.c`, `src/core/world_maps.c`, `src/gfx/render_sw_4bpp.c`, `tools/map_compiler.py`, `assets_src/maps/village.json`, `builds/v9/*`, `docs/media/{title,customize,village,split4}.png`, `index.html`, `logs/INDEX.md`, `logs/sessions/session_008_v9_release.md`.
- **Commands & Exit Codes:**
  - `python3 tools/map_compiler.py` → exit 0 (`148/148` NPC waypoints walkable)
  - `make audit && make test && make san` → exit 0 (`PASS: zero forbidden symbols`, `ALL UNIT TESTS PASSED`)
  - `make previews BUILD_VER=v9 && make wasm BUILD_VER=v9` → exit 0 (`builds/v9/` = `592 KB`)
- **Rationale:** Shipped `builds/v9/` fixing the Hero cobalt palette overwrite, preserving all 3 Vampires & monsters, adding the animated `APP_MODE_BARREL` hideout menu (paused world clock + global 30 s `+1 Heart` cooldown + Tonic 15G), 2 red-timber Village Barns & 12 peaceful native C99 farm animals (no animal shop), 5 unique animated Gym Bosses + stopwatch/score, bridge N/S fix, water reflections, tree path-underlay fix, working signboards, Hearty Grain Stew buff, active NPC errand strolling, and universal controls + mobile landscape fullscreen lock.

## 2026-12-30 — `builds/v10/` Release (All Animals & Tree Shadows Removed, Relic Shrine, Quests & Named Blacksmith)
- **Session:** Session 009 (`logs/sessions/session_009_v10_release.md`)
- **Files Modified/Added:** `src/core/engine_types.h`, `src/core/mod_sim.c`, `src/gfx/render_sw_4bpp.c`, `builds/v10/*`, `docs/media/{title,customize,village,split4}.png`, `index.html`, `logs/INDEX.md`, `logs/sessions/session_009_v10_release.md`.
- **Commands & Exit Codes:** `make audit && make test && make san && make previews BUILD_VER=v10 && make wasm BUILD_VER=v10` → exit 0 (`builds/v10/` = `580 KB`).
- **Rationale:** Immediately removed all animals/horse riding and all tree shadows per user instructions, and shipped Relic Shrine turn-in (`3 Relics → +1 Max Heart + 100G`), Signboard Quests, and named Blacksmith gear with live prices.

## 2026-12-30 — `builds/v11/` Release (Full-Visibility Dungeons, Gym Reception + Dual Boss/PvP Arenas, 4-Player Home Beds & Stash Chests)
- **Session:** Session 010 (`logs/sessions/session_010_v11_release.md`)
- **Files Modified/Added:** `assets_src/maps/{gym,home}.json`, `src/core/world_maps.c`, `src/core/mod_sim.c`, `src/gfx/render_sw_4bpp.c`, `builds/v11/*`, `docs/media/{title,customize,village,split4}.png`, `index.html`, `logs/INDEX.md`, `logs/sessions/session_010_v11_release.md`.
- **Commands & Exit Codes:** `python3 tools/map_compiler.py && make audit && make test && make san && make previews BUILD_VER=v11 && make wasm BUILD_VER=v11` → exit 0 (`builds/v11/` = `588 KB`).
- **Rationale:** Removed dungeon eye-of-sight tunnel vision for balanced full-room visibility, redesigned `ROOM_ID_GYM` into a Reception Lobby with Left Boss Arena booking and Right Split-Screen PvP sparring, and upgraded `ROOM_ID_HOME` to 4 personal Beds + 4 private Stash Chests.

---

## Session 011 — 2026-12-30T16:08Z (`builds/v12/` `v1.0` Final Release — Direct Single-Agent Execution)

- Added pure C99 `src/net/mod_net.{h,c}` (CRC16-CCITT, 4P split-screen mux, anti-replay, rate limit, anti-teleport), standalone `src/server/server_main.c` (`104,448 B <= 128 KB`, verified 36,000 ticks / full day rollover), and `tools/net_relay.js`.
- Added `ROOM_ID_RESTAURANT` (`assets_src/maps/restaurant.json`), `APP_MODE_TRADE` (5 daily export-import goods), `APP_MODE_MINIGAME` (Anvil Rhythm + Tavern Dice), `APP_MODE_LOADING` & `APP_MODE_CUTSCENE` (Dawn Arrival), portable `tonic_count`, Best-of-3 `pvp_wins[4]`, saturating gem helper, and WebGL2 HDR-Bloom/Upscaler in `builds/v12/index.html`.
- Honored all locked rules: single static dungeon (no floors), **zero wanted system**, zero animals, zero tree shadows, zero party system, full-visibility dungeons, zero subagents.
- All gates exit 0: `make audit`, `make test`, `make san`, `make server` (`36,000` ticks), `make pc` (`316 KB`), `make previews`, `make wasm` (`600 KB`), `node --check`.

---

## Session 012 — 2026-12-30T16:42Z (`builds/v13/` Release — From-Scratch Village, Full Core Loop, Minigames, Loopback & Porting Kit)

- Rebuilt `assets_src/maps/village.json` from scratch (148/148 NPC waypoints walkable), added 5 visible Village Restoration Projects, Home Upgrades (Bed/Rug/Wall/Lantern), Trophy Museum, Hub Menus, multi-tap Fishing (`5/7/10/13` taps), Spin-a-Wheel (`1–8`), and Sky-Skiff Space Shooter arcade cabinet.
- Hardened `tools/net_relay.js` & passed `node tests/test_net_loopback.js` (**71 assertions**). Added `ports/platforms_matrix.h` (12 targets), `ports/jiogames/manifest.webapp`, `ports/README.md`, and `docs/PLATFORM_PORTING_AND_PUBLISH_GUIDE.md`.
- All gates exit 0: `make audit`, `make test`, `make san`, `make server` (`36,000` ticks, `104,448 B`), `make pc`, `make previews`, `make wasm` (`builds/v13/` = `716 KB`, `2 MB` heap). Visually inspected `v13_village.png` & `v13_split4.png`.
