# Asset & Audio License Audit (`docs/ASSETS_LICENSES.md`)

**Audit Date:** 2026-12-30  
**Scope:** All **15** unpacked asset and audio packs in `build/raw_unpacked/` (originating from commits `cf9308a` and `805cf2a`, totaling **45,344,368 bytes / 43.24 MB** of `.zip` archives in the repository root).  
**Status:** Read-only audit complete. No raw `.zip` files were modified or deleted.

---

## Executive Summary & CRITICAL Redistribution Warning

> [!CAUTION]
> **CRITICAL: ALL 15 RAW `.zip` ARCHIVES ARE CURRENTLY COMMITTED TO PUBLIC `origin/main`!**
> - Commit `cf9308a` (`Add files via upload`, 2026-12-30): added `Lantern_Gate_Free_v3.4.zip`, `OGG.zip`, `Pixel_Particle_FX_Free_Starter_v1.1.zip` (~21.93 MB).
> - Commit `805cf2a` (`Add files via upload`, 2026-12-30): added all **12** CraftPix `.zip` packs (~21.31 MB).
> - **Total committed raw zips:** 15 archives (`45,344,368 bytes` / `43.24 MB`).
>
> **Why this matters (Redistribution Check):**
> 1. **Arcade UI Forge packs (2 packs — `Lantern_Gate_Free_v3.4.zip`, `Pixel_Particle_FX_Free_Starter_v1.1.zip`):** Explicitly **FORBID** redistributing the raw pack (or a pack made mainly from those files) as a standalone asset library, sprite pack, or tileset—modified or not, free or paid. They explicitly **ALLOW** shipping modified/compiled versions *inside a compiled or bundled game or app*. Hosting the original unmodified `.zip` files in a public GitHub repository violates the spirit/letter of that restriction.
> 2. **CraftPix packs (12 packs):** Include only a URL stub (`https://craftpix.net/file-licenses/`) inside `License.txt`/`license.txt` (and `craftpix-net-654184` omits `License.txt` entirely). Under CraftPix's license model (verify live at `https://craftpix.net/file-licenses/`), free packs generally permit commercial/personal game use inside compiled/derivative projects while **forbidding redistribution/resale of the raw source archives** (especially `.PSD`, Tiled, and unmodified `.PNG` packs). Hosting all 12 raw `.zip` files publicly on GitHub is a **HIGH redistribution risk**.
> 3. **`OGG.zip` (1 pack — 120 `.ogg` audio files):** Contains **ZERO** `LICENSE`, `README`, `CREDITS`, `.txt`, `.md`, `.pdf`, `.url`, or `.html` files inside the archive. License is **UNKNOWN** until the repository owner confirms the original source URL (e.g., itch.io page) and attaches its license text. Do **not** assume CC0 or redistribute publicly!
>
> **Recommended Remediation for the Repository Owner (do NOT lose files first):**
> - **Before making any history changes:** Back up all 15 `.zip` files locally or to private storage (e.g., Google Drive / private release bucket).
> - Ensure `docs/07_ASSET_AND_AUDIO_INGESTION.md` pipeline is used: **transcode selected 3/4 top-down visuals into native C99 4bpp `.rpak` (`assets_tier1.rpak`) and reverse-engineer audio into pure fixed-point C99 DSP recipes (`src/audio/`)** so **zero raw `.png`/`.ogg`/`.zip` files ship in runtime or public releases**.
> - Once ingested/backed up, remove the 15 `.zip` files from `origin/main` (and consider `git filter-repo` if removing them from public Git history) and add `*.zip` (or keep `raw_packs/` gitignored) to prevent accidental re-uploads.
> - **Runtime safety note:** Compiling transcoded 4bpp indexed sprites into `assets_tier1.rpak` and procedural DSP math into `src/audio/` aligns with `Arcade UI Forge`'s "compiled or bundled game" clause and completely eliminates raw `.ogg` distribution.

---

## 1. Master License Matrix (All 15 Packs)

