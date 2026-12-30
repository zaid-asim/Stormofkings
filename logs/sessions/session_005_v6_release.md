# Session 005 — `builds/v6/` Release (Village/Dungeon Redesign, Transparent 4bpp Assets, RAM/Controls Overhaul, Audio & Z-Axis Fixes)

**Date (UTC):** 2026-12-30  
**Merge Base:** `0d8b54f` (cleanly merged remote `4f045c2` `builds/v5/` + local `04c3729` fixes)  
**Published Artifact:** `builds/v6/` (**`484 KB` total** — down from `812 KB` in `v4` / `820 KB` in `v5`!)

## Major Changes Shipped in `builds/v6/`
1. **Rpak Frame-Dedupe & Transparent Native 4bpp Assets (`tools/rpak_packer.c`, `tools/craft_v6_assets.py`):**
   - Added cross-asset & intra-asset FNV-1a + `memcmp` frame-blob deduplication in `tools/rpak_packer.c` (zero runtime changes).
   - `builds/v6/assets_tier1.rpak`: **`122,368 B` (`119.50 KB`)** — down **45.8%** from `v5` (`225,683 B`)!
   - `2,807` frame refs → **`1,089` unique blobs** (`1,718` deduped, **saved `115.33 KB`**), `88` assets, **`70 / 128` exact-color palette banks**.
   - **Zero opaque backgrounds** on `tile_tree` (`24×32` *Minish Cap* emerald oak), `tile_pillar` (`16×24`), `tile_flower`, `tile_torch` (`brazier_strip.png`), `tile_soup_pot` (`cauldron_strip.png`), `tile_forge`, `tile_mirror`, `tile_signpost`, `tile_chest_*`, all mobs, stalkers (`Vampires1..3`), and bobbing loot.
   - Expressive `body_std`/`body_tall` (exact `-2 px` eye shift) + `hair_0..11` (programmatically verified **zero eye overlap** on all 12 styles) + bold `32×32` sword/pickaxe smear arcs.
2. **RAM, Arenas & WASM Bloat Eliminated (`hal_pc_sdl.c`, `hal_wasm.c`, `Makefile`, `builds/v6/index.html`):**
   - Fixed double-allocated Tier 1 arenas: all persistent subsystems (`EngineContext`, `RendererSwState`, `AssetManager`, `AudioState`, `lru_mem`) live inside the single **`358,400 B` (`350 KB` exact)** block (`session_arena` `45,296 B` headroom, `media_arena` `15,320 B` headroom).
   - Cut WASM `INITIAL_MEMORY`: **`16 MB → 2 MB`** (`TOTAL_STACK=262144`, `ALLOW_MEMORY_GROWTH=0`, **`-14 MB` RAM**).
   - Deleted `g_rgba_fb[320*240*4]` (**`-300 KB` BSS**) via direct JS `HEAPU16` RGB565→RGBA blit.
   - Removed duplicate `zaid_asim.data` (**`-212 KB` disk + `-212 KB` RAM**) via single `fetch('./assets_tier1.rpak')` into `_wasm_alloc_rpak()`.
3. **Modular Table-Driven Controls (`src/hal/hal.h`, `src/input/mod_input.{h,c}`, `src/hal/hal_pc_sdl.c`, `builds/v6/index.html`):**
   - Added `BTN_DASH (1U << 8)` and pure C99 `InputActionMap` (`18 B`).
   - Replaced 28 hardcoded key `if`s in `hal_pc_sdl.c` with a remappable `KeyBind` table + `BTN_SELECT` + `SDL_GameController` hotplug.
   - Removed brittle JS `setTimeout` touch-DASH hack; added `window.RelicInput` with `localStorage` overrides.
4. **Village & Dungeon Redesign (`assets_src/maps/*.json`, `src/core/world_maps.c`):**
   - **Village (`64×64`, spawn `31,22`):** Frame 1 showcases 4 terracotta cottages, sunlit market plaza, bubbling Soup Cauldron, fruit stall awning, glowing braziers, lush transparent `24×32` trees, golden footpaths (`4.6×`), flowers (`2.2×`), tall grass (`3.5×`), Forge, Tailor, Gym colonnade, river bridge, Temple plateau (`z=1`). `148/148` NPC waypoints walkable, `2,214` reachable tiles.
   - **Dungeon (`48×48`, spawn `23,44`):** **1 monumental centered archway gate** (`XX` flanked by pillars & twin braziers), **`74` blazing braziers** (`2.4×`), **`578` diggable tiles** (obsidian `3.1×`), **`3 open + 12 buried chests`**, `18` spawns (all 3 Stalkers + 15 Mobs), **`13/13` portals verified**.
5. **Gameplay Flow, Audio, Z-Axis, Mob AI & Renderer Polish:**
   - Fixed `music_fade_target_q16` silence bug after zone transitions (`mod_audio.c`).
   - Fixed bidirectional stairs & river bridge Z-axis (`mod_sim.c`).
   - Fixed frantic `anim_phase` rates & upgraded Slime, Scarab, Bat, Bone Guard & Stalker AI (`mod_sim.c`).
   - Expanded all 32 villagers to **116 rich printable-ASCII dialogue lines** (`8.29 KB` ROM) with cycling on talk (`npc_data.c`, `mod_sim.c`).
   - Added Pass 1.5 **circular flickering firelight glow halos**, **unified 32-px grand dungeon archway**, **grounded wooden market awning + fruit baskets + hearth steam**, guaranteed prop underlays, calm warm sandstone Gym arena floor, and fixed Customize preview to open facing South (`DIR_SOUTH`).
   - Fixed `eff_hay` in `render_sw_4bpp.c` (`body_tall` `+2 px`, idle lift ONLY on `sub_f 4, 5`, removed `sub_f 7..10` `-1 px` eye-drop bug).

## Verification Gates
- `make audit`: **PASS: zero forbidden symbols**
- `make test` & `make san` (ASan/UBSan): **ALL UNIT TESTS PASSED**
- `make previews BUILD_VER=v6` & `make wasm BUILD_VER=v6`: **exit 0 (`484 KB` total)**
- Visual inspection of `v6_sprites_and_tiles_audit.png`, `title.png`, `customize.png`, `village.png`, and `split4.png` completed.
