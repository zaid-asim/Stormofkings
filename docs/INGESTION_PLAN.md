# Project Relic (Storm of Kings) — Visual Asset Ingestion Plan

**Status:** v1.0 — Verified Audit of All 14 Unpacked Visual Packs  
**Source Staging Dir:** `build/raw_unpacked/` (read-only, gitignored; `OGG/` audio pack excluded from this plan)  
**Target Spec:** `docs/07_ASSET_AND_AUDIO_INGESTION.md` + `src/assets/asset_ids.h` (`RPAK_TIER1_ASSET_COUNT = 88`, `RPAK_TIER1_PALETTE_COUNT = 26`)  
**Zero-Raw-PNG Rule:** All selected assets MUST be transcoded by `tools/ingest_packs.py` into native C99 4bpp indexed pixel matrices (2 pixels/byte, low nibble = even X, high nibble = odd X) inside `assets_tier1.rpak` (target `< 450 KB`). Zero raw PNGs ship at runtime.

> **Audit Hygiene Note:** All file counts below exclude macOS metadata junk (`__MACOSX/` folders and `._*` resource fork files). Every PNG dimension was measured directly with Python `PIL.Image`.

---

## 1. Complete 14-Pack Inventory Summary

| # | Pack Folder (`build/raw_unpacked/`) | Files (excl. `__MACOSX`) | PNGs | Grid / Orientation (from `.tmx` & inspection) | Native Resolutions | Status |
|---|---|---:|---:|---|---|---|
| 1 | `Lantern_Gate_Free_v3.4` | 2,288 | 2,233 | `2D_TopDown/` = 16×16 orthogonal (2,192 PNGs); `Isometric/` = 32×16 isometric (39 PNGs) | 16×16, 32×32 (+ 64×64 portraits) | **APPROVED** (`2D_TopDown/` only) / **REJECTED** (`Isometric/`) |
| 2 | `Pixel_Particle_FX_Free_Starter_v1.1` | 13,658 | 12,388 | `2D_TopDown/` = orthogonal (6,191 PNGs); `Isometric/` = isometric (6,191 PNGs) | 16×16, 32×32, 64×64 | **APPROVED** (`2D_TopDown/` minus sci-fi/neon) / **REJECTED** (`Isometric/`) |
| 3 | `craftpix-net-141354-free-top-down-bushes-pixel-art` | 169 | 165 | 3/4 Top-Down orthogonal | 16×16, 32×32, 64×64 | **APPROVED** |
| 4 | `craftpix-net-208004-free-vampire-4-direction-pixel-character-sprite-pack` | 295 | 195 | 3/4 Top-Down orthogonal (`tilewidth=16`, 4-row sheets) | 64×64 cells (body bbox ~23×26 px) | **APPROVED** (Stalkers!) |
| 5 | `craftpix-net-255216-free-basic-pixel-art-ui-for-rpg` | 37 | 20 | 2D UI sheets (orthogonal) | Mixed sheets (96×304 to 624×480) | **APPROVED** (selective UI crop) |
| 6 | `craftpix-net-291971-free-top-down-animals-farm-pixel-art-sprites` | 128 | 49 | 3/4 Top-Down orthogonal (`tilewidth=16`) | 4-dir animal sheets (96×128, 192×256, 384×512) | **BONUS CATALOG** (future village ambience) |
| 7 | `craftpix-net-574220-free-path-and-road-top-down-pixel-tileset` | 27 | 17 | 3/4 Top-Down orthogonal (`tilewidth=16`) | 16×16 tiles inside 240×416, 240×480, 272×496 sheets | **APPROVED** |
| 8 | `craftpix-net-654184-main-characters-home-free-top-down-pixel-art-asset` | 35 | 22 | 3/4 Top-Down orthogonal (`tilewidth=16`) | 16×16 tiles inside exterior/interior/tree sheets | **APPROVED** |
| 9 | `craftpix-net-668008-free-bridges-top-down-pixel-art-asset-pack` | 22 | 15 | 3/4 Top-Down orthogonal (`tilewidth=16`) | 16×16 tiles inside `Bridges.png` (656×672) & `Water_animation*.png` (688×192) | **APPROVED** |
| 10 | `craftpix-net-692491-free-glassblowers-workshop-top-down-pixel-art-asset` | 73 | 46 | 3/4 Top-Down orthogonal (`tilewidth=16`) | 16×16 tiles/props (`Forge.png` 384×96, house/interior) | **APPROVED** (Blacksmith Forge & props) |
| 11 | `craftpix-net-741555-free-fantasy-restaurant-kitchen-top-down-pixel-art-tileset` | 115 | 60 | 3/4 Top-Down orthogonal (`tilewidth=16`) | 16×16 tiles/props (`pot.png` 384×32, `Cooker.png` 576×48, `Oven.png` 480×112) | **APPROVED** (Soup Pavilion & props) |
| 12 | `craftpix-net-788364-free-slime-mobs-pixel-art-top-down-sprite-pack` | 259 | 159 | 3/4 Top-Down orthogonal (`tilewidth=16`, 4-row sheets) | 64×64 cells (body bbox ~18×16 px) | **APPROVED** (`ASSET_MOB_SLIME`!) |
| 13 | `craftpix-net-994534-free-basic-pixel-art-fantasy-icons-16x16-for-ui` | 265 | 259 | 2D Icons (orthogonal) | 16×16 (135 PNGs) & 32×32 (120 PNGs) + `Gui_icons2.png` (576×336) | **APPROVED** (Icons & Loot) |
| 14 | `free-pixel-art-dungeon-objects-asset-pack` | 26 | 15 | 3/4 Top-Down orthogonal (`tilewidth=16`) | 16×16 objects inside 112×240 to 1104×416 sheets | **APPROVED** (Dungeon props) |

