# Zaid Asim — Multi-Platform Porting & Store Publishing Guide

> **Strict Honesty Policy:** This guide separates **(A) targets verified natively in this Linux VM right now** from **(B) targets that require external SDKs, cross-toolchains, hardware, signing keys, or developer accounts**. Nothing in this repository fakes a console binary, fabricates a store receipt, or claims an external submission has occurred.

---

## 1. Current Build Reality Matrix

| # | Platform | Status Right Now | Toolchain Needed | Engine RAM Budget | Local Players |
|---|---|---|---|---|---|
| 1 | **HTML5 / Web (WASM)** | **Native Verified in VM** (`builds/v12`) | `emcc` 3.1.x (installed) | 350 KB Arena (`2 MB` WASM heap) | 1–4P |
| 2 | **Linux PC (x86_64 SDL2)** | **Native Verified in VM** (`build/zaid_asim`) | `gcc` + `libsdl2-dev` (installed) | 350 KB Arena | 1–4P |
| 3 | **Headless Server (Linux)** | **Native Verified in VM** (`build/zaid_asim_server`) | `gcc` (installed) | **102 KB** Arena (`<= 128 KB`, no `MediaArena`) | Host authority |
| 4 | **WebSocket Room Relay** | **Native Verified in VM** (`tools/net_relay.js`) | Node.js 22 (installed, zero deps) | Minimal map per active room | 16 peers/room |
| 5 | **JioGames / KaiOS** | Manifest Ready; **External Packaging/Portal** | JioGames / KaiOS dev account + PNG icons + zip | 350 KB Arena (`2 MB` WASM heap) | 1P (keypad) |
| 6 | **Android (Phone / TV)** | Core Ready; **External SDK Req.** | Android NDK + Gradle + Play Console | 350 KB Arena | 1–4P |
| 7 | **iOS / iPadOS** | Core Ready; **External SDK Req.** | macOS + Xcode + Apple Developer Account | 350 KB Arena | 1–4P |
| 8 | **Windows (x86_64 / DirectX)** | Core Ready; **External SDK Req.** | MinGW-w64 or MSVC + Windows/DX11 SDK | 350 KB Arena | 1–4P |
| 9 | **FreeBSD (amd64)** | Core Ready; **External OS/Build Req.** | FreeBSD + `clang`/`gcc` + `devel/sdl20` | 350 KB Arena | 1–4P |
| 10 | **ARM Linux / STB (`/dev/fb0`)** | Core Ready; **External Cross-Toolchain Req.** | `armhf`/`aarch64` cross-gcc + ALSA headers | 350 KB Arena | 1–4P |
| 11 | **PlayStation 1** | Core Ready; **Homebrew SDK Req.** | PSn00bSDK (`mipsel-none-elf`) | 350 KB Arena (of 2 MB RAM) | 1–2P |
| 12 | **PlayStation 2** | Core Ready; **Homebrew SDK Req.** | PS2SDK (`ee-gcc`) | 350 KB Arena (of 32 MB RAM) | 1–4P |
| 13 | **PlayStation 3** | Core Ready; **Homebrew SDK Req.** | PSL1GHT (`powerpc64-ps3-elf`) | 350 KB Arena (Big-Endian) | 1–4P |
| 14 | **PSP** | Core Ready; **Homebrew SDK Req.** | pspsdk (`psp-gcc`) | 350 KB Arena (of 32/64 MB RAM) | 1P |
| 15 | **Nintendo GameCube** | Core Ready; **Homebrew SDK Req.** | devkitPPC + libogc | 350 KB Arena (Big-Endian) | 1–4P |

*(See [`ports/platforms_matrix.h`](../ports/platforms_matrix.h) for the compile-clean ISO C99 table covering all 12 runtime target entries.)*

---

## 2. Verified Builds & Live Checks in This VM

```sh
# 1. Core C99 tests + ASan/UBSan + forbidden-symbol audit
make audit && make test && make san

# 2. Build HTML5 / WASM bundle (builds/v12/)
make wasm

# 3. Build Linux PC SDL2 binary (build/zaid_asim)
make pc

# 4. Build Headless Dedicated Server (102 KB arena, zero MediaArena)
make server && ./build/zaid_asim_server 3600

# 5. Run live multi-client WebSocket relay loopback test
node tests/test_net_loopback.js

# 6. Run WebSocket room-code relay server locally
node tools/net_relay.js 8765
```