| # | Pack Folder / Zip Filename | Zip Size | Author / Source | License File(s) Inside Pack | Exact License Type | Commercial Use? | Attribution Required? | Public GitHub Raw `.zip` Redistribution Risk |
|---|---|---|---|---|---|---|---|---|
| 1 | `Lantern_Gate_Free_v3.4.zip` | 2,418,183 B (2.31 MB) | Arcade UI Forge (`arcadeuiforge.itch.io`) | `Lantern_Gate_Free/LICENSE.txt`, `README.txt`, `CHANGELOG.md`, `COMPATIBILITY.md`, `BONUS_UPDATE_Dec_2026.txt`, `MORE_PACKS.txt`, `GET_THE_FULL_PACK.html` | **Arcade UI Forge Free Asset License (v3)** (Custom) | **YES** (unlimited commercial & personal games) | No (appreciated) | **HIGH — DO NOT redistribute raw `.zip`/pack.** Bundled/compiled game use OK. |
| 2 | `Pixel_Particle_FX_Free_Starter_v1.1.zip` | 15,057,969 B (14.36 MB) | Arcade UI Forge (`arcadeuiforge.itch.io`) | `Pixel_Particle_FX_Free_Starter_v1.1/LICENSE.txt`, `README.txt`, `MORE_PACKS.txt` | **Arcade UI Forge Free Asset License (v3)** (Custom) | **YES** (unlimited commercial & personal games) | No (appreciated) | **HIGH — DO NOT redistribute raw `.zip`/pack.** Bundled/compiled game use OK. |
| 3 | `OGG.zip` | 5,519,671 B (5.26 MB) | **UNKNOWN** (no metadata inside archive) | **NONE** (0 doc/license files found) | **UNKNOWN** | **UNVERIFIED** | **UNVERIFIED** | **CRITICAL / UNKNOWN — Confirm source license before shipping or hosting.** |
| 4 | `craftpix-net-141354-free-top-down-bushes-pixel-art.zip` | 2,070,004 B (1.97 MB) | CraftPix.net | `License.txt` (URL only), `readme.txt` (preview font link), `COUPON.pdf` | **CraftPix Freebie License** (`https://craftpix.net/file-licenses/`) | Verify online* | Verify online* | **HIGH — Raw `.zip`/`.PNG`/source redistribution typically forbidden.** |
| 5 | `craftpix-net-208004-free-vampire-4-direction-pixel-character-sprite-pack.zip` | 4,165,067 B (3.97 MB) | CraftPix.net | `License.txt` (URL only), `readme.txt`, `COUPON.pdf`, `Free Assets Craftpix!.url` | **CraftPix Freebie License** (`https://craftpix.net/file-licenses/`) | Verify online* | Verify online* | **HIGH — Raw `.zip`/`.PNG`/source redistribution typically forbidden.** |
| 6 | `craftpix-net-255216-free-basic-pixel-art-ui-for-rpg.zip` | 939,979 B (0.90 MB) | CraftPix.net | `License.txt` (URL only), `readme.txt`, `COUPON.pdf`, `Free Assets Craftpix!.url` | **CraftPix Freebie License** (`https://craftpix.net/file-licenses/`) | Verify online* | Verify online* | **HIGH — Raw `.zip`/`.PNG`/source redistribution typically forbidden.** |
| 7 | `craftpix-net-291971-free-top-down-animals-farm-pixel-art-sprites.zip` | 1,199,418 B (1.14 MB) | CraftPix.net | `license.txt` (URL only), `readme.txt`, `COUPON.pdf`, `Free Assets Craftpix!.url` | **CraftPix Freebie License** (`https://craftpix.net/file-licenses/`) | Verify online* | Verify online* | **HIGH — Raw `.zip`/`.PNG`/source redistribution typically forbidden.** |
| 8 | `craftpix-net-574220-free-path-and-road-top-down-pixel-tileset.zip` | 1,205,980 B (1.15 MB) | CraftPix.net | `license.txt` (URL only), `readme.txt`, `COUPON.pdf`, `Free Assets Craftpix!.url` | **CraftPix Freebie License** (`https://craftpix.net/file-licenses/`) | Verify online* | Verify online* | **HIGH — Raw `.zip`/`.PNG`/source redistribution typically forbidden.** |
| 9 | `craftpix-net-654184-main-characters-home-free-top-down-pixel-art-asset.zip` | 2,130,730 B (2.03 MB) | CraftPix.net | `COUPON.pdf`, `COUPON.png`, `Free Assets Craftpix!.url` (**NO `License.txt` or `readme.txt`!**) | **CraftPix Freebie License (implied; file missing)** | Verify online* | Verify online* | **HIGH — Contains `PNG/`, `PSD/`, and `Tiled_files/` source directories!** |
| 10 | `craftpix-net-668008-free-bridges-top-down-pixel-art-asset-pack.zip` | 1,019,261 B (0.97 MB) | CraftPix.net | `License.txt` (URL only), `readme.txt`, `COUPON.pdf`, `Free Assets Craftpix!.url` | **CraftPix Freebie License** (`https://craftpix.net/file-licenses/`) | Verify online* | Verify online* | **HIGH — Raw `.zip`/`.PNG`/source redistribution typically forbidden.** |
| 11 | `craftpix-net-692491-free-glassblowers-workshop-top-down-pixel-art-asset.zip` | 1,621,582 B (1.55 MB) | CraftPix.net | `License.txt` (URL only), `readme.txt`, `COUPON.pdf`, `Free Assets Craftpix!.url` | **CraftPix Freebie License** (`https://craftpix.net/file-licenses/`) | Verify online* | Verify online* | **HIGH — Raw `.zip`/`.PNG`/source redistribution typically forbidden.** |
| 12 | `craftpix-net-741555-free-fantasy-restaurant-kitchen-top-down-pixel-art-tileset.zip` | 2,380,017 B (2.27 MB) | CraftPix.net | `Assets/license.txt` (URL only), `Assets/readme.txt`, `Assets/COUPON.pdf`, `Assets/Free Assets Craftpix!.url` | **CraftPix Freebie License** (`https://craftpix.net/file-licenses/`) | Verify online* | Verify online* | **HIGH — Raw `.zip`/`.PNG`/source redistribution typically forbidden.** |
| 13 | `craftpix-net-788364-free-slime-mobs-pixel-art-top-down-sprite-pack.zip` | 3,159,128 B (3.01 MB) | CraftPix.net | `License.txt` (URL only), `readme.txt`, `COUPON.pdf`, `Free Assets Craftpix!.url` | **CraftPix Freebie License** (`https://craftpix.net/file-licenses/`) | Verify online* | Verify online* | **HIGH — Raw `.zip`/`.PNG`/source redistribution typically forbidden.** |
| 14 | `craftpix-net-994534-free-basic-pixel-art-fantasy-icons-16x16-for-ui.zip` | 1,118,313 B (1.07 MB) | CraftPix.net | `License.txt` (URL only), `readme.txt`, `COUPON.pdf`, `Free Assets Craftpix!.url` | **CraftPix Freebie License** (`https://craftpix.net/file-licenses/`) | Verify online* | Verify online* | **HIGH — Raw `.zip`/`.PNG`/source redistribution typically forbidden.** |
| 15 | `free-pixel-art-dungeon-objects-asset-pack.zip` | 1,339,066 B (1.28 MB) | CraftPix.net | `License.txt` (URL only), `readme.txt`, `COUPON.pdf`, `Free Assets Craftpix!.url` | **CraftPix Freebie License** (`https://craftpix.net/file-licenses/`) | Verify online* | Verify online* | **HIGH — Raw `.zip`/`.PNG`/source redistribution typically forbidden.** |

