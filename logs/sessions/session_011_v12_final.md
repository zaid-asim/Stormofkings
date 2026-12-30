# Session 011 — `builds/v12/` (`v1.0` Final Release)

**Date (UTC):** 2026-12-30  
**Base Commit:** `b300c80` (`builds/v11/`)  
**Execution:** Direct single-agent engineering (ZERO subagents per user instruction).

## Summary of Deliverables
1. **Pure ISO C99 Crossplay Netcode (`src/net/mod_net.{h,c}`):** Little-Endian framing, CRC16-CCITT, 4P split-screen multiplexing over 1 socket, anti-replay sequence check, token-bucket rate limiter, anti-teleport validation. Passes `make audit` (zero forbidden symbols).
2. **Headless Dedicated Server (`src/server/server_main.c` → `build/zaid_asim_server`, `188 KB`):** Zero `MediaArena`, **`104,448 B` (`102 KB <= 128 KB`)**, simulated **36,000 ticks (full 10-minute day rollover `day=1 → day=2`)** cleanly with 4 players!
3. **WebSocket/LAN Room-Code Relay (`tools/net_relay.js`) + Client UI (`builds/v12/index.html`):** Dependency-free Node.js relay + live `Net: Local` toggle using matching `ZA` magic + CRC16 frames.
4. **Enterable Restaurant (`ROOM_ID_RESTAURANT = 6`, `assets_src/maps/restaurant.json`):** Linked from NE cottage `(39,19)`; `148/148` NPC waypoints walkable.
5. **Economy, Minigames & Cinema:**
   - **Caravan Export–Import Trade Market (`APP_MODE_TRADE`):** 5 goods (*Timber, Amber Ore, Spiced Tea, Silk Bolt, Sea Salt*), deterministic daily integer swings, saturating `uint16_t` gem math (`sim_add_gems_sat()`).
   - **Blacksmith Anvil Rhythm (`APP_MODE_MINIGAME`, `mini_kind=1`):** Timed strikes grant `+1` tempered sword DMG (`anvil_buff_ticks = 3600`) + `+30G`.
   - **Tavern Dice / Knucklebone Wager (`mini_kind=2`):** Capped stakes (`10/25/50G`) inside Restaurant.
   - **Portable Travel Tonics (`tonic_count`, `0..9`):** Bought at Wagon (`12G`), consumed free inside Hideout Barrels.
   - **Best-of-3 PvP Win Counter (`pvp_wins[4]`)** in Gym Right Arena.
   - **Loading Crest (`APP_MODE_LOADING`) → Skippable Dawn Arrival Cutscene (`APP_MODE_CUTSCENE`)** + animated ambient dust motes/embers.
6. **Locked User Directives Strictly Honored:**
   - **Single big static dungeon** (no dungeon floors/levels).
   - **NO wanted system** (`wanted_level`/`wanted_timer` removed).
   - **NO animals / horse riding**, **NO tree shadows** (stale `TILE_BARN` text updated to timber supply storehouse).
   - **NO party/recruit system**, **full-visibility dungeons**, **zero portraits / speech blips**, title strictly **`Zaid Asim`**.
7. **WebGL2 HDR-Bloom & Sharp Upscaling (`builds/v12/index.html`):** High-precision GLSL multi-tap bloom, ACES filmic tone mapping, subtle vignette, `GFX: HD-HDR / CRISP / RETRO` toggle, automatic Canvas2D fallback.

## Verification Gates (All Exit 0)
- `make audit` (`src/core/`, `src/audio/`, `src/net/`): **PASS: zero forbidden symbols**
- `make test` & `make san` (ASan/UBSan): **ALL UNIT TESTS PASSED** (`TileCell=4 B`, `Actor=48 B`, `RoomInstance=744 B`, `ARENA_TOTAL_TIER1_BYTES=358,400 B`)
- `make server && ./build/zaid_asim_server 36000`: **PASS (`104,448 B`, `day=2 min=360`)**
- `make pc BUILD_VER=v12`: **PASS (`build/zaid_asim` = `316 KB`)**
- `make wasm BUILD_VER=v12`: **PASS (`builds/v12/` = `600 KB`, `2 MB` heap, zero duplicate `.data`)**
- `node --check tools/net_relay.js` & inline JS check: **exit 0**
- Visually inspected `v12_final_title.png`, `v12_final_village.png`, and `v12_final_split4.png`.
