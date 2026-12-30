# Project Relic (Storm of Kings) — Missing Assets & Pack Coverage Audit

**Status:** v1.0 — Deep Candidate Audit of All 14 Visual Packs  
**Visual Reference:** `build/ingestion_audit/v5_character_and_house_candidates.png` (`1920×2901`, original PNG colors, nearest-neighbor zoom, gitignored)  
**Source Dir Audited:** `build/raw_unpacked/` (`OGG/` audio pack excluded; ALL `Isometric/` folders strictly skipped per `AGENTS.md` & `docs/INGESTION_PLAN.md`)  
**Total Candidates Cataloged on Contact Sheet:** **70** (`P`: 4 | `V`: 20 | `H`: 12 | `T`: 16 | `M`: 18)

---

## 1. What IS Well Covered Right Now (Ready to Ingest)

The 14 unpacked visual packs already cover the **core dungeon loop**, **bright village foundation**, **primary buildings**, and **a strong starter cast of NPCs and farm animals**:

### A. Player / Hero Candidates (`P1`–`P4`)
| ID | Source Pack & Sprite | Native Grid | Coverage Notes |
|---|---|---|---|
| `P1` | `Lantern_Gate_Free_v3.4/.../2D_TopDown/characters/ranger/strips/` | `16×16` | Complete 4-dir `idle`, `walk`, `attack`, `hurt`, `death` strips. Best classic Zelda-like green tunic silhouette. |
| `P2` | `Lantern_Gate_Free_v3.4/.../2D_TopDown/characters/spellblade/strips/` | `16×16` | Complete 4-dir `idle`, `walk`, `attack`, `hurt`, `death`. Great P2 or alternate hero archetype. |
| `P3` | `Lantern_Gate_Free_v3.4/.../2D_TopDown/characters/warden/strips/` | `16×16` | Complete 4-dir `idle`, `walk`, `attack`, `hurt`, `death`. Armored silhouette; great P3/P4 or guard. |
| `P4` | `Lantern_Gate_Free_v3.4/.../2D_TopDown/characters/ranger/portrait_4x.png` | `64×64` | Portrait reference (useful for HUD/dialogue cards on Tier 2/3). |

### B. Villagers, NPCs & Village Animals (`V1`–`V20`)
| ID | Source Pack & Sprite | Native BBox | Role Fit |
|---|---|---|---|
| `V1`–`V2` | `glassblowers-workshop/PNG/Master_Idle_without_shadow.png`, `Master_without_shadow.png` | `50×43`–`50×60` | Elder craftsman / Master Blacksmith or Glassblower (multi-row idle + work anims). |
| `V3` | `glassblowers-workshop/PNG/Customer_without_shadow.png` | `19×24` | Clean townswoman/customer sprite — instant village NPC! |
| `V4` | `glassblowers-workshop/PNG/Seller.png` | `15×21` | Merchant/shopkeeper sprite — fits Blacksmith/Stall counter. |
| `V5`–`V7` | `fantasy-restaurant-kitchen/Assets/PNG/Cook1.png`, `Cook2.png` | `13×24`–`14×26` | Soup Pavilion cooks (front/back views available on `Cook1`). |
| `V8`–`V9` | `fantasy-restaurant-kitchen/Assets/PNG/chef_cooking.png`, `chef_rat.png` | `21×31`–`21×33` | Animated chef cooking + quirky rat chef. |
| `V10`–`V12` | `fantasy-restaurant-kitchen/Assets/PNG/Drinker1.png`, `Drinker2.png`, `Drinker3.png` | `16×22`–`20×26` | **3 distinct townspeople** (purple-haired woman, bearded villager, dark-haired woman). |
| `V13` | `fantasy-restaurant-kitchen/Assets/PNG/Orc_working.png` | `21×31` | Tavern/forge worker NPC (palette-shiftable if human tone preferred). |
| `V14` | `fantasy-restaurant-kitchen/Assets/PNG/Dog_n_char_idle.png` (top row) | `18×21` | Village dog! (Additional human+dog frames live in lower rows of the same sheet.) |
| `V15`–`V19` | `animals-farm-pixel-art-sprites/PNG/Without_shadow/` (`Bull`, `Sheep`, `Piglet`, `Rooster`, `Chick`) | `7×9`–`21×22` | Full 4-dir shadow-free farm animal set (plus `Calf`, `Lamb`, `Turkey` not shown on sheet). |
| `V20` | `main-characters-home/PNG/cat_animation.png` | `~16×16` | Animated village cat (select awake rows lower down the sheet). |

