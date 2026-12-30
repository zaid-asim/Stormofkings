# Session 007 — `builds/v8/` Release (Hero Remake, Home, Community Center, Shops, Fishing, Lava, Barrels & Miners)

Date: 2026-12-30 (UTC)
Repo: `zaid-asim/Stormofkings` (`main`)

## Verbatim User Prompt

> So I was saying, can you also remake the character once again? The character should look more cool, and previously you just made it like Zelda's green or something like that, but no, I want him to look good, to look like a character with feelings, like breathing animations, like all focus on the animations, the animation frames, and etc., whatever thing we can crunch in him. Make the animations like ideally, like he is just, and also dying animation, and also other animations, walking, running, dash, and etc. things, VFX, like effects like some effects, and also yeah, continue with this player home, community center, barn, animal shop, and new and hideout barrels, dungeon, NPC miners, and also fix the village a little bit because the village looks completely terrible right now, and even the dungeons are so simple, like there are no things in it, maybe some like lava there, water, or some other things. And also activities are also limited, like maybe add a fishing, like we don't literally get fishes, like we earn gems through fishing, every fish is worth some kind of and make like a fishing mini-game type of thing, and etc. things you can plan here and there. Should make the game feel like complete. There is some like a person sitting in the cart, some kind of traveling cart, wagon, wagon, or what they say. Yeah, so there he must be sitting potions or something like that, relatively cheaper than that of the market, and there should be a market too, a community center, and some other, some homes we can visit, and yeah. So let's go.

## Engineering Deliverables Completed in `builds/v8/`

- **Expressive Hero v8 Remake** (`tools/remake_hero_v8.py`, `assets_src/palettes/master_palettes.json` bank 5, `assets_src/tier1_16px/body_{std,tall}.{idx,png}`, `docs/media/v8_hero_anim_6x.png`): Storm-navy / royal cobalt coat, bronze pauldron, burnished chestnut boots, gold buckle (zero Link green), 16-frame breath/blink/scarf-lag idle, 8-pose stride walk, locked `(8, 22)` anchor.
- **Enterable Rooms & Village Overhaul** (`tools/map_compiler.py`, `assets_src/maps/{home,community,village,dungeon_f1}.json`, `src/core/world_maps.{h,c}`):
  - `ROOM_ID_HOME = 4` (`16×12`, Bed + Customization Mirror).
  - `ROOM_ID_COMMUNITY = 5` (`20×14`, pillars, braziers, notice signpost, soup pots, barrels).
  - Removed 5 stray road `TILE_MIRROR`s in Village, linked Home & Community Center portals, added `TILE_WAGON` (Traveling Merchant Wagon).
  - Dungeon F1 enriched with 24 `TILE_LAVA` cells (4 glowing pools), 12 `TILE_WATER` cells (2 pools), 8 `TILE_BARREL` hideout barrels, and 3 `ACTOR_MINER` spawns.
- **Simulation & UI** (`src/core/engine_types.h`, `src/core/mod_sim.c`, `src/gfx/render_sw_4bpp.c`):
  - `APP_MODE_SHOP` with stone-framed menus for Bram's Blacksmith, Soup Pavilion, Arcane Shrine, and Traveling Merchant Wagon.
  - `APP_MODE_FISHING` timing mini-game beside Village river (`Minnow 5g`, `Silver Perch 12g`, `Golden Carp 25g`, `Relic Koi 50g`).
  - `TILE_BARREL` hides player (`AFLAG_HIDDEN`), clears Stalker aggro, boosts passive regen (3× faster), auto-unhides on step.
  - `TILE_BED` restores full HP and saves A/B slots cleanly without skipping the day.
  - `ACTOR_MINER` wanders & digs rock independently (zero gem drops, no chests, no combat; skipped by sword checks).
  - Custom pixel art for `TILE_WOOD_FLOOR`, animated `TILE_LAVA`, `TILE_BARREL`, `TILE_BED`, `TILE_WAGON`, and headlamp `ACTOR_MINER`.
- **Verification**:
  - `make audit`: PASS (zero forbidden symbols in `src/core/` & `src/audio/`).
  - `rpak_packer`: `builds/v8/assets_tier1.rpak` = `132,731 B` (`129.62 KB`), `88` assets, `2,807` frames (`1,155` unique blobs, `1,652` deduped).
  - `make test` & `make san` (ASan + UBSan): `ALL UNIT TESTS PASSED`.
  - Struct sizes: `TileCell = 4 B`, `Actor = 48 B`, `PlayerCustomization = 8 B`, `RoomInstance = 744 B`, `AudioCmd = 8 B`, `AudioVisSync = 8 B`, `ARENA_TOTAL_TIER1_BYTES = 358,400 B`.
  - `make previews BUILD_VER=v8` & `make wasm BUILD_VER=v8`: `builds/v8/` = `536 KB` (`zaid_asim.wasm` = `328 KB`, `zaid_asim.js` = `40 KB`, `assets_tier1.rpak` = `130 KB`, `index.html` = `35 KB`).
  - Visual audit: inspected `docs/media/{title,customize,village,split4}.png` (2× nearest-neighbor).