\* *Note: `https://craftpix.net/file-licenses/` could not be fetched directly during this offline audit. The repository owner must verify the current live wording on CraftPix.net before commercial release. Note also that `COUPON.pdf` inside each CraftPix pack is promotional coupon material (~216 KB each) and `readme.txt` across 11 of the 12 CraftPix packs only lists the preview font (`https://www.dafont.com/digital-disco.font`).*

---

## 2. Detailed License Text & Credit Strings

### 2.1 Arcade UI Forge Packs (2 Packs)

Both `Lantern_Gate_Free_v3.4.zip` and `Pixel_Particle_FX_Free_Starter_v1.1.zip` ship under the **Free Asset License (v3) - Arcade UI Forge**:

- **Allowed:**
  - Unlimited commercial and personal games, apps, videos, streams, and other original projects, forever.
  - Modify, recolor, resize, cut up, and remix them for those projects.
  - Client work, game jams, and commissioned projects.
  - Ship them (including modified versions) **inside a compiled or bundled game or app**.
- **Prohibited:**
  - Resell, relicense, or **redistribute the pack** (or a pack made mainly from these files) as a standalone asset library, sprite pack, tileset, font pack, card pack, or sound library, modified or not, free or paid.
  - Claim copyright on the original, unmodified assets/files.
  - Mint the raw assets/files as NFTs or similar standalone collectibles.
