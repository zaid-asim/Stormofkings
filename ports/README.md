# Zaid Asim — Multi-Platform Ports & HAL Integration

This directory holds platform metadata, packaging manifests, and porting blueprints for **Zaid Asim** (`Stormofkings`).

> **Honesty Note:** Only targets marked `BUILD_STATUS_NATIVE_VERIFIED` compile and run natively inside this Linux VM today. All other targets require external vendor/community SDKs, cross-compilers, signing keys, or developer accounts. No fake console binaries or mocked store uploads exist in this repository.

## Contents

- [`platforms_matrix.h`](platforms_matrix.h) — Pure ISO C99 immutable target matrix covering all 12 platforms (`-std=c99 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow` clean; zero OS headers, zero floats, zero heap, zero mutable globals).
- [`jiogames/manifest.webapp`](jiogames/manifest.webapp) — KaiOS / JioGames web app manifest template for packaging `builds/v12/` (requires supplying PNG icons at `/icons/icon-{56,112,128}.png` before submission).

## What Builds Natively Right Now in This VM

| Target | Command | Output | Runtime Memory |
|---|---|---|---|
| **HTML5 / WASM** (`builds/v12`) | `make wasm` | `builds/v12/{index.html,zaid_asim.js,zaid_asim.wasm,assets_tier1.rpak}` | 350 KB Engine Arena (`INITIAL_MEMORY=2 MB`) |
| **Linux PC (SDL2)** | `make pc` | `build/zaid_asim` | 350 KB Engine Arena |
| **Headless Dedicated Server** | `make server` | `build/zaid_asim_server` | **102 KB** Arena (`<= 128 KB`, zero `MediaArena`) |
| **WebSocket Room Relay** | `node tools/net_relay.js 8765` | Zero-dep Node.js WS relay | Lightweight room-code forwarder (`MAX_PACKET_BYTES=128`) |

## Required HAL Contract (`src/hal/hal.h`)

To bring up **any** new platform, implement only the 8 callbacks in [`../src/hal/hal.h`](../src/hal/hal.h) and link against `CORE_SRCS` from [`../Makefile`](../Makefile):

1. `uint32_t hal_time_us(void)` — Monotonic microsecond clock (used for fixed `16666 us` 60 Hz accumulator).
2. `void hal_sleep_us(uint32_t us)` — Optional yield/sleep to avoid busy-spinning.
3. `void *hal_alloc_block(size_t bytes)` — Called **once** at startup (`350 KB` Tier 1, or `102 KB` headless).
4. `void hal_free_block(void *ptr)` — Called **once** at shutdown.
5. `uint8_t hal_poll_inputs(uint16_t out_pads[4])` — Maps device controls into the shared 9-bit `BTN_*` mask (`BTN_UP..BTN_DASH`) for up to 4 local players.
6. `bool hal_storage_read(const char *slot_name, uint8_t *buf, size_t max_len, size_t *out_len)` — Loads A/B save slots (`save_a.bin` / `save_b.bin`).
7. `bool hal_storage_write_atomic(const char *slot_name, const uint8_t *buf, size_t len)` — Writes temp file + atomic rename (or `localStorage`/IndexedDB/memcard commit).
8. `bool hal_audio_init(uint32_t sample_rate, uint8_t channels, HalAudioCallback cb, void *user_ctx)` — Opens signed 16-bit PCM output (`22050 Hz`, stereo) and pulls samples from `audio_render_block()`.

Optional multiplayer hookup: implement `NetTransportVTable` (`open`, `close`, `send_packet`, `recv_packet`) strictly **non-blocking** and pass it to `net_session_init()` in [`../src/net/mod_net.h`](../src/net/mod_net.h).

## Core Endianness & Video Notes for Console Ports

- **Framebuffer:** `render_sw_get_framebuffer()` returns a `320x240` `uint16_t` **RGB565** buffer (`153,600 B`).
  - On **PS1**, convert RGB565 → BGR555 before uploading to VRAM (`r5`, `g5`, `b5` bit-shift).
  - On **PS3 / GameCube** (Big-Endian PowerPC), the core save (`mod_persist.c`) and netcode (`mod_net.c`) already serialize all multi-byte values explicitly in Little-Endian (`write_u16_le` / `write_u32_le`). Only display texture upload needs endian awareness if the GPU expects swapped halfwords.
- **Audio:** `audio_render_block()` outputs pure integer Q15 stereo `int16_t` PCM frames with **zero audio files** and **zero floats**.

For full step-by-step build commands, control mappings, signing, and store submission checklists across all 12 platforms, see [`../docs/PLATFORM_PORTING_AND_PUBLISH_GUIDE.md`](../docs/PLATFORM_PORTING_AND_PUBLISH_GUIDE.md).
