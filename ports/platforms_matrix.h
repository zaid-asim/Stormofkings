#ifndef RELIC_PLATFORMS_MATRIX_H
#define RELIC_PLATFORMS_MATRIX_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* =========================================================================
 * Zaid Asim — Compile-Clean Multi-Platform Porting Matrix (Pure ISO C99)
 *
 * Strictly zero OS headers, zero floats, zero dynamic heap, zero mutable
 * globals. Documents honest build readiness, target tiers, HAL backends,
 * memory budgets, and transport capabilities across all 12 platforms.
 * ========================================================================= */

typedef enum {
    PLAT_HTML5_JIO_KAIOS = 0,
    PLAT_ANDROID         = 1,
    PLAT_IOS             = 2,
    PLAT_WINDOWS         = 3,
    PLAT_LINUX_PC        = 4,
    PLAT_FREEBSD         = 5,
    PLAT_ARM_LINUX_FB    = 6,
    PLAT_PS1             = 7,
    PLAT_PS2             = 8,
    PLAT_PS3             = 9,
    PLAT_PSP             = 10,
    PLAT_GAMECUBE        = 11,
    PLAT_COUNT           = 12
} RelicPlatformId;

typedef enum {
    TIER_0_ULTRA   = 0, /* <= 128 KB RAM / micro displays */
    TIER_1_CLASSIC = 1, /* 350 KB RAM, 320x240 4bpp->RGB565 software blitter */
    TIER_2_HD      = 2, /* 2D HW accel / OpenGL ES / GX / RSX */
    TIER_3_DESKTOP = 3  /* Full desktop window + HW scaling + Tier 1 toggle */
} RelicRenderTier;

typedef enum {
    BUILD_STATUS_NATIVE_VERIFIED = 0, /* Compiles & runs natively in this VM right now */
    BUILD_STATUS_PORT_HAL_READY  = 1, /* Pure C99 core ready; requires external SDK/toolchain */
    BUILD_STATUS_HOMEBREW_PORT   = 2  /* Requires community/vendor console SDK + custom HAL */
} RelicBuildStatus;

/* Capability bitmask flags */
#define PLAT_CAP_SPLIT4      (1U << 0) /* 1-4 local split-screen supported */
#define PLAT_CAP_TOUCH       (1U << 1) /* Touch screen / virtual pad */
#define PLAT_CAP_GAMEPAD     (1U << 2) /* Hardware gamepad / controller */
#define PLAT_CAP_NET_WS      (1U << 3) /* WebSocket relay client */
#define PLAT_CAP_NET_UDP     (1U << 4) /* Raw non-blocking UDP LAN sockets */
#define PLAT_CAP_NET_BT      (1U << 5) /* Local Bluetooth RFCOMM/BLE transport */
#define PLAT_CAP_AUDIO_PCM   (1U << 6) /* Live 16-bit PCM C99 synth output */
#define PLAT_CAP_SAVE_FS     (1U << 7) /* POSIX/native atomic filesystem saves */
#define PLAT_CAP_SAVE_WEB    (1U << 8) /* localStorage / IndexedDB save slots */

typedef struct {
    RelicPlatformId  id;
    const char      *name;
    const char      *hal_file;
    const char      *gfx_backend;
    const char      *audio_backend;
    const char      *toolchain;
    const char      *store_or_dist;
    uint16_t         screen_w;
    uint16_t         screen_h;
    uint16_t         ram_budget_kb; /* Engine arena budget in KiB (<= 350 for Tier 1) */
    uint8_t          render_tier;
    uint8_t          max_local_players;
    uint8_t          build_status;
    uint16_t         cap_flags;
    uint8_t          is_little_endian; /* 1 = LE, 0 = BE (save/net always explicit LE) */
} RelicPlatformSpec;

