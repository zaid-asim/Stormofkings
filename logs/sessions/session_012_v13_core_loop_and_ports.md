# Session 012 — `builds/v13/` (From-Scratch Village, Full Core Loop, Arcade, Restoration, Loopback Test & Porting Kit)

**Date (UTC):** 2026-12-30  
**Base Commit:** `05948e5` (`builds/v12/`)

## Deliverables Shipped
1. **From-Scratch Village Rebuild (`assets_src/maps/village.json`, `src/core/world_maps.c`):** Clean symmetric 5-district layout (North Temple/Dungeon terrace, Central Market Plaza, West Forge/Home, East Restaurant/Gym, South Riverfront/Bridge/Community Hall). Verified `148/148` NPC waypoints walkable. Visually inspected `v13_village.png` & `v13_split4.png`.
2. **Core Progression Loop (`src/core/engine_types.h`, `src/core/mod_sim.c`, `src/gfx/render_sw_4bpp.c`):**
   - **5 Visible Village Restoration Projects** (`APP_MODE_RESTORE`): Plaza Fountain (`150G`), Bridge Lanterns (`250G`), Market Canopies (`350G`, +trade bonus), Gym Banners (`450G`, +20% boss score), Golden Relic Crown Monument (`750G`).
   - **Visible Player Home Upgrades** (`APP_MODE_HOUSE_SHOP`): 4-tier Bed (boosts passive HP regen), Rug, Wall tint, Lantern color.
   - **Trophy Museum** (`APP_MODE_MUSEUM`): Fish (`X/4`), Gym Medals (`X/5`), Relics (`X/3`), Town Projects (`X/5`), Sky-Skiff Best.
   - **Hub Menus** (`APP_MODE_HUB_MENU`): Community Hall & Restaurant Game Hall.
3. **3 Upgraded Minigames:**
   - **Multi-Tap Fishing (`fish_state == 5U`):** `5/7/10/13` taps in `10/10/9/8 s` with live pull & countdown bars.
   - **Spin-a-Wheel (`mini_kind == 3U`):** Octant-drawn 8-wedge colored wheel (`1..8`), `10/25/50G`, decelerating spin, `6×` exact / `1.5×` adjacent.
   - **Sky-Skiff Space Shooter (`mini_kind == 4U`):** Carved brass/walnut arcade cabinet, 30-star scrolling space, bolt fire, 6 meteors/drones, wave scaling, 3 lives, persistent `shooter_best`, ticket gems (capped `60G`).
4. **Live Multiplayer Verification & Multi-Platform Porting Kit:**
   - Hardened `tools/net_relay.js` + **`tests/test_net_loopback.js`: `PASS (71 assertions)`** (real 2-client + room-isolation RFC 6455 loopback + malformed/oversized frame hardening).
   - Created `ports/platforms_matrix.h` (12 targets, strict C99 OK), `ports/jiogames/manifest.webapp`, `ports/README.md`, and `docs/PLATFORM_PORTING_AND_PUBLISH_GUIDE.md`.

## Verification Gates (All Exit 0)
- `make audit`: **PASS: zero forbidden symbols**
- `make test` & `make san` (ASan/UBSan): **ALL UNIT TESTS PASSED** (`TileCell=4 B`, `Actor=48 B`, `RoomInstance=744 B`, `ARENA_TOTAL_TIER1_BYTES=358,400 B`)
- `make server && ./build/zaid_asim_server 36000`: **PASS (`104,448 B <= 131,072 B`, `day=2 min=360`)**
- `make pc BUILD_VER=v13`, `make previews BUILD_VER=v13`, `make wasm BUILD_VER=v13`: **PASS (`builds/v13/` = `716 KB`, `2 MB` heap)**
- `node tests/test_net_loopback.js`: **PASS (`71` assertions)**