*(Skip `OGG/` — audio is handled separately via `tools/transcribe_audio.py` per `docs/07_ASSET_AND_AUDIO_INGESTION.md`.)*

---

## 2. Perspective & Quality Filter (`REJECTED` List)

Per `docs/07_ASSET_AND_AUDIO_INGESTION.md` and `AGENTS.md`, the following folders/files MUST be skipped unconditionally by `tools/ingest_packs.py`:

### A. `REJECTED (ISOMETRIC)` — Incompatible with 3/4 Oblique Grid

| Path (`build/raw_unpacked/...`) | Count | Reason |
|---|---:|---|
| `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/Isometric/**` | 39 PNGs + `.tmx`/`.tsx`/`.tres`/`.tscn`/`.json` | **`REJECTED (ISOMETRIC)`** — 2:1 diamond tiles (`32×16`), walls (`32×48`), objects (`32×40`), and `dungeon_iso_starter_sample_room.tmx` (`orientation="isometric"`). |
| `Pixel_Particle_FX_Free_Starter_v1.1/Pixel_Particle_FX_Free_Starter_v1.1/Isometric/**` | 6,191 PNGs (all 20 families, 32px & 64px) | **`REJECTED (ISOMETRIC)`** — All FX in `Isometric/` are diamond-projected. Use `2D_TopDown/` exclusively. |
| `Pixel_Particle_FX_Free_Starter_v1.1/Pixel_Particle_FX_Free_Starter_v1.1/previews/gif_isometric/**` | Preview GIFs | **`REJECTED (ISOMETRIC)`** — Preview renders of isometric FX. |

### B. `REJECTED (ANTI-SLOP / THEME / NON-ASSET)`

| Path / Pattern | Reason |
|---|---|
| `Pixel_Particle_FX_Free_Starter_v1.1/.../2D_TopDown/light_glow/neon_flicker/**` | **REJECTED (NEON/CYBERPUNK)** — Violates AGENTS.md Anti-Slop Creed (no neon aesthetics). |
| `Pixel_Particle_FX_Free_Starter_v1.1/.../2D_TopDown/thrusters/**` (`pixel_mini_jet`, `thruster_down`) | **REJECTED (SCI-FI)** — Modern/sci-fi thruster FX do not fit ancient temple fantasy. |
| `**/COUPON.png` (1840×2445 in all 12 CraftPix / dungeon packs) | **REJECTED (PROMO BANNER)** — Store discount coupon, not a game asset. |
| `**/_FULL_PACK_*.png` (16×16 / 32×32 stub upsell icons in `Lantern_Gate_Free_v3.4`) | **REJECTED (UPSELL STUB)** — Promotional placeholders, not usable sprites. |
| `**/previews/**`, `**/*.pdf`, `**/*.url`, `**/*.psd`, `**/*.aseprite` | **REJECTED (SOURCE/PREVIEW)** — Non-runtime authoring/preview files. |
| `**/__MACOSX/**`, `**/._*` | **REJECTED (OS METADATA)** — macOS zip fork files; cannot be parsed as images. |
| `*/Tiled_files/**` & `*/Tiled/**` (when identical to `PNG/` sheets) | **DEDUPLICATE** — Prefer clean `PNG/` / `PNG/Without_shadow/` directories for sprites, avoiding baked-in shadows (runtime draws `ASSET_SHADOW_OVAL`). |

---

## 3. Multi-Tier Resolution Catalog (`assets_src/manifest.json`)