Verified `builds/v12/` artifacts:
- `builds/v12/index.html` (~52 KB — touch pad, KaiOS/TV remote keys, Web Gamepad API, WebSocket relay client)
- `builds/v12/zaid_asim.js` (~40 KB)
- `builds/v12/zaid_asim.wasm` (~373 KB)
- `builds/v12/assets_tier1.rpak` (~130 KB — single fetch-once asset bundle, zero `.data` duplication)

---

## 3. Canonical Virtual Controller Bitmask (`src/hal/hal.h`)

Every platform HAL maps hardware buttons strictly to these 9 bits:

| Bit | Constant | Gameplay Action |
|---|---|---|
| `1 << 0` | `BTN_UP` | Move / aim North |
| `1 << 1` | `BTN_DOWN` | Move / aim South |
| `1 << 2` | `BTN_LEFT` | Move / aim West |
| `1 << 3` | `BTN_RIGHT` | Move / aim East |
| `1 << 4` | `BTN_A` | Sword combo / Interact / Confirm |
| `1 << 5` | `BTN_B` | Pickaxe dig / Dodge / Back / Hold to Forfeit |
| `1 << 6` | `BTN_START` | Menu / Map / Pause |
| `1 << 7` | `BTN_SELECT` | Quick Ping / Split-Screen / Mode |
| `1 << 8` | `BTN_DASH` | Dedicated Dash / Sprint / Dodge trigger |

---

## 4. Device-Specific Control Mappings

### 4.1 HTML5 / PC Browser & Linux PC (`hal_pc_sdl.c` / `builds/v12/index.html`)
- **P1 Keyboard:** `WASD` Move · `F`/`Space`/`E`/`Z` `BTN_A` · `G`/`Q`/`X` `BTN_B` · `Tab`/`Esc` `BTN_START` · `` ` ``/`C` `BTN_SELECT` · `Left Shift` `BTN_DASH`
  - *In 1P mode (Web):* Arrow keys and `Enter` also mirror to P1 (`A` = `Enter`).
- **P2 Keyboard:** `IJKL` Move · `U` `A` · `O` `B` · `P` `Start` · `Y` `Select` · `H` `Dash`
- **P3 Keyboard:** `Arrows` Move · `Right Ctrl` `A` · `/` `B` · `Enter` `Start` · `\` `Select` · `Right Shift` `Dash`
- **P4 Keyboard:** `Numpad 8/5/4/6` Move · `Num 7` `A` · `Num 9` `B` · `Num 0` `Start` · `Num .` `Select` · `Num Enter` `Dash`
- **Standard Gamepads (up to 4, SDL2 / Web Gamepad API):**
  - D-Pad / Left Stick (deadzone: `11500` SDL2 / `0.35` Web) → `BTN_UP/DOWN/LEFT/RIGHT`
  - South (`A`/`Cross`/`B` on Switch) → `BTN_A`
  - East (`B`/`Circle`) & West (`X`/`Square`) → `BTN_B`
  - North (`Y`/`Triangle`), `LB`/`L1`, `RB`/`R1` → `BTN_DASH`
  - Web Gamepad triggers: `LT`/`L2`/`ZL` → `BTN_DASH`, `RT`/`R2`/`ZR` → `BTN_B`
  - `Back`/`View`/`Share` → `BTN_SELECT` · `Start`/`Menu`/`Options` → `BTN_START`

### 4.2 JioPhone / KaiOS Feature Phones (implemented in `builds/v12/index.html`)
- D-Pad or `2` / `8` / `4` / `6` → `BTN_UP` / `BTN_DOWN` / `BTN_LEFT` / `BTN_RIGHT`
- Center `OK` / `5` / `SoftLeft` → `BTN_A`
- `0` / `SoftRight` / `Backspace` → `BTN_B`
- `*` → `BTN_DASH`
- `#` → `BTN_SELECT`
- *(Note: On KaiOS, `Numpad` keys stay isolated to P4 so they never conflict with `2/4/5/6/8/0`.)*

### 4.3 Android TV / Fire TV / Tizen / webOS / STB Remotes (implemented in `builds/v12/index.html`)
- Remote D-Pad (`Arrow*`) → `BTN_UP/DOWN/LEFT/RIGHT`
- `Select` / `Enter` → `BTN_A`
- `Escape` / `Back` / `BrowserBack` / `XF86Back` → `BTN_B`
- `MediaPlayPause` / `Menu` / `Info` / `ContextMenu` → `BTN_START`