- **Exact Optional Credit Strings:**
  - `Lantern Gate v3 (Free Starter)`: `"Arcade UI Forge by Arcade UI Forge (arcadeuiforge.itch.io)"`
  - `Pixel Particle FX (Free Starter)`: `"Art by Arcade UI Forge (arcadeuiforge.itch.io)"`
- **Warranty:** Provided as-is, without warranty of any kind.
- **Perspective note from `README.txt`:** Both packs include `2D_TopDown/` AND `Isometric/` folders. Per `docs/07_ASSET_AND_AUDIO_INGESTION.md`, **strictly reject** all `Isometric/` assets.

### 2.2 CraftPix.net Packs (12 Packs)

All 11 CraftPix packs that include `License.txt` / `license.txt` contain the exact same 35-byte file (`sha256:0c0f673571ad...`):
```text
https://craftpix.net/file-licenses/
```
All 11 packs with `readme.txt` contain the exact same 96-byte file (`sha256:a9d59fa8f9ba...`):
```text
Font that was used for the background of the preview:
https://www.dafont.com/digital-disco.font
```
All 11 packs with `Free Assets Craftpix!.url` link to `https://craftpix.net/freebies/`.

- **Missing license file:** `craftpix-net-654184-main-characters-home-free-top-down-pixel-art-asset.zip` contains `COUPON.pdf`, `COUPON.png`, `Free Assets Craftpix!.url`, plus `PNG/`, `PSD/`, and `Tiled_files/`, with **no** `License.txt` or `readme.txt`.
- **Nested root folder:** `craftpix-net-741555-free-fantasy-restaurant-kitchen-top-down-pixel-art-tileset.zip` places its files under `Assets/`.
- **Credit recommendation (if using CraftPix assets):** `"Pixel art assets by CraftPix.net (https://craftpix.net)"` (verify whether mandatory under current `https://craftpix.net/file-licenses/`).
- **Redistribution note:** Raw `.zip` files (especially `.PSD` and unmodified `.PNG` sheets) must **not** remain publicly downloadable from a GitHub repository. Only transcoded/compiled game assets should be shipped.

### 2.3 Audio Pack (`OGG.zip`)

- **License files present:** **NONE**
- **License type:** **UNKNOWN**
- **Commercial use / Attribution / Redistribution:** **UNVERIFIED — Action required by repository owner.** Identify the original download page/source of `OGG.zip` and verify whether reverse-engineering SFX recipes into pure C99 DSP math is permitted (and remove the raw `.ogg` archive from public `origin/main` regardless).
- **Note from `docs/07_ASSET_AND_AUDIO_INGESTION.md`:** Zero raw `.ogg` files may be shipped in the runtime. Any selected SFX are strictly reference inputs for `tools/transcribe_audio.py` to generate procedural C99 DSP recipes (`src/audio/sfx_patches.c`).

---

## 3. Complete Audio Inventory (Across All 15 Packs)