/* Immutable ROM table describing every supported/planned target */
static const RelicPlatformSpec k_relic_platforms[PLAT_COUNT] = {
    {
        PLAT_HTML5_JIO_KAIOS,
        "HTML5 / JioGames / KaiOS",
        "src/hal/hal_wasm.c",
        "Canvas2D / WebGL RGB565",
        "WebAudio ScriptProcessor/Worklet",
        "Emscripten (emcc 3.1.x)",
        "Web / JioGames / KaiStore",
        320U, 240U, 350U,
        (uint8_t)TIER_1_CLASSIC, 4U,
        (uint8_t)BUILD_STATUS_NATIVE_VERIFIED,
        (uint16_t)(PLAT_CAP_SPLIT4 | PLAT_CAP_TOUCH | PLAT_CAP_GAMEPAD | PLAT_CAP_NET_WS | PLAT_CAP_AUDIO_PCM | PLAT_CAP_SAVE_WEB),
        1U
    },
    {
        PLAT_ANDROID,
        "Android (Phone / TV)",
        "ports/android/hal_android.c (planned)",
        "OpenGL ES 2.0 / Surface RGB565",
        "AAudio / OpenSL ES",
        "Android NDK + Gradle",
        "Google Play Store / APK",
        320U, 240U, 350U,
        (uint8_t)TIER_2_HD, 4U,
        (uint8_t)BUILD_STATUS_PORT_HAL_READY,
        (uint16_t)(PLAT_CAP_SPLIT4 | PLAT_CAP_TOUCH | PLAT_CAP_GAMEPAD | PLAT_CAP_NET_WS | PLAT_CAP_NET_UDP | PLAT_CAP_NET_BT | PLAT_CAP_AUDIO_PCM | PLAT_CAP_SAVE_FS),
        1U
    },
    {
        PLAT_IOS,
        "iOS / iPadOS",
        "ports/ios/hal_ios.m (planned)",
        "Metal / CoreAnimation RGB565",
        "AVAudioEngine / AudioQueue",
        "Xcode + iOS SDK (macOS req.)",
        "Apple App Store / TestFlight",
        320U, 240U, 350U,
        (uint8_t)TIER_2_HD, 4U,
        (uint8_t)BUILD_STATUS_PORT_HAL_READY,
        (uint16_t)(PLAT_CAP_SPLIT4 | PLAT_CAP_TOUCH | PLAT_CAP_GAMEPAD | PLAT_CAP_NET_WS | PLAT_CAP_NET_UDP | PLAT_CAP_AUDIO_PCM | PLAT_CAP_SAVE_FS),
        1U
    },
    {
        PLAT_WINDOWS,
        "Windows (x86_64)",
        "src/hal/hal_pc_sdl.c or hal_win_dx.c (planned)",
        "SDL2 / Direct3D 11 RGB565",
        "SDL2 Audio / WASAPI",
        "MinGW-w64 or MSVC + DX SDK",
        "Direct .exe / itch.io / Steam",
        320U, 240U, 350U,
        (uint8_t)TIER_3_DESKTOP, 4U,
        (uint8_t)BUILD_STATUS_PORT_HAL_READY,
        (uint16_t)(PLAT_CAP_SPLIT4 | PLAT_CAP_GAMEPAD | PLAT_CAP_NET_WS | PLAT_CAP_NET_UDP | PLAT_CAP_AUDIO_PCM | PLAT_CAP_SAVE_FS),
        1U
    },
    {
        PLAT_LINUX_PC,
        "Linux PC (x86_64)",
        "src/hal/hal_pc_sdl.c",
        "SDL2 Streaming RGB565",
        "SDL2 Audio (ALSA/Pulse/PipeWire)",
        "gcc + pkg-config sdl2",
        "Native ELF / AppImage / Flatpak",
        320U, 240U, 350U,
        (uint8_t)TIER_3_DESKTOP, 4U,
        (uint8_t)BUILD_STATUS_NATIVE_VERIFIED,
        (uint16_t)(PLAT_CAP_SPLIT4 | PLAT_CAP_GAMEPAD | PLAT_CAP_NET_WS | PLAT_CAP_NET_UDP | PLAT_CAP_NET_BT | PLAT_CAP_AUDIO_PCM | PLAT_CAP_SAVE_FS),
        1U
    },
    {
        PLAT_FREEBSD,
        "FreeBSD (amd64)",
        "src/hal/hal_pc_sdl.c",
        "SDL2 Streaming RGB565",
        "SDL2 Audio (OSS)",
        "clang/gcc + devel/sdl20",
        "Native ELF / FreeBSD Ports",
        320U, 240U, 350U,
        (uint8_t)TIER_3_DESKTOP, 4U,
        (uint8_t)BUILD_STATUS_PORT_HAL_READY,
        (uint16_t)(PLAT_CAP_SPLIT4 | PLAT_CAP_GAMEPAD | PLAT_CAP_NET_WS | PLAT_CAP_NET_UDP | PLAT_CAP_AUDIO_PCM | PLAT_CAP_SAVE_FS),
        1U
    },
    {
        PLAT_ARM_LINUX_FB,
        "ARM Linux / STB (/dev/fb0)",
        "ports/linux_fb/hal_linux_fb.c (planned)",
        "Bare-metal /dev/fb0 or DRM/KMS",
        "ALSA PCM (snd_pcm)",
        "aarch64/armhf-linux-gnueabihf-gcc",
        "Static Binary / STB Firmware",
        320U, 240U, 350U,
        (uint8_t)TIER_1_CLASSIC, 4U,
        (uint8_t)BUILD_STATUS_PORT_HAL_READY,
        (uint16_t)(PLAT_CAP_SPLIT4 | PLAT_CAP_GAMEPAD | PLAT_CAP_NET_WS | PLAT_CAP_NET_UDP | PLAT_CAP_NET_BT | PLAT_CAP_AUDIO_PCM | PLAT_CAP_SAVE_FS),
        1U
    },
    {
        PLAT_PS1,
        "PlayStation 1 (MIPS R3000A)",
        "ports/ps1/hal_ps1.c (planned)",
        "GPU 16-bit BGR555 (convert RGB565)",
        "SPU ADPCM/PCM stream",
        "PSn00bSDK (mipsel-none-elf)",
        "Homebrew ISO / CUE",
        320U, 240U, 350U,
        (uint8_t)TIER_1_CLASSIC, 2U,
        (uint8_t)BUILD_STATUS_HOMEBREW_PORT,
        (uint16_t)(PLAT_CAP_GAMEPAD | PLAT_CAP_AUDIO_PCM | PLAT_CAP_SAVE_FS),
        1U
    },
    {
        PLAT_PS2,
        "PlayStation 2 (Emotion Engine)",
        "ports/ps2/hal_ps2.c (planned)",
        "GS DMA RGB565 / 16-bit texture",
        "IOP audsrv PCM",
        "PS2SDK (ee-gcc)",
        "Homebrew ELF / ISO",
        320U, 240U, 350U,
        (uint8_t)TIER_1_CLASSIC, 4U,
        (uint8_t)BUILD_STATUS_HOMEBREW_PORT,
        (uint16_t)(PLAT_CAP_SPLIT4 | PLAT_CAP_GAMEPAD | PLAT_CAP_NET_UDP | PLAT_CAP_AUDIO_PCM | PLAT_CAP_SAVE_FS),
        1U
    },
    {
        PLAT_PS3,
        "PlayStation 3 (Cell PPU, BE)",
        "ports/ps3/hal_ps3.c (planned)",
        "RSX / GCM 32-bit scaled quad",
        "PSL1GHT audioOut",
        "PSL1GHT (powerpc64-ps3-elf)",
        "Homebrew SELF / PKG",
        320U, 240U, 350U,
        (uint8_t)TIER_2_HD, 4U,
        (uint8_t)BUILD_STATUS_HOMEBREW_PORT,
        (uint16_t)(PLAT_CAP_SPLIT4 | PLAT_CAP_GAMEPAD | PLAT_CAP_NET_UDP | PLAT_CAP_NET_WS | PLAT_CAP_AUDIO_PCM | PLAT_CAP_SAVE_FS),
        0U /* Big-endian host CPU: LE codecs already safe! */
    },
    {
        PLAT_PSP,
        "PlayStation Portable (MIPS)",
        "ports/psp/hal_psp.c (planned)",
        "sceGu RGB565 texture (480x272)",
        "sceAudioOutputPanned",
        "pspsdk (psp-gcc)",
        "Homebrew EBOOT.PBP",
        320U, 240U, 350U,
        (uint8_t)TIER_1_CLASSIC, 1U,
        (uint8_t)BUILD_STATUS_HOMEBREW_PORT,
        (uint16_t)(PLAT_CAP_GAMEPAD | PLAT_CAP_NET_UDP | PLAT_CAP_AUDIO_PCM | PLAT_CAP_SAVE_FS),
        1U
    },
    {
        PLAT_GAMECUBE,
        "Nintendo GameCube (PowerPC, BE)",
        "ports/gamecube/hal_gc.c (planned)",
        "GX RGB565 texture (640x480)",
        "libogc AESND / ASND PCM",
        "devkitPPC + libogc",
        "Homebrew DOL",
        320U, 240U, 350U,
        (uint8_t)TIER_1_CLASSIC, 4U,
        (uint8_t)BUILD_STATUS_HOMEBREW_PORT,
        (uint16_t)(PLAT_CAP_SPLIT4 | PLAT_CAP_GAMEPAD | PLAT_CAP_AUDIO_PCM | PLAT_CAP_SAVE_FS),
        0U /* Big-endian host CPU: LE codecs already safe! */
    }
};

static inline const RelicPlatformSpec *relic_platform_get(RelicPlatformId id) {
    size_t idx = (size_t)id;
    if (idx >= (size_t)PLAT_COUNT) {
        return NULL;
    }
    return &k_relic_platforms[idx];
}

static inline uint32_t relic_platform_count_by_status(RelicBuildStatus status) {
    uint32_t n = 0U;
    size_t i;
    for (i = 0U; i < (size_t)PLAT_COUNT; i++) {
        if (k_relic_platforms[i].build_status == (uint8_t)status) {
            n++;
        }
    }
    return n;
}

#endif /* RELIC_PLATFORMS_MATRIX_H */