### 4.4 Mobile Touch (Android / iOS / Mobile Web)
- On-screen D-Pad (auto-detected via `ontouchstart` / `maxTouchPoints`, toggleable via `Touch: Auto/On/Off`) → `BTN_UP/DOWN/LEFT/RIGHT`
- Multi-touch action cluster: `A` (Sword/Interact), `B` (Dig/Back), `DASH`, `START`, `SELECT`
- Canvas swipe/tap fallback for one-handed portrait navigation

### 4.5 ARM Linux `/dev/fb0` Set-Top Box (`evdev` + IR/HID)
- Map `/dev/input/event*` `KEY_UP/DOWN/LEFT/RIGHT` → D-Pad, `KEY_ENTER`/`KEY_OK`/`KEY_SELECT` → `BTN_A`, `KEY_BACK`/`KEY_ESC` → `BTN_B`, `KEY_MENU`/`KEY_PLAYPAUSE` → `BTN_START`, `KEY_INFO`/`KEY_BLUE` → `BTN_SELECT`, `KEY_LEFTSHIFT`/`KEY_RED` → `BTN_DASH`.
- USB/Bluetooth gamepads read via standard Linux `evdev` `BTN_SOUTH/EAST/WEST/NORTH/TL/TR/SELECT/START` + `ABS_X/ABS_Y/ABS_HAT0X/ABS_HAT0Y`.

### 4.6 Console Controllers (External Homebrew HALs)
| Console | Move | `BTN_A` | `BTN_B` | `BTN_DASH` | `BTN_START` | `BTN_SELECT` |
|---|---|---|---|---|---|---|
| **PS1 (DualShock)** | D-Pad / L-Stick | Cross (`×`) | Circle (`○`) / Square (`□`) | Triangle (`△`) / `L1` / `R1` | Start | Select |
| **PS2 (DualShock 2)** | D-Pad / L-Stick | Cross (`×`) | Circle (`○`) / Square (`□`) | Triangle (`△`) / `L1` / `R1` / `L2` | Start | Select |
| **PS3 (DualShock 3)** | D-Pad / L-Stick | Cross (`×`) | Circle (`○`) / Square (`□`) | Triangle (`△`) / `L1` / `R1` / `L2` | Start | Select |
| **PSP** | D-Pad / Analog Nub | Cross (`×`) | Circle (`○`) / Square (`□`) | Triangle (`△`) / `L` / `R` | Start | Select |
| **GameCube** | D-Pad / Main Stick | `A` | `B` / `X` | `Y` / `L` / `R` | `Start/Pause` | `Z` |

---

## 5. Step-by-Step Build, Signing & Store Publishing Checklists

### 5.1 JioGames & KaiOS Store (Web/WASM Package)
1. Build release assets in this repo: `make wasm`.
2. Stage a packaging directory containing:
   - `builds/v12/index.html`
   - `builds/v12/zaid_asim.js`
   - `builds/v12/zaid_asim.wasm`
   - `builds/v12/assets_tier1.rpak`
   - `ports/jiogames/manifest.webapp` → copy to root as `manifest.webapp`
   - `icons/icon-56.png`, `icons/icon-112.png`, `icons/icon-128.png` (supply real artwork; not committed yet)
3. **KaiOS Store:**
   - Optional: integrate KaiOS `navigator.mozBluetooth` only if targeting *privileged* builds (`type: "privileged"` in `manifest.webapp`); standard `type: "web"` uses WebSocket relay (`wss://...`).
   - Test on KaiOS Simulator (2.5 / 3.0) or physical JioPhone verifying D-Pad + `2/4/5/6/8/0/*/#` + `SoftLeft`/`SoftRight`, audio unlock on first keypress, and `localStorage` persistence.
   - Zip package root (`zip -r zaid_asim_kaios.zip .`), submit via **KaiStore Developer Portal** with privacy policy, screenshots (`240x320`), and age rating.
4. **JioGames:**
   - Register in the **JioGames Developer Portal**.
   - If required by your JioGames distribution tier, integrate the official JioGames HTML5 SDK (ads/leaderboard/pause hooks) in `index.html` (never inside `src/core/`).
   - Host `tools/net_relay.js` behind TLS (`wss://`) on a public VPS/container for online room codes, and configure the default relay URL.
   - Upload the zip package and complete JioGames QA review (remote/keypad navigation, mute on background tab, back-button behavior).