Only **`OGG.zip`** contains audio files across all 15 unpacked packs (`.ogg`, `.wav`, `.mp3`, `.flac` scan):

- **Total packs containing audio:** 1 (`OGG.zip`)
- **Total audio files:** **120** `.ogg` files (**0** `.wav`, **0** `.mp3`, **0** `.flac`)
- **Total uncompressed size:** **5,629,123 bytes (5.37 MB)**
- **Format:** Ogg Vorbis (`.ogg`)

### Summary by Category (for `tools/transcribe_audio.py` C99 DSP Reverse-Engineering)

| Category Folder | File Count | Total Size | Relevance to Project Relic / Notes |
|---|---:|---:|---|
| `OGG/ambience_loops` | 5 | 2,421,956 B (2,365.2 KB) | High (`cave_drips`, `river`, `ocean_waves`); **skip** `factory`, `spaceship_hum` |
| `OGG/combat` | 12 | 261,185 B (255.1 KB) | High (`sword_swing`, `sword_hit`, `sword_clash`, `parry`, `shield_block`, `hurt`, `bow_draw`, `arrow_shoot`, `sword_unsheathe`, `body_fall`, `punch`) |
| `OGG/doors` | 8 | 289,478 B (282.7 KB) | Medium (`gate_close`, `wood_open`, `wood_close`, `knock`, `locked`, `metal_open`); **skip** `garage_open`, `slide_close` |
| `OGG/explosions` | 6 | 428,516 B (418.5 KB) | Low/Medium (`explosion_debris`, `explosion_small`, `explosion_medium` for rock shatter reference); **skip** `grenade` |
| `OGG/footsteps` | 13 | 224,452 B (219.2 KB) | High (`dirt`, `grass`, `gravel`, `leaves`, `stone`, `wood`, `sand`, `run_grass`, `run_wood`, `sneak_gravel`, `sneak_wood`, `metal`, `snow`) |
| `OGG/impacts` | 6 | 104,810 B (102.4 KB) | High (`stone_02`, `dirt_01`, `wood_01`, `metal_01`, `heavy_01` for digging/hits); **skip** `cardboard` |
| `OGG/magic` | 9 | 622,347 B (607.8 KB) | Medium (`heal_02`, `cast_01`, `charge_01`, `teleport_01`, `fireball_02`, `ice_01`, `lightning_01`, `dark_01`, `summon_01`) |
| `OGG/movement` | 9 | 133,839 B (130.7 KB) | High (`dash_01`, `roll_01`, `whoosh_01`, `climb_01`, `ladder_01`, `swim_01`, `jump_01/02`, `land_01`) |
| `OGG/pickups` | 16 | 398,472 B (389.1 KB) | High (`coin_01/02`, `gem_01`, `heart_02`, `health_01`, `key_05`, `food_01`, `potion_drink_01`, `item_01`, `unlock_06`, `level_up_01`, `star_01`, `weapon_01`, `powerup_02`, `xp_01`); **skip** `ammo_01` |
| `OGG/ui` | 19 | 285,057 B (278.4 KB) | High (`click`, `confirm`, `cancel`, `hover`, `select`, `menu_open/close`, `popup_close`, `purchase`, `tab_switch`, `toggle_on/off`, `error`, `achievement`, `countdown_tick/go`). **Per `AGENTS.md`: zero villager speech blips!** |
| `OGG/weapons` | 11 | 260,651 B (254.5 KB) | **REJECT ALL** (modern firearms/sci-fi: pistol, shotgun, rifle, SMG, laser, grenade pin, bullet impacts) |
| `OGG/world` | 6 | 198,360 B (193.7 KB) | High (`chest_open_01`, `chain_rattle_01`, `fire_whoosh_01`, `metal_clang_01`, `water_splash_01`, `water_splash_big_01`) |
| **TOTAL** | **120** | **5,629,123 B (5.37 MB)** | **All audio is SFX/ambience; 0 music tracks present.** |

### Full File Listing (`OGG.zip`)

