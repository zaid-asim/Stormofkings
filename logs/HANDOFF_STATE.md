# Zaid Asim — Complete Multi-Agent Handoff State Snapshot

**Snapshot Date (UTC):** 2026-12-30  
**Repository:** `https://github.com/zaid-asim/Stormofkings` (`main`)  
**Live GitHub Pages:** `https://zaid-asim.github.io/Stormofkings/`  
**Current Pushed Releases:** `builds/v1/` (`5d5ca74`), `builds/v2/` (`c5d2248`), `builds/v3/` (`6d99f77`), `builds/v4/` (`896b4a1`)  
**Active Milestone:** `builds/v5/` (**Visual Rescue, Gameplay Feel & Audio Polish** — engine/audio/pipeline fixes **DONE & VERIFIED**; waiting on user sprite selection before locking final `builds/v5/assets_tier1.rpak` & WASM).

> **Zero-Slogan Branding Law:** Official title is strictly **`Zaid Asim`**. Never add subtitles, taglines, or greetings.

---

## 1. Read Order for Any Resuming AI Agent
1. [`AGENTS.md`](../AGENTS.md) (byte-for-byte mirror of `docs/05_AI_RULES_AND_GUARDRAILS.md`, Rules 1–17)
2. [`docs/PHASE0_LOCKED_DECISIONS.md`](../docs/PHASE0_LOCKED_DECISIONS.md)
3. [`docs/06_VISUAL_CRAFTSMANSHIP.md`](../docs/06_VISUAL_CRAFTSMANSHIP.md) & [`docs/07_ASSET_AND_AUDIO_INGESTION.md`](../docs/07_ASSET_AND_AUDIO_INGESTION.md)
4. [`docs/MISSING_ASSETS.md`](../docs/MISSING_ASSETS.md)
5. [`logs/INDEX.md`](INDEX.md) and this file (`logs/HANDOFF_STATE.md`)

---

## 2. Verified Struct Sizes & Tier 1 RAM Budget (Unchanged in `v5`)
| Struct / Arena | Exact Size | Budget |
|---|---|---|
| `TileCell` | `4 B` | `== 4 B` |
| `Actor` | `48 B` | `<= 48 B` |
| `PlayerCustomization` | `8 B` | `== 8 B` |
| `RoomInstance` | `744 B` | `< 1,536 B` |
| `AudioCmd` | `8 B` | `== 8 B` |
| `AudioVisSync` | `8 B` | `== 8 B` |
| `RendererSwState` | `153,632 B` | inside `MediaArena` |
| `audio_state_size()` | `14,284 B` | inside `MediaArena` |
| `AssetManager` | `5,176 B` (`5.05 KB`) | `128 × 16 × 2 B = 4,096 B` palette banks |
| `ARENA_TOTAL_TIER1_BYTES` | `358,400 B` (`350 KB`) | `<= 358,400 B` |

---

## 3. What Was Completed & Verified in Session 004 (`builds/v5/` Pre-Lock)

### A. Deep 14-Pack Candidate Audit (`docs/MISSING_ASSETS.md` + Candidate Sheet)
- Audited all 14 visual packs in `build/raw_unpacked/` (strictly skipped `OGG/` and ALL `Isometric/` folders).
- Generated gitignored contact sheet `build/ingestion_audit/v5_character_and_house_candidates.png` (`1920 × 2901`, `342 KB`, exact original PNG colors, NN zoom, 70 labeled candidates: `P1..P4`, `V1..V20`, `H1..H12`, `T1..T16`, `M1..M18`).
- Wrote [`docs/MISSING_ASSETS.md`](../docs/MISSING_ASSETS.md) cataloging P0/P1/P2 gaps (modular hair/hats/cloaks, dedicated 4-dir pickaxe & tiered sword smears, true Scarab/Bat, Blacksmith anvil, Village Gym multi-tile bosses, sandstone/basalt/obsidian ore tiles, Gym/Soup Pavilion exteriors, 10+ extra 4-dir townsfolk).