### 5.2 Google Play Store (Android Phone / Android TV)
1. **External tools required:** Android Studio / Android SDK, **Android NDK r26+**, Gradle, JDK 17, Google Play Console account (\$25 one-time fee).
2. **HAL integration:** Create `ports/android/hal_android.c` implementing `src/hal/hal.h`:
   - Video: upload `320x240` `uint16_t` RGB565 buffer as `GL_UNSIGNED_SHORT_5_6_5` texture onto a fullscreen quad with `GL_NEAREST`.
   - Audio: `AAudio` (API 26+) or `OpenSL ES` pulling `int16_t` stereo frames at `22050 Hz` from `audio_render_block()`.
   - Storage: `hal_storage_read` / `hal_storage_write_atomic` mapped to `ANativeActivity->internalDataPath` (`save_a.bin.tmp` → `rename()`).
   - Input: `AInputEvent` (`KeyEvent` for Android TV D-Pad/controllers + `MotionEvent` for stick axes & multi-touch overlay).
   - Packaging: bundle `assets_tier1.rpak` under `app/src/main/assets/` and read via `AAssetManager`.
   - CMake: compile all `CORE_SRCS` with `-std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow -O2` (zero extra deps).
3. **Signing & upload:**
   - Generate an upload keystore (`keytool -genkey -v -keystore upload.jks -keyalg RSA -keysize 2048 -validity 10000 -alias zaidasim`). **Never commit `.jks` or passwords to Git.**
   - Build signed AAB: `./gradlew bundleRelease`.
   - Enable Play App Signing, upload `.aab` to Internal Testing track, complete Data Safety form (no ads/tracking SDKs in core), store screenshots, and TV banner if opting into Android TV.

### 5.3 Apple App Store (iOS / iPadOS)
1. **External tools required:** **macOS**, **Xcode 15+**, iOS SDK, Apple Developer Program membership (\$99/year).
2. **HAL integration:** Create `ports/ios/hal_ios.m` (thin Objective-C shim around `CORE_SRCS`):
   - Video: `MTKView` (Metal) uploading `320x240` RGB565 (or RGBA8888 expanded) with nearest-neighbor sampler, respecting safe-area insets.
   - Audio: `AVAudioEngine` / `AudioUnit` render callback calling `audio_render_block()`. Note: handle `AVAudioSessionInterruptionNotification` cleanly.
   - Storage: `~/Library/Application Support/` with temp file + `rename()`.
   - Input: `GCController` (MFi / Xbox / PlayStation / Switch Pro gamepads) + touch D-Pad/buttons via `UITouch`.
   - Networking: `NSURLSessionWebSocketTask` or BSD non-blocking UDP implementing `NetTransportVTable`.
3. **Signing & upload:**
   - Configure Bundle ID, Signing Team, `AppIcon` assets, and `ITSAppUsesNonExemptEncryption = NO` (no custom encryption; CRC16 is integrity only).
   - Archive in Xcode → distribute to **TestFlight** → verify on real iPhone/iPad → submit for App Store Review.

### 5.4 Windows (x86_64 — SDL2 or DirectX 11)
1. **External tools required:** Either **MinGW-w64** (`x86_64-w64-mingw32-gcc` + SDL2 dev package) for cross-compile from Linux, OR **Visual Studio 2022 / MSVC** on Windows.
2. **Option A — Zero new HAL code (SDL2):** Compile `CORE_SRCS` + `src/hal/hal_pc_sdl.c` against Windows SDL2:
   ```sh
   x86_64-w64-mingw32-gcc -std=c99 -O2 -DRPAK_DEFAULT_PATH=\"assets_tier1.rpak\" \
     -Isrc -Isrc/core -Isrc/hal -Isrc/assets -Isrc/gfx -Isrc/audio -Isrc/persist -Isrc/input -Isrc/net \
     <CORE_SRCS> src/hal/hal_pc_sdl.c -lmingw32 -lSDL2main -lSDL2 -mwindows -o zaid_asim.exe
   ```
3. **Option B — Native DirectX 11 + WASAPI + XInput:** Implement `ports/win_dx11/hal_win_dx.c` wrapping `ID3D11Texture2D` (`DXGI_FORMAT_B5G6R5_UNORM`), `WASAPI` shared-mode PCM, `XInputGetState` (4 controllers), and `MoveFileExA(..., MOVEFILE_REPLACE_EXISTING)` for `hal_storage_write_atomic()`.
4. **Distribution / Signing:** Bundle `zaid_asim.exe`, `assets_tier1.rpak`, and `SDL2.dll` (if Option A). Code-sign with an Authenticode cert (recommended to avoid SmartScreen warnings) before publishing to itch.io / Steam / Microsoft Store (MSIX).