#### `OGG/ambience_loops` (5 files — 2,421,956 bytes / 2,365.2 KB)
- `amb_cave_drips_01.ogg` (375,612 B)
- `amb_factory_01.ogg` (498,490 B)
- `amb_ocean_waves_01.ogg` (501,164 B)
- `amb_river_01.ogg` (544,293 B)
- `amb_spaceship_hum_01.ogg` (502,397 B)

#### `OGG/combat` (12 files — 261,185 bytes / 255.1 KB)
- `combat_arrow_shoot_01.ogg` (20,690 B)
- `combat_body_fall_01.ogg` (15,818 B)
- `combat_bow_draw_01.ogg` (45,275 B)
- `combat_hurt_01.ogg` (13,605 B)
- `combat_parry_01.ogg` (29,406 B)
- `combat_punch_01.ogg` (13,176 B)
- `combat_shield_block_metal_01.ogg` (20,602 B)
- `combat_swing_heavy_06.ogg` (15,205 B)
- `combat_swing_light_01.ogg` (11,984 B)
- `combat_sword_clash_01.ogg` (33,767 B)
- `combat_sword_hit_01.ogg` (14,662 B)
- `combat_sword_unsheathe_01.ogg` (26,995 B)

#### `OGG/doors` (8 files — 289,478 bytes / 282.7 KB)
- `door_garage_open_01.ogg` (84,167 B)
- `door_gate_close_01.ogg` (60,106 B)
- `door_knock_01.ogg` (18,387 B)
- `door_locked_01.ogg` (14,641 B)
- `door_metal_open_01.ogg` (36,311 B)
- `door_slide_close_01.ogg` (25,969 B)
- `door_wood_close_01.ogg` (20,380 B)
- `door_wood_open_01.ogg` (29,517 B)

#### `OGG/explosions` (6 files — 428,516 bytes / 418.5 KB)
- `explosion_debris_01.ogg` (86,695 B)
- `explosion_distant_01.ogg` (74,786 B)
- `explosion_grenade_01.ogg` (64,599 B)
- `explosion_large_01.ogg` (98,449 B)
- `explosion_medium_02.ogg` (66,172 B)
- `explosion_small_01.ogg` (37,815 B)

#### `OGG/footsteps` (13 files — 224,452 bytes / 219.2 KB)
- `footstep_dirt_01.ogg` (17,648 B)
- `footstep_grass_01.ogg` (20,715 B)
- `footstep_gravel_01.ogg` (22,337 B)
- `footstep_leaves_01.ogg` (17,864 B)
- `footstep_metal_01.ogg` (15,410 B)
- `footstep_run_grass_01.ogg` (17,885 B)
- `footstep_run_wood_01.ogg` (12,218 B)
- `footstep_sand_01.ogg` (21,316 B)
- `footstep_sneak_gravel_01.ogg` (24,870 B)
- `footstep_sneak_wood_01.ogg` (13,569 B)
- `footstep_snow_01.ogg` (17,473 B)
- `footstep_stone_01.ogg` (11,249 B)
- `footstep_wood_01.ogg` (11,898 B)

#### `OGG/impacts` (6 files — 104,810 bytes / 102.4 KB)
- `impact_cardboard_01.ogg` (10,765 B)
- `impact_dirt_01.ogg` (20,229 B)
- `impact_heavy_01.ogg` (17,706 B)
- `impact_metal_01.ogg` (23,822 B)
- `impact_stone_02.ogg` (15,781 B)
- `impact_wood_01.ogg` (16,507 B)

#### `OGG/magic` (9 files — 622,347 bytes / 607.8 KB)
- `magic_cast_01.ogg` (65,165 B)
- `magic_charge_01.ogg` (84,704 B)
- `magic_dark_01.ogg` (69,567 B)
- `magic_fireball_02.ogg` (51,110 B)
- `magic_heal_02.ogg` (94,719 B)
- `magic_ice_01.ogg` (47,056 B)
- `magic_lightning_01.ogg` (61,510 B)
- `magic_summon_01.ogg` (82,311 B)
- `magic_teleport_01.ogg` (66,205 B)

