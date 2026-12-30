# Zaid Asim — Design Pivot & Critical Bug Roadmap (`v7+`)

**Recorded (UTC):** 2026-12-30  
**Source:** Direct user playtest feedback on `builds/v6/` (`d56b969`).

---

## 1. Confirmed Standing Design Pivots (Save Into Future Specs!)
1. **NO Party / Recruit System:** Remove villager party-following completely. Villagers are living townspeople (pass-through collision, rich cycling dialogue, shopkeepers, craftspeople) — NOT party followers.
2. **Dungeon NPC Miners (NOT Party Members):** Add independent random NPC miners inside dungeons who actively mine rock/earth tiles:
   - When an NPC miner digs a tile, **gems do NOT drop/spawn** from that tile.
   - Miners do **NOT** open chests and do **NOT** kill mobs.
3. **Dungeon Hideout Barrels:** Add interactive barrel hideouts inside dungeons. Players can step/hide inside a barrel; when mobs are outside detection range, the player can **safely heal and use food/potions** bought from village shops.
4. **Expanded Village Economy & Enterable Buildings:**
   - **Player Home** (separate enterable room — Bed for heal/save + **Customization Mirror** moved OUT of the village road!).
   - **Community Center** (dedicated village building/landmark).
   - **Blacksmith Shop Menu** (NOT single A-press auto-upgrade! Full menu with Damage upgrades, Weapon crafting, Pickaxe mining speed, Armor/Defense customization).
   - **Soup / Dinner Pavilion Menu** (actual food/dinner dishes, eating heals & grants buffs).
   - **Wizard / Arcane Shop Menu** (upgrade Max Health, Strength/ATK, Stamina/Defense).
5. **Much Larger Dialogue Pools:** Expand villagers far beyond 3–4 repeating lines (target 8–12+ unique lines per villager; optional simple dictionary/token compression if ROM ever grows — plain ASCII text already costs only ~8 KB for 116 lines!).
6. **True Pack Character Sprites:** User still wants real artist-drawn character sprites from `raw_packs/` (properly re-sliced with clean transparent backgrounds and zero baked furniture — see `Master_Idle` warning in `docs/MISSING_ASSETS.md`).

---

## 2. Critical Bugs Reported in `builds/v6/` (Being Fixed Now)
1. **Player / NPCs / Mobs disappearing near objects:** Diagnosing `DrawItem` / `FrameScratchArena` capacity & Y-sort overflow in `src/gfx/render_sw_4bpp.c`.
2. **Bridge Z-axis & visual polish:** Character going inside/under the bridge; bridge needs crisp side rails/posts and clean `z=1` actor layering.
3. **Villagers solid:** Must be pass-through so players never get stuck on NPCs.
4. **Party system removed:** Cleanly strip `assigned_owner` recruiting from `src/core/mod_sim.c`.
5. **Dungeon balance / instant death:** Increase starting HP resilience, verify `POST_HIT_IFRAMES_TICKS` + knockback prevent rapid hits.
6. **Dash feel:** Reduce cooldown & make `BTN_DASH` / double-tap snappy.
7. **Misplaced trees / customization mirror in middle of road:** Fix `rsw_draw_tall_prop_rpak` anchor alignment & remove stray road `TILE_MIRROR`s in next map pass.

---

## 3. Exact Next Steps for Resuming Agent (`v7` → `v8`)
1. Verify and push the immediate `v7` bugfix patch (invisibility root-cause fix, bridge railings & Z-axis fix, pass-through villagers, party removal, dash & HP balance).
2. Clean up `assets_src/maps/village.json`:
   - Remove stray `TILE_MIRROR` tiles from roads/outdoors.
   - Add enterable `ROOM_ID_HOME` (with Bed + Mirror) and `ROOM_ID_COMMUNITY` interiors + clean doorway portals.
   - Straighten tree/house alignments so every building entrance, path, and tree sits cleanly.