### 5.5 Linux PC (x86_64)
- **Already builds natively in this VM:** `make pc` → `build/zaid_asim`.
- Packaging options:
  - **Portable tarball:** `zaid_asim` + `assets_tier1.rpak` + README.
  - **AppImage:** Bundle ELF, `assets_tier1.rpak`, desktop entry, icon, and `libSDL2` via `appimagetool`.
  - **Flatpak:** Manifest targeting `org.freedesktop.Platform` runtime with audio (`pulseaudio`/`pipewire`), `x11`/`wayland`, `dri`, and optional `network`.

### 5.6 FreeBSD (amd64)
1. **External environment required:** FreeBSD 13/14 machine or VM.
2. Install packages: `sudo pkg install gmake sdl2 pkgconf`.
3. Build using the **existing** SDL2 HAL with zero core edits:
   ```sh
   gmake CC=clang pc
   gmake CC=clang server
   ```
   *(SDL2 automatically routes audio to FreeBSD OSS and supports evdev/hidraw gamepads.)*
4. Distribute as a FreeBSD tarball or submit a port under `games/zaid-asim` (`USES=gmake pkgconfig sdl`, `USE_SDL=sdl2`).

### 5.7 ARM Linux & Set-Top Boxes (`/dev/fb0` or DRM/KMS)
1. **External tools required:** `arm-linux-gnueabihf-gcc` (32-bit ARMv7) or `aarch64-linux-gnu-gcc` (64-bit ARM64) + target `libasound2-dev` (ALSA) sysroot.
2. **HAL (`ports/linux_fb/hal_linux_fb.c`):**
   - Video: open `/dev/fb0`, `ioctl(FBIOGET_VSCREENINFO)`, `mmap()` framebuffer, integer-scale `320x240` RGB565 (or convert to 32-bit XRGB8888 if `bits_per_pixel == 32`). Use `DRM/KMS` dumb buffers on modern SoCs where `/dev/fb0` is deprecated.
   - Input: non-blocking read on `/dev/input/event*` (`evdev`) for IR remotes, USB keyboards, and gamepads.
   - Audio: ALSA `snd_pcm_open("default", SND_PCM_STREAM_PLAYBACK, 0)` configured for `SND_PCM_FORMAT_S16_LE`, 2 channels, `22050 Hz`.
   - Timing: `clock_gettime(CLOCK_MONOTONIC, &ts)`.
   - Networking: standard POSIX non-blocking UDP/TCP sockets wrapped in `NetTransportVTable`.
3. Compile `CORE_SRCS` + `hal_linux_fb.c` with `-std=c99 -O2 -static` (where libc/ALSA static linking is permitted).

### 5.8 PlayStation 1 (Homebrew — PSn00bSDK)
- **External SDK required:** PSn00bSDK (`mipsel-none-elf-gcc`, `mkpsxiso`).
- **Key porting constraints:**
  - 2 MB main RAM — the `350 KB` Tier 1 engine arena fits with >1.5 MB headroom (or trim `MediaArena` / LRU cache if loading large CD assets).
  - GPU expects **15-bit BGR555** (`1-5-5-5`), so convert each `uint16_t` RGB565 pixel (`b5 << 10 | g5 << 5 | r5`) when uploading via `LoadImage()`.
  - `assets_tier1.rpak` loads from CD-ROM via `CdReadFile()` into RAM buffer once at boot.
  - Audio: stream Q15 PCM blocks to SPU via PSn00bSDK SPU voice buffer swap / CD/ADPCM helper.
  - Saves: PS1 Memory Card (`libcard` / `bu00:`); keep save blob under 8 KB (one single MC block!).
  - Local players: 1–2P (or 4P via Multitap).
  - Output: homebrew `.bin/.cue` image generated with `mkpsxiso` (for real hardware w/ ODE/modchip or emulators like DuckStation). *Official retail PS1 licensing is closed.*

### 5.9 PlayStation 2 (Homebrew — PS2SDK)
- **External SDK required:** PS2SDK (`ee-gcc` / `ps2dev`).
- **Key porting constraints:**
  - 32 MB main RAM — `350 KB` arena + `130 KB` `.rpak` is tiny.
  - Graphics Synthesizer (GS): DMA-upload `320x240` RGB565 (or expand to RGBA32 `GS_PSM_CT32`) and draw textured quad scaled to `640x480` interlaced / `480p`.
  - Audio: `audsrv` IOP module playing `22050 Hz` stereo S16 PCM.
  - Input: `libpad` (up to 2 ports, 4 via Multitap).
  - Saves: Memory Card (`mc0:/ZAIDASIM/save_a.bin` via `fio` / `libmc`).
  - Networking: optional `ps2ip` (lwIP) non-blocking UDP implementing `NetTransportVTable`.
  - Output: homebrew `.elf` / `.iso` (OPL / PCSX2). *Official retail PS2 publishing is closed.*