<<<<<<< HEAD
### C. Houses, Buildings, Roofs, Doors & Stalls (`H1`–`H12`)
| ID | Source Pack & Sprite | Size | Role Fit |
|---|---|---|---|
| `H1`–`H2` | `glassblowers-workshop/PNG/Exterior_house.png` | `255×196` + `133×184` | Gorgeous sunlit timber-and-blue-shingle workshop cottage + side wing/awning. |
| `H3` | `main-characters-home/PNG/exterior.png` (top block) | `238×200` | Warm red-roof medieval hero house! *(Note: `H4` mid block of `exterior.png` is actually village hedges, bushes, and greenery — great for `T*` nature!)* |
| `H5` | `glassblowers-workshop/PNG/Forge.png` | `45×78` | Animated glowing furnace/forge — ideal Blacksmith centerpiece. |
| `H6`–`H7` | `fantasy-restaurant-kitchen/Assets/PNG/Oven.png`, `Cooker.png` | `60×98`, `20×22` | Animated kitchen oven & simmering stove for the Soup Pavilion. |
| `H8` | `main-characters-home/PNG/house_details.png` | `128×124` | Shutters, signs, barrels, chimney/window details. |
| `H9`–`H11` | `Lantern_Gate/.../tiles/16/door_{arch,wood,locked}.png` | `16×16` | Temple arch door, wooden village door, locked Gym/Vault door. |
| `H12` | `glassblowers-workshop/PNG/Walls_street.png` | `69×80` | Exterior stone/timber street walls. |

### D. Bright Village Terrain & Nature (`T1`–`T16`)
- **Ground & Roads:** Sunlit grass (`T1`: `Ground_grass.png`), sandy dirt road (`T2`: `Road1_grass.png`), stone brick road (`T3`: `Road2_grass.png`), slate cobble (`T4`: `Road3_grass.png`), plus `Road4_grass`/`Road5_grass`.
- **Flora & Details:** Wildflower/grass tufts (`T5`), animated lush trees (`T9`), flowering bushes (`T10`–`T12`), plain bush (`T13`), autumn bush (`T14`), fern (`T15`), signpost (`T16`).
- **Water & Bridges:** Wooden bridge tileset (`T6`: `Bridges.png`, `656×672`), animated water edges (`T7`: `Water_animation.png`, `688×192`), and crisp 4-frame `16×16` water strip (`T8`: `water_strip.png`).

### E. Dungeon Mobs, Stalkers, Props & FX (`M1`–`M18`)
- **Stalkers (All 3):** `craftpix-net-208004-free-vampire` provides `Vampires1` (`M8`), `Vampires2`, `Vampires3` — complete 4-dir Idle/Walk/Run/Attack/Hurt/Death without shadows!
- **Dungeon Mobs:** `Slime1` (`M9`, plus `Slime2`/`Slime3`), `LG cave_slime` (`M4`), `LG bone_walker` (`M3`), `LG cave_spider` (`M1` — great Scarab substitute after 2× NN downsample), `LG gargoyle` (`M2` — great winged Bat substitute).
- **Bonus Gym/Tier 2 Mobs:** `LG goblin` (`M5`), `LG giant_rat` (`M6`), `LG skeleton_warrior` (`M7`) — all native `32×32`!
- **Props:** `LG cauldron_strip.png` (`M10`, instant 4-frame Soup Pot!), `Kitchen pot.png` (`M11`), `LG brazier_strip.png` (`M12`), `LG chest_royal.png` (`M13`), plus dungeon traps/pedestals in `free-pixel-art-dungeon-objects-asset-pack`.
- **2D_TopDown FX:** Hit sparks (`M14`), rock crumble dust (`M15`), torch flame (`M16`), soup steam/smoke (`M17`), defeat pop (`M18`), rising embers, water splash, heal rise, sparkle twinkle (all strictly from `2D_TopDown/`).
- **UI & Icons:** 135 unique `16×16` + 120 `32×32` fantasy icons (`craftpix-net-994534`) + RPG UI panels/buttons (`craftpix-net-255216`).