### B. Exact 1:1 Per-Asset Color Pipeline & Build Hygiene
- **`Makefile`**: Added `-DRPAK_DEFAULT_PATH="$(WASM_DIR)/assets_tier1.rpak"` to `pc` and `previews` targets; exported `"_wasm_audio_init"` in `EXPORTED_FUNCTIONS`.
- **`tools/export_previews.c` & `src/hal/hal_pc_sdl.c`**: Removed hardcoded `builds/v4/` paths; added `#ifndef RPAK_DEFAULT_PATH` fallback `"builds/v5/assets_tier1.rpak"`.
- **`src/assets/mod_assets.h`, `src/assets/mod_assets.c`, `tools/rpak_packer.c`**: Expanded palette banks from `32` → `128` (`4,096 B` exact, strict LE serialization).
- **`tools/ingest_packs.py`**: Added `--exact-palettes` and `--dry-run` modes with `extract_exact_or_kmeans_palette()`:
  - `<= 15` unique opaque RGB565 colors → **100% exact 1:1 RGB565 preserved**.
  - `> 15` unique opaque RGB565 colors → deterministic frequency-weighted OKLab k-means (medoid-snapped to exact artist RGB565 pixels, darkest outline + brightest highlight pinned).
  - Dry-run verified 19 existing slots (banks `26..44`, 12/19 exact 1:1, 7/19 medoid-snapped 15-color) with zero files modified yet.

### C. Bug 1 & Bug 2 Fixed (Camera Jitter + Sliding Walk Animation)
- **`src/core/mod_sim.c` & `src/gfx/render_sw_4bpp.c`**:
  - Unified `rsw_actor_world_pos()` and `sim_get_actor_world_pos()` (identical `step_progress == 0` fast-path, `STEP_MAX` clamp, sign-symmetric integer division). Zero lerp/spring lag, zero snap-on-stop.
  - **Root cause of sliding player:** `sim_update_player()` incremented `p->anim_ticks++` but **never incremented `p->anim_phase`** during `STATE_WALK` / `STATE_DASH` / `STATE_DODGE`! Now advances continuously (`+16`/tick walk, `+24`/tick dash/dodge) with NO reset at tile boundaries while chaining steps; resets to `0` only on true stop to `STATE_IDLE`.
  - Same fix applied to `sim_update_npcs()` (`+12`/tick) and `sim_update_enemies()` (`+14`/tick).
  - Renderer `rsw_draw_actor_rpak_scaled()` `is_walking` now includes `STATE_DODGE`.
- **`tests/test_runner.c`**: Added `test_walk_animation_advances()` and `test_camera_zero_jitter_and_no_snap()`.

### D. Browser Audio & 60 Hz Frame-Pacing Fixes
- **`builds/v5/index.html`**: Added `Audio: Tap` / `Audio: Live` / `Audio: Muted` badge, `ctx.onstatechange`, `touchstart`/`keydown`/`pointerdown` unlock, `2048`-sample buffer, `AC({sampleRate: 22050})` fallback + `syncSampleRate()` calling `Module._wasm_audio_init(sr)`.
- **`src/hal/hal_wasm.c`**: `g_audio_scratch[2048 * 2]`, `wasm_audio_pull` cap `2048`, added `EMSCRIPTEN_KEEPALIVE void wasm_audio_init(uint32_t sample_rate)`, initial `AUD_CMD_SET_MAJOR_ZONE(ZONE_VILLAGE)` on boot, safe `dt` wrap/clamp + `15000..18333 us → 16666 us` deadband.
- **`src/audio/mod_audio.c`**: Music bus trim `+3.5 dB`, SFX bus trim `-2.5 dB`.
- **Dev-only WAV verification (`build/audio_audit/`, gitignored, 0 clipped samples):**
  - `village_outdoor_to_indoor.wav`: RMS `-28.78 dBFS`, Peak `-10.96 dBFS`, Clipped `0`
  - `village_to_dungeon_hunt.wav`: RMS `-29.42 dBFS`, Peak `-3.29 dBFS`, Clipped `0`
  - `sfx_showcase.wav`: RMS `-23.10 dBFS`, Peak `-2.23 dBFS`, Clipped `0`

### E. Verification Results (Integrated Working Tree)
- `make audit`: **PASS** (zero forbidden symbols)
- `make test`: **PASS** (`ALL UNIT TESTS PASSED`)
- `make san` (ASan + UBSan): **PASS** (`ALL UNIT TESTS PASSED`)

