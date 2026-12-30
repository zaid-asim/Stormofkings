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