3. Build real shop UI menus (Blacksmith customization/stats, Soup/Dinner Pavilion, Wizard HP/Strength upgrades) + inventory food/potion items.
4. Add Dungeon NPC Miners (no gems on miner-dug rock, no chests, no combat) + Dungeon Hideout Barrels (stealth + heal/use items when mobs are out of range).
5. Expand `src/core/npc_data.c` to 8–12+ unique dialogue lines per villager (250–350+ lines, ~20–25 KB ROM, zero RAM cost).
6. Visually inspect screenshots of every room (Village, Home, Community Center, Bridge, Dungeon, Hideout Barrel, Shop Menu) before pushing `builds/v7/`.

---

## 4. Final Handoff Snapshot (2026-12-30 — 3% Usage Remaining)

### Completed & Applied Just Before Handoff
- **Automatic 1-heart (`+2 HP`) HP regeneration** added in `src/core/mod_sim.c` (`300` ticks = 5 s safe rooms, `540` ticks = 9 s dungeon).
- **All 6 former companions converted to `NPC_CAT_TOWNSFOLK`** in `src/core/npc_data.c` (all keep their 5-stop daily schedules).
- **Classic Zelda display names updated** in `src/core/npc_data.c`: `Nani Tara → Martha`, `Rohan → Aldric`, `Yuki → Rowan`, `Kavi → Corin`, `Meera → Elara` (+ Fenn dialogue reference).
- **Confirmed Room Status:** Only 4 rooms currently exist (`ROOM_ID_VILLAGE`, `ROOM_ID_DUNGEON_F1`, `ROOM_ID_TEMPLE`, `ROOM_ID_GYM`). **Player Home (`ROOM_ID_HOME`) and Community Center (`ROOM_ID_COMMUNITY`) do NOT exist yet** — all 11 cottage doors in `village.json` are currently unlinked.

### Confirmed Dog, Cat & Farm Animal Assets Ready in `build/raw_unpacked/`
- **Cat:** `craftpix-net-654184-main-characters-home-free-top-down-pixel-art-asset/PNG/cat_animation.png`
- **Farm Animals (`Without_shadow/`):** `craftpix-net-291971-free-top-down-animals-farm-pixel-art-sprites/PNG/Without_shadow/` — **`Bull`, `Sheep`, `Piglet`, `Rooster`, `Chick`** (+ matching separate shadows).
- **Dog (in Kitchen pack, check `MISSING_ASSETS.md`):** `craftpix-net-741555-free-fantasy-restaurant-kitchen-top-down-pixel-art-tileset/Assets/PNG/Dog_n_char_idle.png` (top row = standalone dog; lower rows have human+dog).

### Exact Next-Session Action Plan (Recommended: **High** Tier for Big Wave!)
1. **Enterable Player Home (`ROOM_ID_HOME`) + Community Center (`ROOM_ID_COMMUNITY`) + Village Barn:**
   - Add `ROOM_ID_HOME` (Bed for heal/save + **Customization Mirror** moved OUT of roads!), `ROOM_ID_COMMUNITY`, and a cozy **Barn & animal pasture** in `village.json`.
   - Transcode & spawn the **Dog, Cat, Bull, Sheep, Piglet, Rooster, Chick** into the village pasture/barn with calm idle/wander animations.
2. **Dungeon NPC Miners & Hideout Barrels (High Tier):**
   - Independent NPC miners in dungeons that dig rock (gems do NOT drop from miner-dug rock; miners do NOT open chests or fight mobs).
   - Interactive **Hideout Barrels** in dungeons where players hide from out-of-range mobs to safely heal and use shop items.
3. **Full Shop Menus & Economy (Medium Tier):**
   - **Blacksmith** (damage, weapon tier, pickaxe speed, armor/defense customization menu — not single A-press!).
   - **Soup / Dinner Pavilion** (food/meal menu, buffs, portable items).
   - **Wizard / Arcane Shop** (upgrade max health, strength, stamina).
4. **Expanded Dialogues & Real Pack Character Sprites:**
   - Expand villager dialogues to **8–12+ unique lines each** (250–350+ lines; ~20–25 KB ROM, zero RAM cost).
   - Re-slice clean pack character sprites (remember `Master_Idle_without_shadow.png` has baked furniture — see `docs/MISSING_ASSETS.md`).
5. **Visual Polish Pass:** Rebuild `builds/v8/` WASM, run `make audit && make test && make san`, visually inspect every room screenshot, and push to `origin/main`.