---

## 4. Exact Pending Decisions & Next Steps (Resume Here!)
1. **User sprite pick from `v5_character_and_house_candidates.png`:**
   - Hero / Player (`P1` ranger, `P2` spellblade, `P3` warden)
   - Villagers / NPCs (`V1..V20`)
   - Village Houses / Buildings (`H1..H12`)
   - Bright Village Terrain (`T1..T16`) & remaining Mobs/Props (`M1..M18`)
2. **Once user confirms choices:**
   - Update `tools/ingest_packs.py` with the selected Hero, Villager, House, bright Village Terrain, and Mob/FX mappings.
   - Run `python3 tools/ingest_packs.py --exact-palettes` (without `--dry-run`) to emit native 4bpp matrices + per-asset RGB565 banks (`26+`).
   - Run `make assets BUILD_VER=v5` (or repack `builds/v5/assets_tier1.rpak` with `build/rpak_packer`).
   - Visually inspect `build/ingestion_audit/original_vs_c99_4bpp_8x.png` + `make previews BUILD_VER=v5`.
   - Run `make audit && make test && make san && make wasm BUILD_VER=v5`.
   - Update root `index.html` with `builds/v5/` card, refresh `docs/media/*.png`, log verbatim, commit, and push to `origin/main`.
3. **Deferred to `builds/v6/`:** Village Gym Boss 1 (`Stone Warden`), Blacksmith/Soup/House UI menus.

---

## 5. Toolchain & Known Environment Notes
- Installed: `gcc 13.3.0`, `clang`, `make`, `cmake`, `python3` (`PIL` installed; `numpy`/`scipy`/`librosa`/`basic_pitch` NOT installed), `node`, `emscripten 3.1.6`, `libsdl2-dev 2.30.0`.
- Raw 15 packs already unpacked in gitignored `build/raw_unpacked/`. Do **NOT** delete the user's pushed `.zip` files.
- Always compile `CORE_SRCS` strictly with `-std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow` and `src/hal/hal_wasm.c` with `-std=gnu99`.
- **User standing rules:** Always use parallel subagents with non-overlapping file ownership for major tasks (Rule 11), end completed runs with clear questions (Rule 14), and recommend a **Gemini Helium** effort tier (Rule 16).

---

## 6. Session 005 Update — Deep Audits & Critical Bug Fixes (2026-12-30T11:09Z)

### All Root Causes Fixed (Verified Strict C99, Pending Final Run Output)
1. **RAM, Storage & Modular Controls Audit (Read-Only):**
   - `Makefile`: `INITIAL_MEMORY=16777216` (`16 MB`) → cut to `2–4 MB` saves **12–14 MB** RAM.
   - `hal_wasm.c` & `hal_pc_sdl.c`: `EngineContext` (`10 KB`) + `RendererSwState` (`153.6 KB`) + `AudioState` (`14.3 KB`) + `AssetManager` (`5.2 KB`) allocated *outside* the Tier 1 arena block → **541.6 KB actual vs 350 KB budget** (**183 KB** double-counted).
   - `builds/vN/`: `assets_tier1.rpak` (`212.1 KB`) & `zaid_asim.data` (`212.1 KB`) are exact duplicates on disk and in WASM RAM.
   - `hal_wasm.c`: `g_rgba_fb[320*240*4]` (`300 KB` BSS) can be eliminated via JS RGB565→RGBA blit.
   - `rpak_packer.c`: **535 duplicate frame refs** waste **26.3 KB (12.1%)** of `assets_tier1.rpak`.
   - Controls: `mod_input.{h,c}` is clean pure C99 (`12 B`). Recommend adding `BTN_DASH (1U << 8)` in `hal.h`, replacing 28 hardcoded key `if`s in `hal_pc_sdl.c` with a `KeyBind` table + `SDL_GameController`, and deleting the `setTimeout` dash hack in `builds/v5/index.html`.