---

## 2. Exact Missing Assets (What Still Lacks a Dedicated Sprite/Pack)

These roles are **NOT** covered (or only partially covered) by the current 14 visual packs and currently rely on `KEEP_PROCEDURAL` C99 generators, palette swaps, or proxies.

### Priority P0 — High-Impact Core Experience Gaps

| Role / Asset Slot | Current Gap | Spec Requirement (`docs/04_ART_AND_ANIM.md`) |
|---|---|---|
| **1. Modular Villager Hair & Hats (`ASSET_HAIR_0..11`) & Cloaks (`ASSET_CLOAK_0..5`)** | Zero standalone modular hair/hat/cloak overlay sheets exist in any pack. While we have ~10 static NPCs (`V1`–`V13`), **Project Relic requires 20 distinct villagers** plus player hair/tunic customization in the House Mirror. | `16×24` (Tier 1) / `32×48` (Tier 2) transparent **overlay layers** aligned to a single shared anchor `(8,22)`, 4 directions, matching idle + walk frames. |
| **2. Dedicated 4-Dir Hero Weapon & Pickaxe Swing Frames (`ASSET_SWORD_T1..T4`, `ASSET_PICK_T1..T4`)** | `Lantern_Gate` heroes (`P1`–`P3`) have `attack_*` strips, **but NO separate pickaxe/mining swing animations**, NO tiered sword visuals (Bronze/Iron/Steel/Relic), and NO separate 3-hit combo smear arc sheets (`C1/C2/C3`). | Separate tool + geometric smear arc layers (`32×32` Tier 1 canvas centered on hero) so upgrades swap cleanly without redrawing bodies. |
| **3. True Dungeon Scarab Beetle & Cave Bat (`ASSET_MOB_SCARAB`, `ASSET_MOB_BAT`)** | Currently proxied by `M1` (`cave_spider`, `32×32` — must be downsampled) and `M2` (`gargoyle`, `16×16` winged stone demon). Both are playable, but neither is an ancient temple scarab beetle or classic cave bat. | Native `16×16` (or `32×32` T2) 4-dir walk/flap strips, hard binary alpha, warm-vs-cool dungeon readability. |
| **4. Dedicated Blacksmith Anvil & Hammering Animation** | `glassblowers-workshop` gives us an amazing `Forge` (`H5`) and `Master` (`V1`–`V2`) blowing glass, **but no iron anvil prop or smith hammering sparks/animation**. | `16×16` / `32×32` anvil tile + 4-frame hammering NPC/prop animation with warm spark hits. |

### Priority P1 — Village & Dungeon Variety Gaps

| Role / Asset Slot | Current Gap | Spec Requirement |
|---|---|---|
| **5. Village Gym Arena & Boss Guardians (3+ Bosses)** | Zero dedicated multi-tile Boss/Guardian sprites exist in the 14 packs (`goblin` `M5` and `skeleton_warrior` `M7` are only `32×32` regular mobs). The **Village Gym** is strictly where all boss battles live (`AGENTS.md`). | `32×32` to `64×64` orthogonal 3/4 top-down boss sprites (e.g., Ancient Stone Golem, Temple Guardian Knight, Relic Wyrm/Beetle Queen) with idle/walk/telegraph/attack/hurt/death. |
| **6. Dedicated Dungeon Diggable Ore & Biome Wall Tiles (`Sandstone`, `Basalt`, `Obsidian`)** | `Lantern_Gate` provides great mossy/brick stone (`floor_stone_*`, `wall_brick_*`, `floor_dirt_*`), **but lacks distinct desert sandstone, volcanic basalt, obsidian crystal, and glowing embedded ore/gem vein tiles**. | `16×16` orthogonal seamless tiles (+ cracked/half-dug damage stages for pickaxe feedback!). |
| **7. Additional Unique Village Building Exteriors (Gym Hall, Relic Museum, General Store / Soup Pavilion)** | We have 2 awesome house exteriors (`H1` blue workshop cottage, `H3` red hero house). The **Village Gym** and **Soup Pavilion** still need distinct architectural silhouettes so players immediately recognize every building without reading signs. | 3/4 top-down orthogonal exteriors matching the warm timber/limestone pixel scale of `H1`/`H3` (no isometric!). |
| **8. Additional 4-Dir Walking Townsfolk (10+ Extra NPCs)** | `V3` (`Customer`), `V4` (`Seller`), and `V10`–`V12` (`Drinker1..3`) are great, **but several are single-pose tavern/shop animations rather than full 4-direction walking schedules**. | Full 4-dir idle+walk `16×24` or `16×16` NPCs (farmers, elders, scholars, kids, guards) to populate all 20 scheduled village slots. |