| Resolution Tier | Target Platforms | Available Native Sources in `build/raw_unpacked/` |
|---|---|---|
| **Tier 1 (`16px` / `16×24`)** — **PRIMARY** | JioPhone, STB, HTML5 `builds/vN/` | • `Lantern_Gate_Free_v3.4/.../2D_TopDown/tiles/16/` (68 PNGs, 16×16)<br>• `Lantern_Gate_Free_v3.4/.../2D_TopDown/objects/16/` (32 PNGs, 16×16)<br>• `Lantern_Gate_Free_v3.4/.../2D_TopDown/items/16/` (42 PNGs, 16×16)<br>• `Lantern_Gate_Free_v3.4/.../2D_TopDown/characters/{ranger,spellblade,warden,bone_walker,cave_slime,gargoyle}/` (16×16 frames/strips)<br>• `Lantern_Gate_Free_v3.4/.../2D_TopDown/tiles/animated/` & `objects/animated/` (16×16 strips)<br>• `craftpix-net-141354-bushes/PNG/Assets/` (14 PNGs @ 16×16)<br>• `craftpix-net-994534-icons/PNG/Separately/` (135 PNGs @ 16×16)<br>• `Pixel_Particle_FX/.../2D_TopDown/*/*/16/` (16×16 strips)<br>• All CraftPix 16×16 tile sheets (`road`, `home`, `bridges`, `workshop`, `kitchen`, `dungeon-objects`)<br>• **CraftPix Slimes & Vampires** (`64×64` cells): content bbox is compact (`~18×16` for Slime, `~23×26` for Vampire) — see Section 4 for exact crop/snap parameters! |
| **Tier 2 (`32px`)** — **CATALOGED** | Mid-tier Mobile / Tablet / Web HD | • `Lantern_Gate_Free_v3.4/.../2D_TopDown/tiles/32/` (68 PNGs, 32×32, 2× NN)<br>• `Lantern_Gate_Free_v3.4/.../2D_TopDown/objects/32/` (32 PNGs, 32×32, 2× NN)<br>• `Lantern_Gate_Free_v3.4/.../2D_TopDown/items/32/` (42 PNGs, 32×32, 2× NN)<br>• `Lantern_Gate_Free_v3.4/.../2D_TopDown/characters/*/frames_32/` & `strips_32/` (32×32)<br>• `Lantern_Gate_Free_v3.4/.../2D_TopDown/characters/{cave_spider,giant_rat,goblin,skeleton_warrior}/` (native 32×32!)<br>• `craftpix-net-141354-bushes/PNG/Assets/` (17 PNGs @ 32×32)<br>• `craftpix-net-994534-icons/PNG/Separately/*_2.png` (120 PNGs @ 32×32)<br>• `Pixel_Particle_FX/.../2D_TopDown/*/*/32/` (32×32 strips)<br>• CraftPix Slimes & Vampires (`64×64` cells → crop to `32×32` centered on feet!) |
| **Tier 3 (`64px`)** — **CATALOGED** | Desktop PC HD / Steam | • `craftpix-net-141354-bushes/PNG/Assets/` (9 PNGs @ 64×64)<br>• `Pixel_Particle_FX/.../2D_TopDown/*/*/64/` (64×64 strips)<br>• CraftPix Slimes & Vampires (native `64×64` cells, full `Without_shadow` + modular `Parts/` layers)<br>• `Lantern_Gate_Free_v3.4/.../2D_TopDown/characters/*/portrait_4x.png` (64×64 portraits) |

---

## 4. Exact `ASSET_*` Roster Mapping Table (All 88 Slots → `tools/ingest_packs.py`)

This table maps the best verified PNG sources onto **every** `ASSET_*` enum in `src/assets/asset_ids.h` (`0..87`). Paths are relative to `build/raw_unpacked/`.  
Where a pack does not contain an exact match (e.g., modular hair/cloak layers, tiered swords/pickaxes, 5×7 font, scarab/bat), mark as **`KEEP_PROCEDURAL`** (retain existing C99/rpak generator) or **`DERIVE_PALETTE`** (palette-swap/remap a verified source).

### 4.1 Terrain, Village & Architecture Tiles (`ASSET_TILE_*`, IDs 0..34)