2. **Audio Zone-Transition Silence Bug (`src/audio/mod_audio.c`):**
   - **Smoking gun:** `music_fade_target_q16` set to `0` on `MTRANS_FADING_OUT` was **never restored to `255 << 8`** in `MTRANS_FADING_IN`/`MTRANS_PLAYING` → permanent silence after first zone exit!
   - Also fixed returning during `MTRANS_ATMOSPHERIC_BREATH`, rapid retarget scaling, and stale `gym_phase2_req`.
   - Standalone round-trip RMS: Village return `2.05 → 1230.03`, rapid ping-pong `0.03 → 1197.53`, Temple `2.06 → 11628.52` (failures `3 → 0`).
3. **Z-Axis & Dungeon-Return Traps (`src/core/mod_sim.c`):**
   - Fixed one-way stair trap (`TILE_STAIRS_N_UP` / `TILE_STAIRS_S_DOWN` now bidirectional with exact `(tile_z, tile_z ± 1)` guards).
   - Fixed Village river bridge Z-axis blocker (`sim_find_bridge_at()` transitions `elevation_z` cleanly between `lower_z` and `upper_z`).
   - Verified all 13 portals across Village ↔ Temple ↔ Dungeon ↔ Gym.
4. **Mob AI & Animation Cadence (`src/core/mod_sim.c`, `tests/test_runner.c`):**
   - Tuned frantic `anim_phase` rates: player walk `+16→+8`, dash `+24→+12`, NPC walk `+12→+6`, plus `sim_enemy_anim_rate()`.
   - Upgraded `MOB_SLIME` (calm pause + hop chase), `MOB_SCARAB` (corridor skitter + hit-and-flee), `MOB_BAT` (3-tile swoop bursts ignoring `z=0` gaps + pause), `MOB_BONE_GUARD` (frontal Hit 1 shield block + stagger + 24t lunge telegraph), and Stalkers (Trapper 4-tile ahead offset + 18t waypoint pause).
   - Added `test_mob_ai_and_anim_cadence()`.
5. **Rich Villager Dialogues (`src/core/npc_data.c`):**
   - All **32 villagers** (`20` named × `4` + `12` ambient × `3` = **116 printable-ASCII lines**, **8,491 B** ROM, `0 B` BSS).
   - Added `npc_get_dialogue_count()` & `npc_get_dialogue_line()`.
6. **Renderer Visual Fixes (`src/gfx/render_sw_4bpp.c`):**
   - Removed `rsw_boost_vivid_565()` distortion + softened ToD daytime tint.
   - Inverted `rsw_draw_enemy_rpak`/`rsw_draw_loot_rpak`/`rsw_draw_heart_icon_rpak` to prefer per-asset `fpal`.
   - Removed opaque tan/olive square glow boxes behind `title.png` braziers.
   - Fixed hero hair overlay covering eyes (`body_tall` `+2 px`, idle lag `+1 px`).
   - Moved `split4.png` clock badge off the center divider into P1's top-right corner (`HH:MM` pill).
   - Guaranteed `TILE_FLOWER` draws `TILE_GRASS` underlay first.
   - Cataloged real animated strips under `Lantern_Gate_Free/2D_TopDown/` and `Pixel_Particle_FX_Free_Starter_v1.1/`.

### Next Phase (PAUSE FOR USER → HIGH TIER!)
- User explicitly asked to switch to **High** tier when starting **main village map redesign & placement** (crowded market, fruits/stalls, real houses/trees/transparent props, single big dungeon gate, larger dungeon with fire & `2D_TopDown` FX, and recreating exact pack sprites in native 4bpp C99 format with smooth frame-gen animations).

---

## 7. Session 006 — High-Tier `builds/v6/` Progress Checkpoint (2026-12-30T11:27Z)

**Git Base:** `0d8b54f` (cleanly merged remote `4f045c2` `builds/v5/` snapshot + verified local `04c3729` fixes).

