# Zaid Asim

![ISO C99](https://img.shields.io/badge/C99-strict%20-00599C?style=flat-square&logo=c&logoColor=white)
![WebAssembly](https://img.shields.io/badge/WebAssembly-Emscripten-654FF0?style=flat-square&logo=webassembly&logoColor=white)
![Tier 1 RAM](https://img.shields.io/badge/Tier%201%20RAM-350%20KB-2E7D32?style=flat-square)
![Audio Files](https://img.shields.io/badge/Audio%20Files-0%20KB%20(Procedural%20DSP)-6A1B9A?style=flat-square)
![Live Playable](https://img.shields.io/badge/GitHub%20Pages-Play%20Live-1F6FEB?style=flat-square&logo=githubpages&logoColor=white)

Bare-metal, deterministic ISO C99 engine and WebAssembly build targeting low-memory handhelds, browsers, and desktop systems.

---

## Play Now

- **Build Launcher:** <https://zaid-asim.github.io/Stormofkings/>
- **Latest (`v2` — Mobile Touch, 4P Web Gamepad, `.rpak` Art):** <https://zaid-asim.github.io/Stormofkings/builds/v2/index.html>
- **Archive (`v1`):** <https://zaid-asim.github.io/Stormofkings/builds/v1/index.html>

---

## Screenshots

| Title Screen | Character Customization |
| :---: | :---: |
| ![Title Screen](docs/media/title.png) | ![Character Customization](docs/media/customize.png) |

| Village | 4-Player Split-Screen |
| :---: | :---: |
| ![Village](docs/media/village.png) | ![4-Player Split-Screen](docs/media/split4.png) |

### Asset Audit Sheets (8× Nearest-Neighbor)

| Animation Strips | Tileset |
| :---: | :---: |
| ![Animation Strips](docs/media/anim_strips.png) | ![Tileset](docs/media/tileset.png) |

---

## Controls

| Input Mode | Movement | Action (`A`) | Secondary / Dig (`B`) | Menu / Map (`START`) | Select (`SEL`) | Dash |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Mobile Touch** | Slide-to-steer D-Pad | `A` button | `B` button | `START` button | `SEL` button | Dedicated `DASH` button |
| **Web Gamepad** *(up to 4)* | D-Pad / Left Stick | Bottom face | Right face | `Start` | `Select` | Double-tap direction |
| **PC Keyboard — P1** | `WASD` | `F` / `Space` / `E` / `Z` | `G` / `Q` / `X` | `Tab` / `Esc` | `` ` `` / `C` | Double-tap direction |
| **PC Keyboard — P2** | `IJKL` | `U` | `O` | `P` | — | Double-tap direction |
| **PC Keyboard — P3** | `Arrow Keys` | `RCtrl` | `RShift` | `Enter` | — | Double-tap direction |
| **PC Keyboard — P4** | `Numpad 8/4/5/6` | `Numpad 7` | `Numpad 9` | `Numpad 0` | — | Double-tap direction |

- **Touch Mode Toggle:** `Touch: Auto` / `On` / `Off` in the `v2` toolbar.
- **Double-Tap Dash:** Tap, release, and tap the same direction within `12` ticks (`200 ms`) for a 1-tile Dash (`6` ticks, `24`-tick cooldown).

---

## Architecture & Verified Tier 1 RAM Budget

Compiled with strict ISO C99 flags:

```sh
-std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow -O2
```

| Structure / Budget | Verified Size |
| :--- | ---: |
| `TileCell` | `4 B` |
| `Actor` | `48 B` |
| `PlayerCustomization` | `8 B` |
| `RoomInstance` | `744 B` |
| `AudioState` | `14,284 B` |
| `RendererSwState` | `153,632 B` |
| `ARENA_TOTAL_TIER1` | `350 KB` |
| `assets_tier1.rpak` (`88` assets, `2,807` frames) | `213.64 KB` |

---

## Core Highlights

- **Modular Pure ISO C99:** Zero `malloc` / `calloc` / `realloc` / `free` after init, zero floating-point math in `src/core/` and `src/audio/`, zero mutable globals, zero OS headers outside `src/hal/`, and zero `__attribute__((packed))`.
- **Fixed-Point Deterministic Simulation:** `60 Hz` tick loop, `STEP_MAX = 240` (Walk `20` = 12t, Dash `40` = 6t, Stairs/Patrol `15` = 16t, Investigate `19` = 13t, Hunt `24` = 10t), 4-frame input buffer, tap-to-turn, and 3-frame hitstop.
- **3-Pass Tier 1 Software Renderer:** `320×240` 4bpp indexed-to-RGB565 blitter with strict per-quadrant split-screen clipping, elevation + Y-sorting, and cast wall/bridge drop-shadows.
- **Procedural C99 DSP Audio (`0 KB` Audio Files):** 10-channel fixed-point synthesizer with FM and Karplus-Strong string engines, smooth indoor low-pass filter sweeps, logarithmic 4-stage zone fades, and zero villager speech blips.
- **Living World & AI:** 20 named villagers + 12 ambient villagers on deterministic schedules, 3 Stalkers (including flanking Trapper offset), and a sequential BFS flow-field computed in `FrameScratchArena` only when dirty.
- **Crash-Safe Persistence:** Little-Endian byte-packed versioned TLV chunks with double-buffered A/B slots and CRC32 validation.
- **Compact Character Customization:** 8-byte `PlayerCustomization` + 12-byte ASCII name stored inside `PlayerProfile` (accessible on New Profile, House Mirror, and Tailor Shop).

---

## Repository Structure

| Path | Contents |
| :--- | :--- |
| [`src/`](src/) | C99 engine modules (`core/`, `gfx/`, `audio/`, `assets/`, `persist/`, `input/`, `net/`, `hal/`) |
| [`assets_src/`](assets_src/) | Source palettes, maps, `tier1_16px/` indexed art, and `manifest.json` |
| [`tools/`](tools/) | `gen_tier1_art.py`, `map_compiler.py`, `rpak_packer.c`, `export_previews.c` |
| [`docs/`](docs/) | Canonical specs, visual craftsmanship guide, locked Phase 0 decisions, and [`docs/media/`](docs/media/) |
| [`builds/`](builds/) | Published standalone HTML5/WASM builds (`v1/`, `v2/`) served via GitHub Pages |
| [`tests/`](tests/) | Standalone C99 unit and verification runner (`test_runner.c`) |
| [`logs/`](logs/) | Verbatim session transcripts, action log, and [`logs/INDEX.md`](logs/INDEX.md) |

---

## Build & Verify

```sh
make audit     # Forbidden-symbol check across src/core/ and src/audio/
make test      # Strict ISO C99 build and run of tests/test_runner.c
make san       # AddressSanitizer + UndefinedBehaviorSanitizer test pass
make previews  # Export 320x240 PPM frame previews + WAV audio preview
make wasm      # Build WebAssembly bundle into builds/$(BUILD_VER)/
make pc        # Build native desktop SDL2 binary (build/zaid_asim)
```

---

## Documentation & Multi-Agent Sync

- [`AGENTS.md`](AGENTS.md) — Mandatory engineering constitution & multi-agent workflow
- [`docs/01_GDD.md`](docs/01_GDD.md) — Game design document
- [`docs/02_ENGINE_SPEC.md`](docs/02_ENGINE_SPEC.md) — Bare-metal modular C99 engine specification
- [`docs/03_SYNTH_SPEC.md`](docs/03_SYNTH_SPEC.md) — Procedural C99 DSP audio specification
- [`docs/04_ART_AND_ANIM.md`](docs/04_ART_AND_ANIM.md) — Multi-tier pixel art, animation, and `.rpak` specification
- [`docs/05_AI_RULES_AND_GUARDRAILS.md`](docs/05_AI_RULES_AND_GUARDRAILS.md) — Synchronized mirror of `AGENTS.md`
- [`docs/06_VISUAL_CRAFTSMANSHIP.md`](docs/06_VISUAL_CRAFTSMANSHIP.md) — Visual craftsmanship & pixel audit gates
- [`docs/PHASE0_LOCKED_DECISIONS.md`](docs/PHASE0_LOCKED_DECISIONS.md) — Binding v1.1 locked design & technical overrides
- [`logs/INDEX.md`](logs/INDEX.md) — Multi-agent session log index