### Priority P2 — Polish, UI & Audio-Visual Continuity Gaps

| Role / Asset Slot | Current Gap | Spec Requirement |
|---|---|---|
| **9. Monospaced Crisp `5×7` Bitmap Font (`ASSET_FONT_5X7`)** | `craftpix-net-255216` only has decorative title words (`Text1.png`, `Text2.png`), not a clean ASCII 32–127 pixel bitmap font. | Currently `KEEP_PROCEDURAL` in C99 — works cleanly, optional upgrade only if a stylized fantasy pixel font is desired. |
| **10. Ancient Temple Weathering / Ruin Pillars & Giant Gate** | `Lantern_Gate` covers compact `16×16` doors and pillars well, **but lacks a grand multi-tile Ancient Temple Entrance Gate/Archway** (`48×48` or `64×48`) for the village's north landmark. | 3/4 top-down weathered limestone temple archway with mossy carvings and glowing rune threshold. |
| **11. Village House Mirror & Interior Furniture Variety** | `main-characters-home/PNG/Interior.png` has basic furniture, **but lacks a crisp standalone standing mirror prop** (`ASSET_TILE_MIRROR`) for character customization. | `16×16` / `16×24` framed brass/wood mirror with subtle sparkle state. |
| **12. Dedicated Pickaxe / Mining Spark & Tool-Drop Icons** | `craftpix-net-994534` has lots of swords/potions/gems, **but limited tiered mining pickaxe icons & soup bowl variants**. | `16×16` icons for Copper/Iron/Steel/Relic Pickaxes + Hearty Soup bowls. |

---

## 3. Quick Buyer / Generator Checklist for Next Asset Packs

When sourcing or generating the missing packs above, filter strictly for:
- **Perspective:** `2D Top-Down` / `3/4 Oblique` orthogonal ONLY (immediately skip anything labeled `Isometric` or `2:1`).
- **Resolution:** Native `16×16` tiles / `16×24` characters (Tier 1) or clean `32×32` (Tier 2).
- **Palette & Vibe:** Warm classic GBA Zelda / ancient limestone & hearth wood. Zero neon/cyberpunk/sci-fi.
- **Recommended Search Terms:**
  1. `"top down pixel art 16x16 blacksmith anvil hammer sprite"`
  2. `"top down pixel art modular character hair hats clothes 16x24"`
  3. `"top down pixel art fantasy boss golem knight 32x32 48x48 64x64"`
  4. `"top down pixel art bat scarab beetle dungeon enemies 16x16"`
  5. `"top down pixel art mining pickaxe swing animation"`
  6. `"top down pixel art ore veins sandstone basalt cave tileset 16x16"`
  7. `"top down pixel art medieval village buildings tavern arena guildhall"`
=======
## 4. Candidate Selection Needed Before Final `builds/v5/` Pack
Please pick from `build/ingestion_audit/v5_character_and_house_candidates.png`:
- **Hero (`P1`–`P3`):** `P1` (`ranger`), `P2` (`spellblade`), `P3` (`warden`), or keep modular hero?
- **Villagers (`V1`–`V10`):** Which to map for Blacksmith, Soup Chef, and villagers?
  - **WARNING — `Master_Idle_without_shadow.png` (`V1`):** Do **NOT** use the raw `48×80` cell crop for Bram the Blacksmith; the sheet has a workbench, jars, and bed baked directly into the cell. Re-slice the character tightly or use a redrawn/clean villager sprite in `builds/v6/`.
- **Houses (`H1`–`H4`):** `H1` (`Home exterior.png`), `H2` (`house_details.png`), `H3` (`Workshop Exterior_house.png`), `H4` (`Walls_street.png`)?
>>>>>>> e2453bacbb07fa305a0a7d3589d73ca599fdec47
