# Session 002 — `builds/v2/`: Real `.rpak` Art Wiring + Mobile Touch & Gamepad Controls

Previous session: [`session_001_phase0_to_v1.md`](session_001_phase0_to_v1.md)

---

## Session 002 — Turn 1 — 2026-12-30T05:24:31Z

### USER (Verbatim)

````text
So we are back so listen as yk i have usage issues do nothing for it like reducing quality thinking etc but just keep things exposed uploaded in repo and regularly logging our entire chat so i can continue exactly where I left from another ai... So let's continue also can you add mobile controls as well as other controls I amgonnar try on mobile using GitHub on it
````

### Work Executed
- Checked `git status` and `git log -n 5 --oneline` (clean repo at `5d5ca74`).
- Dispatched 2 parallel subagents with strict non-overlapping file ownership (Rule 11):
  1. **Renderer `.rpak` Wiring Engineer** (`src/gfx/render_sw_4bpp.c`): wired all tiles (`0..34`), tall props (`TILE_PILLAR`, `TILE_TREE`, `TILE_SIGNPOST`), modular character layers (`ASSET_SHADOW_OVAL`, `ASSET_CLOAK_*`, `ASSET_BODY_STD/TALL`, `ASSET_HAIR_*`, `ASSET_SWORD_T1..T4[_C2/_C3]`, `ASSET_PICK_T1..T4`), Stalkers (`72..74`), mobs (`75..78`), loot (`79..81`), HUD hearts (`82..84`), and the 3× live breathing Character Customization preview directly to `assets_tier1.rpak`.
  2. **Mobile & Multi-Device Controls Engineer** (`builds/v2/index.html`, `index.html`, `Makefile`): added persistent `Touch: Auto / On / Off` toggle, smooth `pointerId` slide-to-steer virtual D-Pad, dedicated `DASH` button (triggers clean tap→release→tap double-tap dash with zero C-side hacks), multi-touch safe `A`/`B`/`START`/`SEL` buttons, optional `navigator.vibrate(8)` haptics, 4-player Web Gamepad API (`navigator.getGamepads()`), ergonomic P1–P4 keyboard aliases (`WASD`/`IJKL`/`Arrows`/`Numpad` + `Space/E/Z`, `Q/X`, `Esc`, `C`), Fullscreen toggle, `100dvh` + `viewport-fit=cover` + `env(safe-area-inset-*)`, portrait & landscape responsive layouts, WASM loading indicator, root `index.html` launcher updated with `v2` at top (`v1` preserved), and `Makefile` parameterized with `BUILD_VER ?= v2`.
- Passed all verification gates (`exit 0`, zero warnings):
  - `node --check` on extracted inline `<script>` in `builds/v2/index.html`: **PASS**
  - `make audit`: **PASS: zero forbidden symbols**
  - `make test`: **ALL UNIT TESTS PASSED**
  - `make san` (ASan + UBSan): **ALL UNIT TESTS PASSED**
  - `make previews`: Generated `preview_title.ppm`, `preview_customize.ppm`, `preview_village.ppm`, `preview_split4.ppm`, `preview_audio.wav`
  - `make wasm`: Built `builds/v2/` (`808 KB` total: `assets_tier1.rpak` 214 KB, `zaid_asim.data` 214 KB, `zaid_asim.js` 96 KB, `zaid_asim.wasm` 250 KB, `index.html` 27 KB)
- Visually inspected all 4 rendered `v2` screenshots (`3×` nearest-neighbor PNGs).

### ASSISTANT (Verbatim)

````markdown
**Recommended Model Effort:** **Helium Medium** — `builds/v2/` is built, visually inspected, logged verbatim, and pushed to `origin/main` (**808 KB total**).

You can play **`v2`** live in your browser on mobile or desktop via GitHub Pages:
- Launcher: `https://zaid-asim.github.io/Stormofkings/`
- Direct `v2` build: `https://zaid-asim.github.io/Stormofkings/builds/v2/index.html`
- Direct `v1` archive: `https://zaid-asim.github.io/Stormofkings/builds/v1/index.html`

---

