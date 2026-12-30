# Session 010 — `builds/v11/` Release (Full-Visibility Dungeons, Gym Reception + Dual Boss/PvP Arenas, 4-Player Home Beds & Private Stash Chests)

Date: 2026-12-30 (UTC)
Repo: `zaid-asim/Stormofkings` (`main`)

## Verbatim User Prompts

1. > Improve dungeons more remove eye of sight and make dungeons look great take inspiration from many games famous for having balanced dungeons plus focus on multiplayer how the mechanism gonna work multiplayer arena battle in gym like when you enter gym we enter a room where two people are sitting in like a reception there are two rooms left and write we can go to one and book a boss fight and for another a multiplayer battle with a split screen player or online or etc so also many multiplayer activity and eachplayerj has there bed in the house a seperate chest to store gems and etc things and items and some more things and activities what about restauranthavinga soup etc

2. > What about I said big village and a lot of areas in its subdivisions like what all I mentioned, remember that? Like the big big village, very big and different different areas, different different people, a lot of villagers and a lot of content in it.

3. > Implement everything. Make this a grand game with a lot of content, AAA, with a lot of things, so much fun, so much progression.

## Engineering Deliverables Completed in `builds/v11/`
- **Removed Dungeon Eye-of-Sight Darkness (`src/gfx/render_sw_4bpp.c`):** Replaced `torch_r2` fog-of-war culling and actor skips in Pass 1 & Pass 2 with balanced *Link to the Past* / *Minish Cap*-style full-room visibility (`lum = 220..255`, warm amber glow near player/braziers, zero invisible ambushers).
- **Gym Reception Lobby + Dual Arenas (`assets_src/maps/gym.json`, `src/core/mod_sim.c`):**
  - Reception counter hall splitting the Gym entrance from the **Left Boss Fight Arena** and **Right Multiplayer Split-Screen PvP Arena**.
  - Left Reception Signpost (`fx < 10`): replenishes full HP, resets stopwatch, and books/summons the next Guardian Boss.
  - Right Reception Signpost (`fx > 13`): activates Split-Screen PvP Sparring across 2–4 players (players hit each other with swords inside `x >= 13`, with hitstop, i-frames, particles, KO fanfare, and instant full HP respawn!).
- **4-Player Personal Home (`assets_src/maps/home.json`, `src/core/mod_sim.c`):** Upgraded `ROOM_ID_HOME` to 4 separate player corners — each player has their own **Bed (`TILE_BED`)** and their own **Personal Stash Chest (`TILE_CHEST_CLOSED`)** to deposit/check private banked gems (`ctx->profiles[player_idx].gems_banked`).
- **Restaurant / Soup Pavilion:** Existing `SHOP_KIND == 2` Soup Pavilion provides 4 warm dining buffs (`Spiced Root Soup`, `Whisper-Herb Broth`, `Hearty Grain Stew` armor reduction, `Swift-Ginger Tea`).

## Verification Gates (All Exit 0)
- `python3 tools/map_compiler.py`: `OK: Verified 148 NPC ScheduleEntry waypoints are walkable.`
- `make audit`: `PASS: zero forbidden symbols`
- `make test` & `make san` (ASan/UBSan): `ALL UNIT TESTS PASSED` (`ARENA_TOTAL_TIER1_BYTES = 358,400 B`)
- `make previews BUILD_VER=v11` & `make wasm BUILD_VER=v11`: `builds/v11/` = `588 KB` (`zaid_asim.wasm` = `365 KB`, `zaid_asim.js` = `40 KB`, `assets_tier1.rpak` = `130 KB`, `index.html` = `45 KB`)
- Visually inspected `docs/media/split4.png` & `docs/media/village.png` (2× nearest-neighbor).