| Asset ID | Enum | Source PNG Path (relative to `build/raw_unpacked/`) | Source Size | Extraction Grid / Crop (`x,y,w,h` or tile) | Target & Palette |
|---:|---|---|---|---|---|
| 0 | `ASSET_TILE_VOID` | *(procedural pure index 0/1 fill)* | — | Solid `PAL_DUNGEON` dark index | `16×16` |
| 1 | `ASSET_TILE_GRASS` | `craftpix-net-574220-free-path-and-road-top-down-pixel-tileset/PNG_Tiled/Ground_grass.png` | 272×496 | 16×16 tile grid; pick calm center grass tile (avoid busy tufts — 70/20/10 rule!) | `16×16`, `PAL_WORLD_DAY` |
| 2 | `ASSET_TILE_GRASS_TALL` | `craftpix-net-654184-main-characters-home-free-top-down-pixel-art-asset/PNG/ground_grass_details.png` | 336×288 | 16×16 tile grid; select tuft/tall grass cell | `16×16`, `PAL_WORLD_DAY` |
| 3 | `ASSET_TILE_PATH` | `craftpix-net-574220-free-path-and-road-top-down-pixel-tileset/PNG_Tiled/Road1_grass.png` | 240×416 | 16×16 tile grid; center dirt/sand path tile (alt: `Road2_grass.png` 240×416) | `16×16`, `PAL_WORLD_DAY` |
| 4 | `ASSET_TILE_COBBLESTONE` | `craftpix-net-574220-free-path-and-road-top-down-pixel-tileset/PNG_Tiled/Road3_grass.png` *(or `Lantern_Gate/.../tiles/16/floor_cobble_1.png`)* | 240×480 *(or 16×16)* | 16×16 tile grid; cobblestone center tile (`Lantern_Gate` is pre-cut `16×16`) | `16×16`, `PAL_WORLD_DAY` |
| 5 | `ASSET_TILE_WATER` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/animated/water_strip.png` *(alt: `craftpix-net-668008-bridges/PNG_n_Tiled/Water_animation.png` 688×192)* | 64×16 | 4 frames × `16×16` horizontal strip (`x=0,16,32,48`) | `16×16` anim, `PAL_WATER_CYCLE` |
| 6 | `ASSET_TILE_CLIFF_WALL` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/16/wall_brick_mossy.png` | 16×16 | Full tile (no crop) | `16×16`, `PAL_WORLD_DAY` |
| 7 | `ASSET_TILE_STAIRS_N_UP` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/16/stairs_up.png` | 16×16 | Full tile | `16×16`, `PAL_DUNGEON` |
| 8 | `ASSET_TILE_STAIRS_S_DOWN` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/16/stairs_down.png` | 16×16 | Full tile | `16×16`, `PAL_DUNGEON` |
| 9 | `ASSET_TILE_HOUSE_WALL` | `craftpix-net-654184-main-characters-home-free-top-down-pixel-art-asset/PNG/walls_floor.png` *(or `exterior.png` 240×800)* | 144×176 | 16×16 tile grid; timber/plaster wall cell | `16×16`, `PAL_WORLD_DAY` |
| 10 | `ASSET_TILE_HOUSE_ROOF` | `craftpix-net-654184-main-characters-home-free-top-down-pixel-art-asset/PNG/exterior.png` | 240×800 | 16×16 tile grid; roof shingle tile | `16×16`, `PAL_WORLD_DAY` |
| 11 | `ASSET_TILE_DOOR_TEMPLE` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/16/door_arch.png` | 16×16 | Full tile | `16×16`, `PAL_DUNGEON` |
| 12 | `ASSET_TILE_DOOR_DUNGEON_EXIT` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/16/door_portcullis.png` *(alt: `door_iron.png`)* | 16×16 | Full tile | `16×16`, `PAL_DUNGEON` |
| 13 | `ASSET_TILE_DOOR_HOUSE` | `craftpix-net-654184-main-characters-home-free-top-down-pixel-art-asset/Tiled_files/Doors_windows_animation.png` *(or `Lantern_Gate/.../door_wood.png`)* | 272×192 *(or 16×16)* | Closed door cell (frame 0) | `16×16`, `PAL_WORLD_DAY` |
| 14 | `ASSET_TILE_DOOR_SMITH` | `craftpix-net-692491-free-glassblowers-workshop-top-down-pixel-art-asset/PNG/Doors_windows_animations.png` | 192×576 | 16×16 grid; closed workshop door frame 0 | `16×16`, `PAL_WORLD_DAY` |
| 15 | `ASSET_TILE_DOOR_GYM` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/16/door_locked.png` *(or `door_iron.png`)* | 16×16 | Full tile | `16×16`, `PAL_WORLD_DAY` |
| 16 | `ASSET_TILE_BRIDGE_DECK` | `craftpix-net-668008-free-bridges-top-down-pixel-art-asset-pack/PNG_n_Tiled/Bridges.png` | 656×672 | 16×16 tile grid; horizontal wooden plank deck segment | `16×16`, `PAL_WORLD_DAY` |
| 17 | `ASSET_TILE_TORCH` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/animated/wall_torch_strip.png` | 64×16 | 4 frames × `16×16` horizontal strip | `16×16` anim, `PAL_TORCH_FORGE` |
| 18 | `ASSET_TILE_FORGE` | `craftpix-net-692491-free-glassblowers-workshop-top-down-pixel-art-asset/PNG/Forge.png` | 384×96 | Animated furnace strip; crop central hearth 16×16 / 32×32 frame | `16×16` / `32×32`, `PAL_TORCH_FORGE` |
| 19 | `ASSET_TILE_SOUP_POT` | `craftpix-net-741555-free-fantasy-restaurant-kitchen-top-down-pixel-art-tileset/Assets/PNG/pot.png` *(alt: `Lantern_Gate/.../objects/animated/cauldron_strip.png` 64×16)* | 384×32 *(or 64×16)* | Animated bubbling pot (`cauldron_strip.png` is native 4×`16×16`, instant drop-in!) | `16×16` anim, `PAL_TORCH_FORGE` |
| 20 | `ASSET_TILE_MIRROR` | `craftpix-net-654184-main-characters-home-free-top-down-pixel-art-asset/PNG/Interior.png` | 192×400 | 16×16 grid; select vanity/mirror wall prop (fallback: `KEEP_PROCEDURAL`) | `16×16`, `PAL_WORLD_DAY` |
| 21 | `ASSET_TILE_PILLAR` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/objects/16/pillar_bottom.png` + `pillar_top.png` | 16×16 each | Stack `pillar_top` over `pillar_bottom` (or single 16×16 base + tall prop) | `16×16` / `16×32`, `PAL_DUNGEON` |
| 22 | `ASSET_TILE_TREE` | `craftpix-net-654184-main-characters-home-free-top-down-pixel-art-asset/PNG/Trees_animation.png` *(alt bush: `craftpix-net-141354-bushes/PNG/Assets/*.png` 16×16)* | 576×1040 | 16×16 grid crop of tree canopy/trunk (32×32 or 16×16 downsampled NN) | `16×16` / `32×32`, `PAL_WORLD_DAY` |
| 23 | `ASSET_TILE_DUNG_FLOOR` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/16/floor_stone_1.png` *(variants: `floor_stone_2.png`, `floor_stone_cracked_1.png`)* | 16×16 | Full tile | `16×16`, `PAL_DUNGEON` |
| 24 | `ASSET_TILE_DUNG_WALL` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/16/wall_brick_1.png` *(variants: `wall_brick_2.png`, `wall_brick_cracked.png`)* | 16×16 | Full tile | `16×16`, `PAL_DUNGEON` |
| 25 | `ASSET_TILE_DUNG_EARTH` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/16/floor_dirt_1.png` | 16×16 | Full tile (diggable tier 1 earth) | `16×16`, `PAL_DUNGEON` |
| 26 | `ASSET_TILE_DUNG_SANDSTONE` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/16/floor_dirt_2.png` *(or `wall_brick_3.png`)* | 16×16 | Full tile, `DERIVE_PALETTE` warmer ochre | `16×16`, `PAL_DUNGEON` |
| 27 | `ASSET_TILE_DUNG_BASALT` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/16/wall_brick_base.png` | 16×16 | Full tile, `DERIVE_PALETTE` cool slate | `16×16`, `PAL_DUNGEON` |
| 28 | `ASSET_TILE_DUNG_OBSIDIAN` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/16/wall_brick_2.png` | 16×16 | Full tile, `DERIVE_PALETTE` deep indigo | `16×16`, `PAL_DUNGEON` |
| 29 | `ASSET_TILE_DUNG_RUBBLE` | `free-pixel-art-dungeon-objects-asset-pack/PNG/Other_objects.png` *(or `Lantern_Gate/.../objects/16/barrel_broken.png`)* | 352×112 *(or 16×16)* | 16×16 grid crop of stone debris/rubble | `16×16`, `PAL_DUNGEON` |
| 30 | `ASSET_TILE_CHEST_CLOSED` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/objects/16/chest_wood.png` *(alts: `chest_iron.png`, `chest_royal.png`)* | 16×16 | Full tile (also cross-check `free-pixel-art-dungeon-objects-asset-pack/PNG/supplies_objects.png` 208×592) | `16×16`, `PAL_DUNGEON` |
| 31 | `ASSET_TILE_CHEST_OPEN` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/objects/16/chest_wood_open.png` *(alts: `chest_iron_open.png`, `chest_royal_open.png`)* | 16×16 | Full tile | `16×16`, `PAL_DUNGEON` |
| 32 | `ASSET_TILE_GYM_FLOOR` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/tiles/16/floor_stone_3.png` *(or `rug_c.png`)* | 16×16 | Full tile (clean high-readability arena floor) | `16×16`, `PAL_WORLD_DAY` |
| 33 | `ASSET_TILE_SIGNPOST` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/objects/16/signpost.png` | 16×16 | Full tile | `16×16`, `PAL_WORLD_DAY` |
| 34 | `ASSET_TILE_FLOWER` | `craftpix-net-141354-free-top-down-bushes-pixel-art/PNG/Assets/Bush_blue_flowers1.png` *(alts: orange/pink/red/yellow flowers @ 16×16)* | 16×16 | Full tile | `16×16`, `PAL_WORLD_DAY` |

### 4.2 Characters, Modular Layers, Stalkers & Mobs (`IDs 35..55, 72..78`)

> **Important CraftPix 4-Direction Grid Discovery:**  
> Both `craftpix-net-208004-vampire` and `craftpix-net-788364-slime-mobs` use **64×64 cells** across **4 rows** (`H = 256`).  
> Always ingest from **`Without_shadow/`** (never `With_shadow/`), because Project Relic draws `ASSET_SHADOW_OVAL` separately for Y-sorting & elevation accuracy.

| Asset ID | Enum | Source PNG Path (relative to `build/raw_unpacked/`) | Source Size & Grid | Verified Content BBox / Extraction Params | Target & Palette |
|---:|---|---|---|---|---|
| 35 | `ASSET_BODY_STD` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/characters/ranger/strips/{idle,walk}_{down,up,right}.png` *(alt: `spellblade`)* | `idle_*`: 64×16 (4f); `walk_*`: 96×16 (6f) | Pad `16×16` onto `16×24` anchor `(8,22)`; West flips East! Semantic slot-map skin/tunic/boots. *(Fallback: `KEEP_PROCEDURAL` for exact 96-frame modular layering.)* | `16×24`, `PAL_HERO_DEFAULT` |
| 36 | `ASSET_BODY_TALL` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/characters/warden/strips/{idle,walk}_{down,up,right}.png` | `idle_*`: 64×16 (4f); `walk_*`: 96×16 (6f) | Pad `16×16` onto `16×24` anchor `(8,22)` | `16×24`, `PAL_HERO_DEFAULT` |
| 37–48 | `ASSET_HAIR_0..11` | *(No modular hair-only sheets in unpacked packs)* | — | **`KEEP_PROCEDURAL`** (retain existing modular 16×24 hair layers so all 20 villagers + customization stay intact) | `16×24` |
| 49–54 | `ASSET_CLOAK_0..5` | *(No modular cloak-only sheets in unpacked packs)* | — | **`KEEP_PROCEDURAL`** (retain existing modular cloak overlays) | `16×24` |
| 55 | `ASSET_SHADOW_OVAL` | `craftpix-net-208004-free-vampire-4-direction-pixel-character-sprite-pack/PNG/Vampires1/Without_shadow/shadow_single.png` *(or `Lantern_Gate` / procedural)* | 32×16 | Crop centered oval `12×6` / keep procedural 4bpp shadow | `16×16` |
| 72 | `ASSET_STALKER_HUNTER` | `craftpix-net-208004-free-vampire-4-direction-pixel-character-sprite-pack/PNG/Vampires1/Without_shadow/Vampires1_{Idle,Walk,Run,Attack}_without_shadow.png` | Idle: 256×256 (4f×4r); Walk: 384×256 (6f×4r); Run: 512×256 (8f×4r); Attack: 768×256 (12f×4r) | Cell `64×64`, verified bbox `(20,18,43,44)` (~23×26 px). For Tier 1 `16×24`: NN-downsample `(18,16,46,48)` (`30×32`→`16×24`) or tight-crop `(24,20,40,44)` → auto-anchor `(8,22)`. **Tier 2/3:** native `32×32` / `64×64`. | `16×24` / `32×32`, `PAL_STALKER_HUNTER` |
| 73 | `ASSET_STALKER_TRAPPER` | `craftpix-net-208004-free-vampire-4-direction-pixel-character-sprite-pack/PNG/Vampires2/Without_shadow/Vampires2_{Idle,Walk,Run,Attack}_without_shadow.png` | Same as `Vampires1` (4f/6f/8f/12f × 4 rows) | Same `64×64` cell & crop params as `Vampires1`. Distinct hood/silhouette + `PAL_STALKER_TRAPPER`! | `16×24` / `32×32`, `PAL_STALKER_TRAPPER` |
| 74 | `ASSET_STALKER_LURKER` | `craftpix-net-208004-free-vampire-4-direction-pixel-character-sprite-pack/PNG/Vampires3/Without_shadow/Vampires3_{Idle,Walk,Run,Attack}_without_shadow.png` | Same as `Vampires1` (4f/6f/8f/12f × 4 rows) | Same `64×64` cell & crop params as `Vampires1`. Distinct silhouette + `PAL_STALKER_LURKER`! | `16×24` / `32×32`, `PAL_STALKER_LURKER` |
| 75 | `ASSET_MOB_SLIME` | `craftpix-net-788364-free-slime-mobs-pixel-art-top-down-sprite-pack/PNG/Slime1/Without_shadow/Slime1_{Idle,Walk,Run,Attack}_without_shadow.png` *(alts: `Slime2`, `Slime3`; also `Lantern_Gate/.../cave_slime/strips/` 16×16)* | Idle: 384×256 (6f×4r); Walk: 512×256 (8f×4r); Run: 512×256 (8f×4r); Attack: 640×256 (10f×4r) | Cell `64×64`, verified bbox `(24,24,41,40)` (~18×16 px). **ZERO downsampling needed for Tier 1:** crop `(22,18,42,42)` (`20×24`) or `(24,24,40,40)` (`16×16`), anchor `(8,22)`. *(Slime2/3 saved as bonus/Tier 2 variants!)* | `16×24` / `16×16`, `PAL_MOB_SLIME` |
| 76 | `ASSET_MOB_SCARAB` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/characters/cave_spider/strips/` *(32×32 — needs 2× NN downsample)* | `idle_*`: 192×32 (6f); `walk_*`: 256×32 (8f) | Nearest-neighbor `32×32 → 16×16`, pad onto `16×24`, remap to `PAL_MOB_SCARAB` | `16×24`, `PAL_MOB_SCARAB` |
| 77 | `ASSET_MOB_BAT` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/characters/gargoyle/strips/` | `idle_*`: 64×16 (4f); `walk_*`: 96×16 (6f) | Native `16×16` winged flyer! Pad onto `16×24`, remap to `PAL_MOB_BAT` | `16×24`, `PAL_MOB_BAT` |
| 78 | `ASSET_MOB_BONE_GUARD` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/characters/bone_walker/strips/` *(Tier 2 alt: `skeleton_warrior/strips/` 32×32)* | `idle_*`: 64×16 (4f); `walk_*`: 96×16 (6f); `attack_*`: 64×16 (4f) | Native `16×16` skeleton! Pad onto `16×24` anchor `(8,22)` | `16×24`, `PAL_MOB_BONE` |

### 4.3 Weapons, Tools, Loot, UI Icons & Font (`IDs 56..71, 79..87`)

| Asset ID | Enum | Source PNG Path (relative to `build/raw_unpacked/`) | Source Size | Extraction Notes | Target & Palette |
|---:|---|---|---|---|---|
| 56–67 | `ASSET_SWORD_T1..T4` (+ C2/C3 combo arcs) | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/items/16/sword_iron.png`, `sword_broad_bronze_aura_fire.png` *(reference silhouettes)* | 16×16 | **`KEEP_PROCEDURAL`** for 48-frame `32×32` directional swing + smear arcs (reference item icons can seed inventory slots) | `32×32` |
| 68–71 | `ASSET_PICK_T1..T4` | *(No 48-frame directional pickaxe swings in packs)* | — | **`KEEP_PROCEDURAL`** | `32×32` |
| 79 | `ASSET_LOOT_GEM` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/items/16/gem_emerald_cut.png` *(alts: `gem_ruby_round.png`, `gem_sapphire_round.png`)* | 16×16 | Native `16×16`, binary alpha + OKLab remap | `16×16`, `PAL_UI_AND_WEAPONS` |
| 80 | `ASSET_LOOT_RELIC` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/items/16/amulet_gold_emerald.png` *(or `craftpix-net-994534-icons/PNG/Separately/`)* | 16×16 | Native `16×16` | `16×16`, `PAL_UI_AND_WEAPONS` |
| 81 | `ASSET_LOOT_SHARD` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/items/16/gem_sapphire_round.png` *(or `coins_3_gold.png`)* | 16×16 | Native `16×16`, distinct shard silhouette/hue | `16×16`, `PAL_UI_AND_WEAPONS` |
| 82–84 | `ASSET_ICON_HEART_FULL/HALF/EMPTY` | `craftpix-net-255216-free-basic-pixel-art-ui-for-rpg/PNG/Icons.png` *(96×304)* & `craftpix-net-994534-icons/PNG/Separately/` *(135 × 16×16)* | 16×16 / 96×304 | Select heart full/half/empty cells (`16×16` exact); inspect sheet index in `ingest_packs.py` (fallback: `KEEP_PROCEDURAL` for crisp 9×9 HUD hearts) | `16×16`, `PAL_UI_AND_WEAPONS` |
| 85 | `ASSET_ICON_SOUP` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/items/16/potion_red.png` *(or `food_meat.png` / `craftpix-net-994534-icons/PNG/Separately/`)* | 16×16 | Native `16×16` bowl/stew/elixir icon | `16×16`, `PAL_UI_AND_WEAPONS` |
| 86 | `ASSET_ICON_CLOCK` | `Lantern_Gate_Free_v3.4/Lantern_Gate_Free/2D_TopDown/items/16/misc_compass.png` *(or `craftpix-net-994534-icons/PNG/Separately/`)* | 16×16 | Native `16×16` clock/compass icon | `16×16`, `PAL_UI_AND_WEAPONS` |
| 87 | `ASSET_FONT_5X7` | *(Fixed 96×8 × 6 ASCII 32..127 bitmap font)* | — | **`KEEP_PROCEDURAL`** (UI packs contain `Text1.png`/`Text2.png` stylized words, not a monospaced ASCII 5×7 font) | `96×8` × 6 |

---

## 5. Combat & World Particle FX Mapping (`Pixel_Particle_FX_Free_Starter_v1.1/2D_TopDown/` ONLY)

Use **only** `Pixel_Particle_FX_Free_Starter_v1.1/Pixel_Particle_FX_Free_Starter_v1.1/2D_TopDown/` strips (never `Isometric/`). All strips below have verified `16×16` or `32×32` horizontal frame layouts and warm/ancient-fantasy color variants:

| Gameplay Event | Source Strip Path (under `.../2D_TopDown/`) | Strip Size | Frames | Notes |
|---|---|---|---:|---|
| Sword / Pickaxe Impact Flash | `hits_impacts/hit_spark/16/hit_spark_gold_16_strip3.png` *(alt: `white`)* | 48×16 | 3 | Triggers alongside 3-frame hitstop |
| Wall Torch / Brazier Flame | `fire/torch_flame/16/torch_flame_fire_16_strip12.png` | 192×16 | 12 | Warm fire variant (also `campfire_fire_16_strip12.png` 192×16) |
| Forge / Rising Embers | `sparks_embers/rising_embers/16/rising_embers_fire_16_strip12.png` | 192×16 | 12 | Also `gold` variant |
| Digging / Rock Crumble | `earth_debris/crumble_poof/16/crumble_poof_rock_16_strip8.png` *(alts: `dirt`, `sand`)* | 128×16 | 8 | Native 16×16 dust poof |
| Shattering Rock Chips | `earth_debris/rock_debris/32/rock_debris_rock_32_strip11.png` | 352×32 | 11 | Tier 2 native; NN-downsample to 16×16 for Tier 1 |
| Soup Steam / Chimney Smoke | `smoke_dust_steam/smoke_plume/16/smoke_plume_steam_16_strip12.png` *(alt: `dust`)* | 192×16 | 12 | Soft rising steam over Village Soup Pot |
| River / Bridge Splash | `water/water_splash/16/water_splash_water_16_strip8.png` *(alt: `teal`)* | 128×16 | 8 | Water step/splash feedback |
| Heal / Soup Buff | `heal_buff/heal_rise/16/heal_rise_holy_16_strip12.png` *(alt: `nature`)* | 192×16 | 12 | Gentle golden rise |
| Revive Aura (Downed Ally) | `heal_buff/revive_burst/32/revive_burst_gold_32_strip11.png` | 352×32 | 11 | Tier 2 native; NN-downsample to 16×16 for Tier 1 |
| Chest / Gem / Key Sparkle | `pickups_sparkles/sparkle_twinkle/16/sparkle_twinkle_gold_16_strip12.png` | 192×16 | 12 | Also `key_shine` (`16`/`32`) |
| Enemy Defeat / Small Pop | `explosions/pixel_pop/16/pixel_pop_crimson_16_strip4.png` | 64×16 | 4 | Crisp enemy defeat burst |

*(Sword slash smear arcs remain cleanly driven by `ASSET_SWORD_T*_C*` / geometric C99 smear arcs per `docs/04_ART_AND_ANIM.md`.)*

---

## 6. Bonus Catalog (Indexed for Future Builds & Tier 2/3)

Do **not** discard these approved assets; index them in `assets_src/manifest.json` for upcoming Village Gym, NPC, Tier 2/3, and UI upgrades:

1. **Farm Animals (`craftpix-net-291971-free-top-down-animals-farm-pixel-art-sprites/PNG/Without_shadow/`):** 8 animated 4-dir species — `Bull`, `Calf` (384×512), `Chick` (96×128), `Lamb`, `Piglet`, `Rooster`, `Sheep`, `Turkey` (192×256).
2. **Extra Village & Interior Life:**
   - `craftpix-net-654184-home/PNG/`: `cat_animation.png` (96×576), `bird_fly_animation.png` (432×1024), `bird_jump_animation.png` (640×96), `Smoke_animation.png` (288×48).
   - `craftpix-net-692491-glassblowers-workshop/PNG/`: `Master.png` (384×480), `Master_Idle.png` (768×80), `Customer.png` (384×32), `Seller.png` (384×32), `Light_animation.png` (128×288), `Interior_objects.png` (208×624).
   - `craftpix-net-741555-fantasy-restaurant-kitchen/Assets/PNG/`: `Cook1.png` (64×128), `Cook2.png` (768×48), `Cooker.png` (576×48), `Oven.png` (480×112), `Orc_working.png` (288×144), `Drinker1..3.png`, `Interior_objects.png` (288×496), `Exterior_objects.png` (496×304).
3. **Extra Dungeon Objects (`free-pixel-art-dungeon-objects-asset-pack/PNG/`):** `fire_trap.png` (1008×128), `pedestals.png` (560×128), `supplies_objects.png` (208×592), `trap_plate.png` (112×240), `trap_saw.png` (384×256), `Other_objects.png` (352×112).
4. **Extra Enemies & Slimes:**
   - `craftpix-net-788364-slime-mobs/PNG/`: `Slime2/` & `Slime3/` (full 4-dir Idle/Walk/Run/Attack/Hurt/Death without shadows).
   - `Lantern_Gate_Free_v3.4/.../2D_TopDown/characters/`: `goblin`, `giant_rat`, `skeleton_warrior`, `cave_spider` (native `32×32` — great candidates for Village Gym Guardians / Tier 2!).
5. **Extra UI & Icons:**
   - `craftpix-net-255216-free-basic-pixel-art-ui-for-rpg/PNG/`: `Action_panel.png` (192×96), `Buttons.png` (400×528), `Circle_menu.png` (256×320), `Craft.png` (624×480), `Equipment.png` (160×384), `Inventory.png` (336×160), `Shop.png` (512×240), `Settings.png` (336×256), `character_panel.png` (192×160), `Numbers.png` (160×800).
   - `craftpix-net-994534-icons/PNG/Separately/`: 135 unique `16×16` + 120 `32×32` fantasy icons, plus `Gui_icons2.png` (576×336) and `Big_icons_for_Shop/`.
6. **Extra Bushes & Trees (`craftpix-net-141354-bushes/PNG/Assets/`):** 40 seasonal/flowering bushes, broken/burned trees across 16×16, 32×32, and 64×64.

---

## 7. Implementation Checklist for `tools/ingest_packs.py`

1. **Always skip:** `__MACOSX/`, `._*`, `Isometric/`, `gif_isometric/`, `neon_flicker/`, `thrusters/`, `COUPON.png`, `_FULL_PACK_*.png`, `.pdf`, `.psd`, `.aseprite`, `.url`.
2. **Binary Alpha & Palette Remap:** Convert `RGBA` with `alpha < 128 → Index 0`, `alpha >= 128 →` nearest color in the asset's target Master Palette (`PAL_*`, indices `1..15`) using perceptual **OKLab / CIELAB** distance. Zero pure `#000000` outlines on ground tiles.
3. **Nearest-Neighbor Only:** When scaling `32×32` FX/enemies (`rock_debris`, `revive_burst`, `cave_spider`) or `Vampires1..3` (`30×32` crop) to Tier 1 `16×16` / `16×24`, use **nearest-neighbor / mode-pooling** (`Image.NEAREST`). Never use bilinear/bicubic.
4. **Auto-Anchor Foot Alignment:** Align the lowest opaque pixel row of every character/mob/Stalker frame onto `(anchor_x=8, anchor_y=22)` for `16×24` sprites so mixed packs never jitter or float.
5. **Pack & Audit Output:** Emit native 4bpp indexed matrices (`low nibble = even X, high nibble = odd X`), compile `assets_tier1.rpak` (`< 450 KB`), and save zoomed comparison sheets to `build/ingestion_audit/` before publishing `builds/vN/`.
