# Zaid Asim — Missing Assets & Temporary Pack Mappings (`builds/v5/`)

This document tracks every game role in **Zaid Asim** (`Stormofkings`) that does not yet have an exact 1:1 sprite in the 15 installed zip packs (after rejecting all `Isometric/` folders, `neon_flicker/`, `thrusters/`, and promo banners).

## 1. Roles Using Closest Real Pack Sprite (Temporary Mapping)

| Game Role | Asset ID / Slot | Missing Exact Type | Temporary Real Pack Mapping | Notes |
|---|---|---|---|---|
| **Ruin Scarab** | `ASSET_MOB_SCARAB` | Scarab beetle (16×16, 4-dir) | `Lantern_Gate/.../cave_spider/strips/` (32×32 → 16×16 NN) | Crisp multi-frame crawler (`M1` on candidate sheet). |
| **Cave Bat** | `ASSET_MOB_BAT` | Cave bat (16×16 flyer) | `Lantern_Gate/.../gargoyle/strips/` (16×16 native) | Native 16×16 winged flyer (`M2` on candidate sheet). |
| **Village Soup Pot** | `ASSET_TILE_SOUP_POT` | Outdoor wooden cauldron hearth | `Lantern_Gate/.../objects/animated/cauldron_strip.png` (16×16, 4f) | Drop-in animated bubbling cauldron (`M3` on candidate sheet). |
| **Wall Torch / Brazier** | `ASSET_TILE_TORCH` | Tall standing village lamp | `Lantern_Gate/.../objects/animated/brazier_strip.png` (16×16, 4f) | Animated warm flame with transparent bg (`M4` on candidate sheet). |

## 2. Roles Requiring Modular / Procedural Assets (No Direct Sheet in Packs)

| Game Role | Asset ID / Slot | Reason Missing from Packs | Current Strategy |
|---|---|---|---|
| **Modular Hair Overlays (12 styles)** | `ASSET_HAIR_0..11` | Packs bake hair onto character bodies; zero standalone hair-only strips. | Keep modular 16×24 hair overlays until owner picks base Hero (`P1`–`P3`) & locks customization layer strategy. |
| **Modular Cloak Overlays (6 styles)** | `ASSET_CLOAK_0..5` | Zero standalone cloak-only strips in packs. | Keep modular 16×24 cloak overlays. |
| **48-Frame Sword Smear Arcs (T1–T4, C1–C3)** | `ASSET_SWORD_T1..T4*` | Packs only contain static 16×16 item icons (`sword_iron.png`, etc.). | Keep crisp procedural 48-frame directional smear arcs (`32×32`) for 60 FPS combat feel. |
| **48-Frame Pickaxe Swings (T1–T4)** | `ASSET_PICK_T1..T4` | Zero directional pickaxe swing sheets in packs. | Keep procedural 48-frame directional swings (`32×32`). |
| **5×7 ASCII Bitmap Font** | `ASSET_FONT_5X7` | UI packs contain stylized word decals (`Text1.png`/`Text2.png`), not a monospaced ASCII 5×7 font. | Keep exact 640-byte ROM `k_font_5x7[128][5]`. |
| **Village Gym Guardians (5 Bosses)** | Deferred to `builds/v6/` | No bespoke multi-phase boss sheets matching all 5 designs. | Candidate pool: `skeleton_warrior`, `goblin`, `giant_rat`, `Slime2/3`, `Vampires1..3` (32×32 / 64×64). |
| **Named Villagers (20 unique)** | Waiting on owner selection | Workshop (`V1–V3`) & Kitchen (`V4–V9`) cover ~9 unique villagers; fewer than 20 distinct 4-dir sheets. | Combine owner-selected pack sprites with palette-swapped modular villagers so all 20 remain distinct. |
| **Ambient Villagers (12)** | Waiting on owner selection | Same as above. | Reuse selected pack archetypes + varied clothing/hair palettes. |

## 3. Audio Packs (`OGG.zip`)
- Contains `120` `.ogg` SFX & ambience files; **`0` music tracks**.
- Zero `.ogg` files ship at runtime (Rule 17 / `docs/03_SYNTH_SPEC.md`). All music and SFX remain 100% procedural fixed-point C99 DSP inside `src/audio/mod_audio.c`.

## 4. Candidate Selection Needed Before Final `builds/v5/` Pack
Please pick from `build/ingestion_audit/v5_character_and_house_candidates.png`:
- **Hero (`P1`–`P3`):** `P1` (`ranger`), `P2` (`spellblade`), `P3` (`warden`), or keep modular hero?
- **Villagers (`V1`–`V10`):** Which to map for Blacksmith, Soup Chef, and villagers?
  - **WARNING — `Master_Idle_without_shadow.png` (`V1`):** Do **NOT** use the raw `48×80` cell crop for Bram the Blacksmith; the sheet has a workbench, jars, and bed baked directly into the cell. Re-slice the character tightly or use a redrawn/clean villager sprite in `builds/v6/`.
- **Houses (`H1`–`H4`):** `H1` (`Home exterior.png`), `H2` (`house_details.png`), `H3` (`Workshop Exterior_house.png`), `H4` (`Walls_street.png`)?