### What's New in `builds/v2/`
1. **Real Hand-Plotted `.rpak` Art Wired Into the Renderer** ([render_sw_4bpp.c](file:///home/antigravity/zaid-asim/Stormofkings/src/gfx/render_sw_4bpp.c)):
   - Every tile (`0..34`), tall prop (`TILE_PILLAR`, `TILE_TREE`, `TILE_SIGNPOST`), modular character layer (`SHADOW_OVAL` → `CLOAK` → `BODY` → `HAIR` → `SWORD`/`PICK` + smear arcs), all 3 Stalkers, all 4 minor mobs, loot pickups, HUD heart icons, and the **3× live Character Customization preview** now pull directly from `assets_tier1.rpak`.
   - Preserves strict viewport clipping, elevation+Y insertion sort, cast wall/bridge drop-shadows, Day/Dawn/Dusk/Night tinting, water/torch animation, and dungeon fog-of-war hiding Stalkers/mobs outside torch radius.
2. **Mobile Touch & Multi-Device Controls** ([builds/v2/index.html](file:///home/antigravity/zaid-asim/Stormofkings/builds/v2/index.html)):
   - **Touch Controls Toggle** in the top bar: `Touch: Auto / On / Off` (saved in `localStorage`).
   - **Slide-to-Steer Virtual D-Pad:** drag your thumb smoothly between Up/Down/Left/Right with active-direction highlight and optional haptic tap (`navigator.vibrate(8)`).
   - **Dedicated `DASH` button:** triggers a clean double-tap dash pulse on your current/last facing direction (zero C-side hacks).
   - **Multi-Touch Safe:** hold D-Pad with one thumb while tapping `A`, `B`, `DASH`, `START`, or `SEL` with the other.
   - **Mobile Layout:** `100dvh`, `viewport-fit=cover`, notch/home-bar safe-area insets, portrait (canvas on top, pad below) and short landscape (side-by-side) layouts, **Fullscreen** toggle, and auto-hiding loading indicator.
   - **Web Gamepad API (`navigator.getGamepads()`):** polls up to 4 USB/Bluetooth controllers automatically alongside keyboard & touch (D-Pad + left analog stick deadzone `0.35`, `A/B/X/Start/Select`).
   - **Keyboard Aliases:** P1 `WASD` + `F/Space/E/Z`(A), `G/Q/X`(B), `Tab/Esc`(Start), `` `/C ``(Sel); P2 `IJKL` + `U/O/P`; P3 `Arrows` + `RCtrl/RShift/Enter`; P4 `Numpad 8456` + `7/9/0`.

---

### Real `builds/v2/` In-Engine Screenshots (`320×240` scaled `3×`)

- Title screen (`Zaid Asim`, zero slogans)
- Character Customization (live 3× `.rpak` modular preview)
- Village Plaza (hand-plotted `.rpak` tiles, torches, pillars with cast shadows, distinct villagers)
- 4-Way Split-Screen (Village, Dungeon F1 with fog-of-war, Temple, Village Gym)

### Honest Visual Polish Notes Caught for `builds/v3/`
1. On the **Village Plaza**, torches and signposts currently sit on a fallback dark-square / grass background instead of blending seamlessly with the surrounding cobblestone tile.
2. On the **Title Screen**, the two background torches still draw the small fallback rectangle instead of the `.rpak` torch sprite.
3. Inside the tiny `160×120` **4-way split-screen** quadrant, the cobblestone grout contrast can be softened slightly so characters pop even faster on small mobile screens.

### Verification Gates (All Exit 0)
- `node --check` on `builds/v2/index.html` inline JS: **PASS**
- `make audit` (forbidden symbols in `src/core/` & `src/audio/`): **PASS (0 hits)**
- `make test` & `make san` (strict ISO C99 + ASan/UBSan): **ALL UNIT TESTS PASSED**
- `make wasm` (`BUILD_VER=v2`): **PASS (`808 KB` total)**
- `sizeof()` unchanged: `TileCell = 4 B`, `Actor = 48 B`, `PlayerCustomization = 8 B`, `RoomInstance = 744 B`, `AudioState = 14,284 B`, `RendererSwState = 153,632 B`, `ARENA_TOTAL_TIER1 = 350 KB`

### Questions for Next Session (Rule 14)
1. How do the new **mobile touch controls**, **slide-to-steer D-Pad**, and **`DASH` button** feel on your phone? Want buttons larger, smaller, or repositioned?
2. For **`builds/v3/`**, do you want us to prioritize: (a) fixing the 3 visual polish notes above + softening cobblestone contrast, (b) adding Village Gym Boss 1 (`Stone Warden`), or (c) adding House Customization & Soup Pavilion shop UI?
3. When you switch to another AI or session, just point it to `AGENTS.md`, `logs/INDEX.md`, and `logs/sessions/session_002_v2_mobile_and_rpak.md` — everything is synced in Git.
````
