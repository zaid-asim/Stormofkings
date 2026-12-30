# Session 009 — `builds/v10/` Release (All Animals Removed, Tree Shadows Removed, Relic Shrine Turn-In, Signboard Quests & Named Blacksmith Gear)

Date: 2026-12-30 (UTC)
Repo: `zaid-asim/Stormofkings` (`main`)

## Verbatim User Prompts

1. > Continue implement that too
2. > Remove all animals from our plan immediately
3. > Remove all animals in game immediately
4. > Remove all shadows of trees

## Engineering Deliverables Completed in `builds/v10/`
- **All Animals Removed:** Completely stripped `ACTOR_ANIMAL`, all `ANIMAL_*` subtypes (`SHEEP`, `BULL`, `ROOSTER`, `CHICK`, `PIGLET`, `DOG`, `CAT`, `HORSE`), `riding_mask`, horse mount/dismount, animal roaming AI, animal spawns, and animal rendering from `src/core/engine_types.h`, `src/core/mod_sim.c`, and `src/gfx/render_sw_4bpp.c`. Lowered `MAX_ENEMIES` to `32U`.
- **All Tree Shadows Removed:** Removed ground cast shadows under `TILE_TREE` in both `rsw_draw_tall_prop_rpak()` and fallback `rsw_draw_tall_prop()` (`src/gfx/render_sw_4bpp.c`).
- **Relic Shrine Turn-In (`relic_count`):** Collecting buried Dungeon Relics (`loot` kind `1U`) increments `ctx->relic_count`. Offering **3 Relics** at Elder Vael's **Arcane Shrine** (`shop_kind == 3`, option `OFFER 3 RELICS`) awards **`+1 Max Heart Container`** and **`+100 Gems`**. (Heart Shards continue to auto-fuse 4 → `+1 Max Heart`.)
- **Signboard Quest Board (`quest_kind`, `quest_progress`, `quest_goal`, `quest_reward`):** Interacting with Village `TILE_SIGNPOST`s assigns/tracks tasks (`Dig 5 dungeon rocks`, `Defeat 3 dungeon mobs`, `Catch 2 river fish`).
- **Named Blacksmith Gear with Live Prices:** Bram's Blacksmith menu (`rsw_render_shop_overlay()`) now shows named upgrades and real gem costs (`IRON SWORD`, `KNIGHT BLADE`, `RELIC BLADE`, `IRON PICK`, `STEEL PICK`, `SUN PICK`, `LEATHER MAIL`, `STEEL PLATE`, `AEGIS GUARD` — `150G / 450G / 1200G`).

## Verification Gates (All Exit 0)
- `make audit`: `PASS: zero forbidden symbols`
- `make test` & `make san` (ASan/UBSan): `ALL UNIT TESTS PASSED` (`TileCell = 4 B`, `Actor = 48 B`, `RoomInstance = 744 B`, `ARENA_TOTAL_TIER1_BYTES = 358,400 B`)
- `make previews BUILD_VER=v10` & `make wasm BUILD_VER=v10`: `builds/v10/` = `580 KB` (`zaid_asim.wasm` = `358 KB`, `zaid_asim.js` = `40 KB`, `assets_tier1.rpak` = `130 KB`, `index.html` = `45 KB`)
- Visually inspected `docs/media/village.png` & `docs/media/split4.png` — confirmed zero animals and zero tree shadows.