### 5.10 PlayStation 3 (Homebrew — PSL1GHT)
- **External SDK required:** PSL1GHT (`powerpc64-ps3-elf-gcc`).
- **Key porting constraints:**
  - **Big-Endian Cell PPU:** Core persistence (`mod_persist.c`) and netcode (`mod_net.c`) already use explicit Little-Endian byte packers, so save files and network packets remain 100% compatible with x86/ARM/WASM. Check only RSX texture upload pixel format/byte-order when presenting the `320x240` RGB565 buffer.
  - Video: RSX/GCM textured quad with nearest-neighbor filtering to 720p/1080p.
  - Audio: `audioOut` (`22050 Hz` upsampled 2× to `44100/48000 Hz` if hardware requires 48 kHz — `audio_init()` natively supports `48000U`!).
  - Input: `ioPadGetData` (up to 4 DualShock 3 controllers).
  - Saves: `/dev_hdd0/game/ZAIDASIM/USRDIR/save_a.bin`.
  - Networking: `libnet` non-blocking sockets for LAN UDP or WebSocket relay.
  - Output: homebrew `.self` / `.pkg` (RPCS3 or CFW/HEN console). *Official retail PS3 publishing is closed.*

### 5.11 PlayStation Portable (Homebrew — pspsdk)
- **External SDK required:** pspsdk (`psp-gcc`).
- **Key porting constraints:**
  - Native screen is `480x272`; render `320x240` centered with crisp 1:1 pixels (or integer-friendly aspect fit with dark pillarbox `#121016`) using `sceGu` (`GU_PSM_5650` matches RGB565 directly!).
  - Audio: `sceAudioChReserve` + `sceAudioOutputPannedBlocking` on a dedicated audio thread (note: `44100 Hz` native; pass `44100U` to `audio_init()`).
  - Input: `sceCtrlPeekBufferPositive` (D-Pad + analog nub + face/shoulder buttons).
  - Saves: Memory Stick (`ms0:/PSP/GAME/ZAIDASIM/save_a.bin`).
  - Networking: optional ad-hoc or infrastructure `sceNetInet` UDP.
  - Output: `EBOOT.PBP` (PPSSPP or CFW PSP). *Official retail PSP publishing is closed.*

### 5.12 Nintendo GameCube (Homebrew — devkitPPC + libogc)
- **External SDK required:** devkitPro `devkitPPC` + `libogc`.
- **Key porting constraints:**
  - **Big-Endian PowerPC (Gekko):** Core save/net serializers are already explicit Little-Endian. Convert `320x240` RGB565 framebuffer into GX `GX_TF_RGB565` tiled 4×4 texel blocks (tiny loop, <0.2 ms) before drawing fullscreen quad to `640x480` EFB.
  - Audio: `AESND` / `ASND` (32 kHz or 48 kHz; pass matching rate to `audio_init()`).
  - Input: `PAD_ScanPads()` supporting all **4 GameCube controller ports** natively for 4-way split-screen!
  - Saves: SD Gecko / SWISS FAT (`fat:/zaidasim/save_a.bin`) or `CARD_*` Memory Card API.
  - Output: homebrew `.dol` binary (Dolphin Emulator or homebrew GameCube/Wii). *Official retail GameCube publishing is closed.*

---

## 6. Deploying the Online Crossplay Relay (`tools/net_relay.js`)

The relay has **zero npm dependencies** and uses Node's built-in `http` + `crypto`:

```sh
# Local LAN test
node tools/net_relay.js 8765
# Health check
curl http://127.0.0.1:8765/health
```

For public internet crossplay (JioGames / Web / Android / iOS / PC):
1. Deploy `tools/net_relay.js` on a small VPS/container (Node 20+).
2. Place it behind a reverse proxy (Caddy / Nginx / Cloudflare) providing **HTTPS / WSS (`wss://relay.yourdomain.com/?room=ZASIM1`)** — browsers and KaiOS require `wss://` on `https://` origins.
3. Keep rate limits and packet caps enabled (`MAX_FRAME_BYTES=256`, `MAX_PACKET_BYTES=128`, `MAX_PEERS_PER_ROOM=16`, magic `0x5A41` check).