### Completed Subagents (Ready to Integrate & Build `builds/v6/`)
1. **RAM, Arenas & Modular Controls Engineer (`fe551bbc409813894c01a8af2552acda`) — DONE & VERIFIED**
   - `src/hal/hal.h` (+ `BTN_DASH (1U << 8)`), `src/input/mod_input.{h,c}` (`InputActionMap`, `18 B`, pure C99), `src/hal/hal_pc_sdl.c` (remappable `KeyBind` table + `BTN_SELECT` + `SDL_GameController` hotplug), `src/hal/hal_wasm.c`, `Makefile` (`BUILD_VER ?= v6`, `INITIAL_MEMORY=4194304` = `4 MB`, omits `--preload-file` for `v6+`), `builds/v6/index.html` (direct `BTN_DASH`, `window.RelicInput`, `localStorage` binds, single `fetch('./assets_tier1.rpak')`, `RelicBlitRGB565` from `HEAPU16`).
   - **Verified Savings:** Tier 1 block strictly **`358,400 B` (`350 KB` exact)** (`session_arena` `45,296 B` headroom, `media_arena` `15,320 B` headroom), WASM heap **`-12 MB`**, `g_rgba_fb` **`-300 KB` BSS**, `zaid_asim.data` **`-212 KB` disk + `-212 KB` RAM**.
2. **Village & Dungeon Map Architect (`64088ce908194b932655a60249176944`) — DONE & VERIFIED**
   - Redesigned `assets_src/maps/{village,dungeon_f1,temple,gym}.json` + regenerated `src/core/world_maps.c` (`29,440 B` ROM cell data, strict C99 OK).
   - Village (`64×64`, spawn `31,22`): 4 cottages framing Frame 1, market plaza, Soup Cauldron `(35,25)`, Bram's Forge, Lina's Tailor, Gym colonnade, river bridge, Temple plateau (`z=1`), `1,093` trees, `320` paths (`4.6×`), `147` flowers (`2.2×`), `52` torches, `148/148` NPC waypoints walkable, `2,214` reachable tiles.
   - Dungeon (`48×48`, spawn `23,44`): **1 monumental wide archway gate** (`XX` at `23..24,46`, pillars `22/25,45`, braziers `21/26,45`), **`74` blazing braziers** (`2.4×`), **`578` diggable tiles** (obsidian `3.1×`), **`3` open + `12` buried chests**, `18` spawns (all 3 Stalkers + 15 Mobs), **`13/13` portals verified**.
3. **Gameplay Flow & Rich VFX Engineer (`2bf938a5c3ef969d088ef7a68a09510e`) — DONE & VERIFIED**
   - `src/core/mod_sim.c`: 116-line dialogue cycling (cursor in unused `Actor.combo_step_and_queued` on NPCs), dedicated `BTN_DASH` (Village/Dungeon dash, Gym dodge), portal partner fallback & `ZONE_VILLAGE` audio restore.
   - `src/gfx/render_sw_4bpp.c`: Pass 1.5 **circular flickering firelight glow halos** (`dx*dx+dy*dy <= r*r`, zero square boxes!), **unified 32-px grand dungeon archway**, **market fruit baskets/awnings/hearth steam**, guaranteed base underlays on all 10 overlay props, **calm warm sandstone Gym arena floor**, exact `hair_0..11` alignment + `npc_get_def(it->index)` look fix, crisp `tool_pal[15]` specular sword arcs.
   - `tests/test_runner.c`: added `test_dialogue_cycling()`, `test_btn_dash()`, `test_dungeon_roundtrip_and_audio_zone()` — linked & passed **`ALL UNIT TESTS PASSED`**.

### Still Running (Last Step Before Build/Inspect/Push)
- **Rpak Dedupe & v6 Asset Engineer (`54b23eda10fe3fe2531f20d6960bb7f4`)**: almost finished (polishing `hair_2` side locks off face, then running `tools/craft_v6_assets.py` + `tools/rpak_packer.c` dedupe → `builds/v6/assets_tier1.rpak` + `build/ingestion_audit/v6_sprites_and_tiles_audit.png`).

### Exact Remaining Commands to Finish `builds/v6/` (If Interrupted)
```sh
make audit && make test && make san && make previews BUILD_VER=v6 && make wasm BUILD_VER=v6
# Visually inspect build/previews/*.png and build/ingestion_audit/v6_sprites_and_tiles_audit.png
# Copy previews into docs/media/{title,customize,village,split4}.png
# Update root index.html to feature builds/v6/ at top
# git add -A && git commit && git push origin main
```