#### `OGG/movement` (9 files — 133,839 bytes / 130.7 KB)
- `move_climb_01.ogg` (10,048 B)
- `move_dash_01.ogg` (13,190 B)
- `move_jump_01.ogg` (12,483 B)
- `move_jump_02.ogg` (11,523 B)
- `move_ladder_01.ogg` (14,895 B)
- `move_land_01.ogg` (19,303 B)
- `move_roll_01.ogg` (18,454 B)
- `move_swim_01.ogg` (20,987 B)
- `move_whoosh_01.ogg` (12,956 B)

#### `OGG/pickups` (16 files — 398,472 bytes / 389.1 KB)
- `level_up_01.ogg` (59,444 B)
- `pickup_ammo_01.ogg` (15,800 B)
- `pickup_coin_01.ogg` (20,553 B)
- `pickup_coin_02.ogg` (21,484 B)
- `pickup_food_01.ogg` (16,633 B)
- `pickup_gem_01.ogg` (44,369 B)
- `pickup_health_01.ogg` (34,720 B)
- `pickup_heart_02.ogg` (18,676 B)
- `pickup_item_01.ogg` (13,938 B)
- `pickup_key_05.ogg` (16,054 B)
- `pickup_potion_drink_01.ogg` (21,152 B)
- `pickup_powerup_02.ogg` (31,412 B)
- `pickup_star_01.ogg` (33,582 B)
- `pickup_weapon_01.ogg` (10,008 B)
- `pickup_xp_01.ogg` (18,493 B)
- `unlock_06.ogg` (22,154 B)

#### `OGG/ui` (19 files — 285,057 bytes / 278.4 KB)
- `ui_achievement_02.ogg` (63,259 B)
- `ui_cancel_01.ogg` (12,827 B)
- `ui_cancel_02.ogg` (12,592 B)
- `ui_click_01.ogg` (6,732 B)
- `ui_click_02.ogg` (6,578 B)
- `ui_confirm_01.ogg` (22,385 B)
- `ui_confirm_02.ogg` (23,253 B)
- `ui_countdown_go_01.ogg` (14,742 B)
- `ui_countdown_tick_01.ogg` (11,279 B)
- `ui_error_01.ogg` (11,526 B)
- `ui_hover_01.ogg` (7,183 B)
- `ui_menu_close_02.ogg` (15,456 B)
- `ui_menu_open_02.ogg` (16,064 B)
- `ui_popup_close_01.ogg` (11,821 B)
- `ui_purchase_01.ogg` (17,722 B)
- `ui_select_01.ogg` (9,289 B)
- `ui_tab_switch_01.ogg` (8,728 B)
- `ui_toggle_off_01.ogg` (6,883 B)
- `ui_toggle_on_01.ogg` (6,738 B)

#### `OGG/weapons` (11 files — 260,651 bytes / 254.5 KB) — *REJECT (Modern/Sci-Fi)*
- `bullet_impact_flesh_01.ogg` (13,932 B)
- `bullet_impact_metal_01.ogg` (15,090 B)
- `weapon_grenade_pin_01.ogg` (12,009 B)
- `weapon_laser_02.ogg` (20,468 B)
- `weapon_pistol_01.ogg` (28,840 B)
- `weapon_reload_01.ogg` (24,553 B)
- `weapon_ricochet_01.ogg` (18,513 B)
- `weapon_rifle_burst_01.ogg` (30,821 B)
- `weapon_shotgun_02.ogg` (40,384 B)
- `weapon_smg_01.ogg` (23,427 B)
- `weapon_smg_burst_01.ogg` (32,614 B)

#### `OGG/world` (6 files — 198,360 bytes / 193.7 KB)
- `chain_rattle_01.ogg` (33,591 B)
- `chest_open_01.ogg` (26,108 B)
- `fire_whoosh_01.ogg` (34,956 B)
- `metal_clang_01.ogg` (56,050 B)
- `water_splash_01.ogg` (19,332 B)
- `water_splash_big_01.ogg` (28,323 B)
