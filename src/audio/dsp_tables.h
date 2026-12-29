#ifndef RELIC_DSP_TABLES_H
#define RELIC_DSP_TABLES_H

#include <stdint.h>
#include <stddef.h>

/* =========================================================================
 * Canonical Tier 1 Audio Constants (docs/03_SYNTH_SPEC.md v2.0 + v1.1 patch)
 * ========================================================================= */
#define AUDIO_MUSIC_CHANNELS      6U
#define AUDIO_SFX_CHANNELS        2U
#define AUDIO_AMB_CHANNELS        2U
#define AUDIO_TOTAL_CHANNELS      (AUDIO_MUSIC_CHANNELS + AUDIO_SFX_CHANNELS + AUDIO_AMB_CHANNELS) /* 10 */

#define AUDIO_KS_VOICES           4U
#ifndef AUDIO_KS_BUF_LEN
#define AUDIO_KS_BUF_LEN          512U  /* Fits down to E2 (82 Hz) cleanly at 22,050 Hz */
#endif
#define AUDIO_ECHO_LEN            4096U /* ~185 ms 1-tap cavern/temple echo @ 22,050 Hz */
#define AUDIO_SVF_LUT_SIZE        32U

/* Synth Engine Types */
enum {
    AUDIO_ENG_FM   = 0,
    AUDIO_ENG_KS   = 1,
    AUDIO_ENG_SUB  = 2,
    AUDIO_ENG_PERC = 3
};

/* Subtractive wave shapes */
enum {
    AUDIO_WAVE_TRI = 0,
    AUDIO_WAVE_SAW = 1,
    AUDIO_WAVE_PWM = 2
};

/* Instrument Patch IDs */
enum {
    PATCH_OCARINA      = 0,
    PATCH_ORGAN        = 1,
    PATCH_BELL         = 2,
    PATCH_BRASS        = 3,
    PATCH_HOLLOW_FLUTE = 4,
    PATCH_HARP         = 5,
    PATCH_LUTE         = 6,
    PATCH_PIZZICATO    = 7,
    PATCH_CELLO_BASS   = 8,
    PATCH_WAR_DRUM     = 9,
    PATCH_BOSS_LEAD    = 10,
    PATCH_COUNT        = 11
};

/* Layer activation bitmasks for SongSection tracks */
#define LAYER_BASE    (1U << 0)
#define LAYER_DAY     (1U << 1)
#define LAYER_DUSK    (1U << 2)
#define LAYER_INV     (1U << 3)
#define LAYER_HUNT    (1U << 4)
#define LAYER_PHASE2  (1U << 5)

/* Pattern event sentinels */
#define NOTE_OFF_EVT  0xFEU
#define NOTE_END_EVT  0xFFU
#define PAT_SILENT    0xFFFFU

/* =========================================================================
 * ROM InstrumentPatch (natural C layout, read-only)
 * ========================================================================= */
typedef struct {
    uint8_t  engine;         /* AUDIO_ENG_* */
    uint8_t  wave;           /* AUDIO_WAVE_* for SUB, or pick style for KS */
    uint8_t  car_ratio;      /* FM carrier harmonic ratio */
    uint8_t  mod_ratio;      /* FM modulator harmonic ratio */
    uint8_t  feedback_amt;   /* FM modulator self-feedback (0..7) */
    uint8_t  mod_index;      /* FM modulation depth (0..15) */
    uint8_t  vibrato_depth;  /* Delayed 5.2 Hz vibrato depth (0..15) */
    uint8_t  breath_amt;     /* Onset breath puff level (0..31) */
    uint8_t  ks_damping_q8;  /* Karplus-Strong damping (e.g. 253 harp, 238 pizz) */
    uint8_t  filter_idx;     /* Default SVF cutoff index into AUDIO_SVF_REF_HZ (0..31) */
    uint8_t  filter_q_idx;   /* 0=gentle, 1=medium, 2=warm resonant */
    uint8_t  base_gain_q8;   /* Patch trim gain (0..255) */
    uint16_t attack_rate;    /* Linear attack step per 16-sample control tick (Q15) */
    uint16_t decay_coeff;    /* Exponential decay coeff (Q12) */
    uint16_t sustain_q15;    /* Sustain target (0..32767) */
    uint16_t release_coeff;  /* Exponential release coeff (Q12) */
    uint16_t mod_attack;     /* Modulator envelope attack step */
    uint16_t mod_decay;      /* Modulator envelope decay coeff (Q12) */
    uint16_t mod_sustain;    /* Modulator envelope sustain (0..32767) */
    uint8_t  default_pan;    /* 0=L, 128=C, 255=R */
    uint8_t  is_perc;        /* 1 if percussion channel (attenuated indoors) */
} InstrumentPatch;

/* Macro-Arrangement Section (natural C struct, no packed attribute) */
typedef struct {
    uint16_t pattern_id[AUDIO_MUSIC_CHANNELS];
    int8_t   transpose[AUDIO_MUSIC_CHANNELS];
    uint8_t  layer_mask[AUDIO_MUSIC_CHANNELS];
    uint8_t  bars;
    uint8_t  repeat_count;
} SongSection;

/* Song Metadata */
typedef struct {
    uint8_t            zone_id;
    uint8_t            bpm_day;
    uint8_t            bpm_dusk;
    uint8_t            reverb_send_q8;   /* Default room echo send 0..255 */
    uint8_t            section_count;
    uint8_t            track_patch[AUDIO_MUSIC_CHANNELS];
    uint8_t            track_pan[AUDIO_MUSIC_CHANNELS];
    uint8_t            track_gain_q8[AUDIO_MUSIC_CHANNELS];
    const SongSection *sections;
} SongDef;

/* =========================================================================
 * Q15 Sine LUT (256 entries, 512 bytes ROM)
 * ========================================================================= */
static const int16_t AUDIO_SIN_LUT[256] = {
    0, 804, 1608, 2410, 3212, 4011, 4808, 5602,
    6393, 7179, 7962, 8739, 9512, 10278, 11039, 11793,
    12539, 13279, 14010, 14732, 15446, 16151, 16846, 17530,
    18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594,
    23170, 23731, 24279, 24811, 25329, 25832, 26319, 26790,
    27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956,
    30273, 30571, 30852, 31113, 31356, 31580, 31785, 31971,
    32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757,
    32767, 32757, 32728, 32678, 32609, 32521, 32412, 32285,
    32137, 31971, 31785, 31580, 31356, 31113, 30852, 30571,
    30273, 29956, 29621, 29268, 28898, 28510, 28105, 27683,
    27245, 26790, 26319, 25832, 25329, 24811, 24279, 23731,
    23170, 22594, 22005, 21403, 20787, 20159, 19519, 18868,
    18204, 17530, 16846, 16151, 15446, 14732, 14010, 13279,
    12539, 11793, 11039, 10278, 9512, 8739, 7962, 7179,
    6393, 5602, 4808, 4011, 3212, 2410, 1608, 804,
    0, -804, -1608, -2410, -3212, -4011, -4808, -5602,
    -6393, -7179, -7962, -8739, -9512, -10278, -11039, -11793,
    -12539, -13279, -14010, -14732, -15446, -16151, -16846, -17530,
    -18204, -18868, -19519, -20159, -20787, -21403, -22005, -22594,
    -23170, -23731, -24279, -24811, -25329, -25832, -26319, -26790,
    -27245, -27683, -28105, -28510, -28898, -29268, -29621, -29956,
    -30273, -30571, -30852, -31113, -31356, -31580, -31785, -31971,
    -32137, -32285, -32412, -32521, -32609, -32678, -32728, -32757,
    -32767, -32757, -32728, -32678, -32609, -32521, -32412, -32285,
    -32137, -31971, -31785, -31580, -31356, -31113, -30852, -30571,
    -30273, -29956, -29621, -29268, -28898, -28510, -28105, -27683,
    -27245, -26790, -26319, -25832, -25329, -24811, -24279, -23731,
    -23170, -22594, -22005, -21403, -20787, -20159, -19519, -18868,
    -18204, -17530, -16846, -16151, -15446, -14732, -14010, -13279,
    -12539, -11793, -11039, -10278, -9512, -8739, -7962, -7179,
    -6393, -5602, -4808, -4011, -3212, -2410, -1608, -804
};

/* =========================================================================
 * Perceptual Logarithmic Volume Curve (-60 dB to 0 dB, 256 entries)
 * ========================================================================= */
static const uint16_t AUDIO_VOL_LUT[256] = {
    0, 34, 35, 36, 37, 38, 39, 40,
    41, 42, 43, 44, 45, 47, 48, 49,
    51, 52, 53, 55, 56, 58, 59, 61,
    63, 64, 66, 68, 70, 72, 74, 76,
    78, 80, 82, 85, 87, 89, 92, 94,
    97, 99, 102, 105, 108, 111, 114, 117,
    120, 124, 127, 130, 134, 138, 141, 145,
    149, 153, 158, 162, 166, 171, 176, 181,
    186, 191, 196, 201, 207, 212, 218, 224,
    230, 237, 243, 250, 257, 264, 271, 279,
    286, 294, 302, 310, 319, 328, 337, 346,
    355, 365, 375, 386, 396, 407, 418, 430,
    441, 454, 466, 479, 492, 505, 519, 534,
    548, 563, 579, 595, 611, 628, 645, 663,
    681, 700, 719, 739, 759, 780, 801, 823,
    846, 869, 893, 917, 942, 968, 995, 1022,
    1050, 1079, 1109, 1139, 1171, 1203, 1236, 1270,
    1304, 1340, 1377, 1415, 1454, 1494, 1535, 1577,
    1620, 1665, 1710, 1757, 1806, 1855, 1906, 1958,
    2012, 2067, 2124, 2183, 2242, 2304, 2367, 2432,
    2499, 2568, 2638, 2711, 2785, 2862, 2940, 3021,
    3104, 3189, 3277, 3367, 3459, 3554, 3652, 3752,
    3855, 3961, 4070, 4181, 4296, 4414, 4535, 4660,
    4788, 4919, 5054, 5193, 5336, 5482, 5633, 5788,
    5946, 6110, 6278, 6450, 6627, 6809, 6996, 7188,
    7385, 7588, 7797, 8011, 8231, 8457, 8689, 8928,
    9173, 9425, 9683, 9949, 10222, 10503, 10792, 11088,
    11392, 11705, 12027, 12357, 12696, 13045, 13403, 13771,
    14149, 14538, 14937, 15347, 15768, 16201, 16646, 17103,
    17573, 18056, 18551, 19061, 19584, 20122, 20675, 21242,
    21826, 22425, 23041, 23673, 24323, 24991, 25678, 26383,
    27107, 27851, 28616, 29402, 30209, 31039, 31891, 32767
};

/* =========================================================================
 * Q0.32 MIDI Phase Increments @ 22,050 Hz (A4 = 440 Hz, 128 entries)
 * ========================================================================= */
static const uint32_t AUDIO_MIDI_INC_22050[128] = {
    1592507u, 1687203u, 1787529u, 1893821u,
    2006434u, 2125742u, 2252146u, 2386065u,
    2527948u, 2678268u, 2837526u, 3006254u,
    3185015u, 3374406u, 3575058u, 3787642u,
    4012867u, 4251485u, 4504291u, 4772130u,
    5055896u, 5356535u, 5675051u, 6012507u,
    6370030u, 6748811u, 7150117u, 7575285u,
    8025735u, 8502970u, 9008582u, 9544261u,
    10111792u, 10713070u, 11350103u, 12025015u,
    12740059u, 13497623u, 14300233u, 15150569u,
    16051469u, 17005939u, 18017165u, 19088521u,
    20223584u, 21426141u, 22700205u, 24050030u,
    25480119u, 26995246u, 28600467u, 30301139u,
    32102938u, 34011878u, 36034330u, 38177043u,
    40447168u, 42852281u, 45400411u, 48100060u,
    50960238u, 53990491u, 57200933u, 60602278u,
    64205876u, 68023757u, 72068660u, 76354085u,
    80894335u, 85704563u, 90800821u, 96200119u,
    101920476u, 107980983u, 114401866u, 121204555u,
    128411753u, 136047513u, 144137319u, 152708170u,
    161788671u, 171409126u, 181601643u, 192400238u,
    203840952u, 215961966u, 228803732u, 242409110u,
    256823506u, 272095026u, 288274639u, 305416341u,
    323577341u, 342818251u, 363203285u, 384800477u,
    407681904u, 431923931u, 457607465u, 484818220u,
    513647012u, 544190053u, 576549277u, 610832681u,
    647154683u, 685636503u, 726406571u, 769600953u,
    815363807u, 863847862u, 915214929u, 969636441u,
    1027294024u, 1088380105u, 1153098554u, 1221665363u,
    1294309365u, 1371273005u, 1452813141u, 1539201906u,
    1630727614u, 1727695724u, 1830429858u, 1939272882u,
    2054588048u, 2176760211u, 2306197109u, 2443330725u
};

/* Reference cutoff frequencies (Hz) converted into sample-rate-accurate SVF f_q12 in audio_init() */
static const uint16_t AUDIO_SVF_REF_HZ[AUDIO_SVF_LUT_SIZE] = {
    65u,   95u,   130u,  180u,  220u,  280u,  360u,  450u,
    580u,  720u,  880u,  1050u, 1250u, 1500u, 1800u, 2150u,
    2600u, 3100u, 3600u, 4200u, 4800u, 5600u, 6500u, 7600u,
    8800u, 10200u,11800u,13500u,15000u,16500u,17500u,18000u
};

/* Helper: well-defined arithmetic right shift toward zero (avoids UB on negatives) */
static inline int32_t audio_sar(int32_t x, uint8_t shift) {
    if (x >= 0) {
        return (int32_t)((uint32_t)x >> shift);
    }
    {
        uint32_t mag = 0u - (uint32_t)x;
        return -(int32_t)(mag >> shift);
    }
}

/* Linearly interpolated Q15 sine lookup */
static inline int16_t audio_lut_sin_interp(uint32_t phase) {
    uint8_t idx  = (uint8_t)(phase >> 24);
    uint8_t frac = (uint8_t)(phase >> 16);
    int32_t a = (int32_t)AUDIO_SIN_LUT[idx];
    int32_t b = (int32_t)AUDIO_SIN_LUT[(uint8_t)(idx + 1u)];
    return (int16_t)(a + audio_sar((b - a) * (int32_t)frac, 8u));
}

/* Scale Q0.32 MIDI phase increment cleanly for any sample rate (11025/22050/44100/48000) */
static inline uint32_t audio_midi_inc_for_sr(uint8_t midi_note, uint32_t sample_rate) {
    uint64_t inc;
    if (midi_note > 127u) {
        midi_note = 127u;
    }
    if (sample_rate == 0u || sample_rate == 22050u) {
        return AUDIO_MIDI_INC_22050[midi_note];
    }
    inc = ((uint64_t)AUDIO_MIDI_INC_22050[midi_note] * 22050ULL + (uint64_t)(sample_rate >> 1)) /
          (uint64_t)sample_rate;
    if (inc > 0x7FFFFFFFULL) {
        inc = 0x7FFFFFFFULL;
    }
    return (uint32_t)inc;
}

/* Compute sample-rate-accurate Chamberlin SVF f_q12 = 2 * sin(pi * fc / fs) * 4096 */
static inline int32_t audio_calc_svf_f_q12(uint32_t cutoff_hz, uint32_t sample_rate) {
    uint32_t max_hz;
    uint32_t phase;
    int32_t  s_q15;
    int32_t  f_q12;
    if (sample_rate == 0u) {
        return 256;
    }
    /* Keep cutoff inside unconditional stability window of fixed-point Chamberlin SVF */
    max_hz = (sample_rate * 20u) / 100u;
    if (cutoff_hz > max_hz) {
        cutoff_hz = max_hz;
    }
    if (cutoff_hz < 30u) {
        cutoff_hz = 30u;
    }
    phase = (uint32_t)(((uint64_t)cutoff_hz << 31) / (uint64_t)sample_rate);
    s_q15 = (int32_t)audio_lut_sin_interp(phase);
    f_q12 = (int32_t)(((uint32_t)(s_q15 > 0 ? s_q15 : 0)) >> 2);
    if (f_q12 < 8) {
        f_q12 = 8;
    }
    if (f_q12 > 3400) {
        f_q12 = 3400;
    }
    return f_q12;
}

/* =========================================================================
 * ROM Instrument Patch Table (11 expressive patches, zero raw square beeps)
 * Control tick = every 16 samples (~1,378 Hz @ 22,050 Hz)
 * ========================================================================= */
static const InstrumentPatch AUDIO_PATCHES[PATCH_COUNT] = {
    /* 0: Pastoral Ocarina / Flute (FM 1:1, delayed vibrato, 8% breath noise) */
    { AUDIO_ENG_FM, 0u, 1u, 1u, 0u, 3u, 6u, 12u, 250u, 21u, 0u, 190u,
      540u, 60u, 23500u, 120u, 650u, 90u, 12000u, 128u, 0u },
    /* 1: Cathedral Organ (FM 1:2, gentle feedback, steady majestic sustain) */
    { AUDIO_ENG_FM, 0u, 1u, 2u, 2u, 4u, 2u, 0u, 250u, 18u, 0u, 145u,
      680u, 20u, 28000u, 55u, 700u, 20u, 24000u, 128u, 0u },
    /* 2: Ancient Bronze Bell (FM 2:7 inharmonic, long shimmering decay) */
    { AUDIO_ENG_FM, 0u, 2u, 7u, 1u, 9u, 0u, 0u, 250u, 24u, 0u, 155u,
      8192u, 14u, 0u, 18u, 8192u, 22u, 4000u, 148u, 0u },
    /* 3: Heroic Brass Horn (FM 1:1, feedback 5, 65 ms warm swell) */
    { AUDIO_ENG_FM, 0u, 1u, 1u, 5u, 7u, 4u, 4u, 250u, 19u, 1u, 165u,
      360u, 45u, 25000u, 140u, 380u, 40u, 21000u, 128u, 0u },
    /* 4: Hollow Dungeon Flute (FM 1:3, slow 120 ms attack, dark LPF) */
    { AUDIO_ENG_FM, 0u, 1u, 3u, 1u, 3u, 5u, 14u, 250u, 13u, 0u, 185u,
      195u, 38u, 19500u, 48u, 210u, 45u, 9500u, 120u, 0u },
    /* 5: Acoustic Harp (Karplus-Strong, soft fingertip pluck, long shimmer) */
    { AUDIO_ENG_KS, 0u, 1u, 1u, 0u, 0u, 0u, 0u, 253u, 22u, 0u, 200u,
      8192u, 18u, 10000u, 40u, 0u, 0u, 0u, 108u, 0u },
    /* 6: Medieval Lute (Karplus-Strong, wooden pick brightness) */
    { AUDIO_ENG_KS, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 249u, 21u, 0u, 195u,
      8192u, 28u, 8000u, 65u, 0u, 0u, 0u, 148u, 0u },
    /* 7: Dungeon Pizzicato (Karplus-Strong, woody muted pluck) */
    { AUDIO_ENG_KS, 2u, 1u, 1u, 0u, 0u, 0u, 0u, 238u, 15u, 0u, 215u,
      8192u, 80u, 2000u, 180u, 0u, 0u, 0u, 152u, 0u },
    /* 8: Warm Cello Bass (Subtractive triangle+saw through warm SVF) */
    { AUDIO_ENG_SUB, AUDIO_WAVE_TRI, 1u, 1u, 0u, 0u, 2u, 0u, 250u, 8u, 0u, 185u,
      460u, 42u, 24500u, 90u, 0u, 0u, 0u, 128u, 0u },
    /* 9: Temple War Drum / Frame Snare / Shaker (LFSR + pitch-swept body) */
    { AUDIO_ENG_PERC, 0u, 1u, 1u, 0u, 0u, 0u, 0u, 250u, 18u, 1u, 180u,
      16384u, 90u, 0u, 140u, 0u, 0u, 0u, 128u, 1u },
    /* 10: Gym Guardian Lead (Subtractive sawtooth through resonant SVF) */
    { AUDIO_ENG_SUB, AUDIO_WAVE_SAW, 1u, 1u, 0u, 0u, 4u, 0u, 250u, 18u, 2u, 150u,
      1400u, 55u, 21000u, 150u, 0u, 0u, 0u, 138u, 0u }
};

/* Compact 3-byte score event helper: (delta_16ths, midi_note, vel 0..15, dur_16ths 1..15) */
#define EV(d, n, v, l) (uint8_t)(d), (uint8_t)(n), (uint8_t)(((v) & 0x0FU) | (((l) & 0x0FU) << 4))
#define EV_END         NOTE_END_EVT

/* =========================================================================
 * 1. VILLAGE OVERWORLD SUITE (D Major / B Minor, 108 -> 90 BPM)
 *    Intro -> Theme A -> Theme B (Lydian lift) -> Quiet Bridge -> Reprise
 * ========================================================================= */
static const uint8_t PAT_VIL_HARP_INTRO[] = {
    /* 4 bars: Dmaj9 - Bm7 - Gmaj7 - Aadd9 rolling arpeggio */
    EV(0,50,10,6), EV(2,57,8,6), EV(2,62,9,6), EV(2,66,9,6), EV(2,64,8,6), EV(2,62,7,6), EV(2,57,7,6), EV(2,54,7,6),
    EV(2,47,10,6), EV(2,54,8,6), EV(2,59,9,6), EV(2,62,9,6), EV(2,66,9,6), EV(2,62,7,6), EV(2,59,7,6), EV(2,54,7,6),
    EV(2,43,10,6), EV(2,50,8,6), EV(2,55,9,6), EV(2,59,9,6), EV(2,62,9,6), EV(2,59,7,6), EV(2,55,7,6), EV(2,50,7,6),
    EV(2,45,10,6), EV(2,52,8,6), EV(2,57,9,6), EV(2,61,9,6), EV(2,64,10,6), EV(2,61,8,6), EV(2,57,7,6), EV(2,52,7,6),
    EV_END
};

static const uint8_t PAT_VIL_LEAD_A[] = {
    /* Noble Zelda-style D Major adventure melody (4 bars) */
    EV(0,74,12,6), EV(6,73,10,2), EV(2,74,11,4), EV(4,78,12,4),
    EV(4,76,12,6), EV(6,74,10,2), EV(2,71,12,8),
    EV(8,71,11,4), EV(4,74,12,4), EV(4,79,13,6), EV(6,78,11,2),
    EV(2,76,12,6), EV(6,73,10,2), EV(2,74,11,8),
    EV_END
};

static const uint8_t PAT_VIL_LEAD_A2[] = {
    /* Theme A second phrase resolving cleanly (4 bars) */
    EV(0,78,13,6), EV(6,79,11,2), EV(2,81,13,6), EV(6,78,11,2),
    EV(2,76,12,4), EV(4,74,11,4), EV(4,71,12,8),
    EV(8,69,11,4), EV(4,71,11,4), EV(4,74,12,4), EV(4,76,12,4),
    EV(4,74,13,12),
    EV_END
};

static const uint8_t PAT_VIL_BASS_A[] = {
    /* Warm cello bassline: D - Bm - G - A (4 bars) */
    EV(0,38,12,12), EV(12,45,9,4),
    EV(4,47,12,12), EV(12,42,9,4),
    EV(4,43,12,12), EV(12,38,9,4),
    EV(4,45,12,12), EV(12,40,9,4),
    EV_END
};

static const uint8_t PAT_VIL_HARP_B[] = {
    /* Bright G Lydian lift: Gmaj7 - F#m7 - Em9 - A7sus4 (4 bars) */
    EV(0,55,9,6), EV(2,59,8,6), EV(2,62,9,6), EV(2,66,9,6), EV(2,69,9,6), EV(2,66,7,6), EV(2,62,7,6), EV(2,59,7,6),
    EV(2,54,9,6), EV(2,57,8,6), EV(2,61,9,6), EV(2,64,9,6), EV(2,68,8,6), EV(2,64,7,6), EV(2,61,7,6), EV(2,57,7,6),
    EV(2,52,9,6), EV(2,55,8,6), EV(2,59,9,6), EV(2,62,9,6), EV(2,66,9,6), EV(2,62,7,6), EV(2,59,7,6), EV(2,55,7,6),
    EV(2,45,9,6), EV(2,52,8,6), EV(2,57,9,6), EV(2,62,9,6), EV(2,64,9,6), EV(2,61,8,6), EV(2,57,7,6), EV(2,52,7,6),
    EV_END
};

static const uint8_t PAT_VIL_LEAD_B[] = {
    /* Theme B soaring Lydian counter-melody (4 bars) */
    EV(0,79,13,6), EV(6,78,11,2), EV(2,74,11,4), EV(4,81,13,4),
    EV(4,78,12,8), EV(8,73,11,4), EV(4,76,11,4),
    EV(4,74,12,6), EV(6,71,10,2), EV(2,67,11,4), EV(4,71,12,4),
    EV(4,73,12,6), EV(6,76,12,6), EV(6,74,12,4),
    EV_END
};

static const uint8_t PAT_VIL_COUNTER_B[] = {
    /* Gentle twin flute harmony a third/sixth below (4 bars) */
    EV(0,71,9,8), EV(8,69,9,8),
    EV(8,73,9,8), EV(8,68,8,8),
    EV(8,67,9,8), EV(8,66,8,8),
    EV(8,69,9,8), EV(8,69,8,8),
    EV_END
};

static const uint8_t PAT_VIL_LUTE_BRIDGE[] = {
    /* Intimate Quiet Bridge: B minor medieval lute solo (4 bars) */
    EV(0,59,11,4), EV(4,62,10,2), EV(2,66,11,6), EV(6,64,9,4),
    EV(4,62,10,4), EV(4,59,10,4), EV(4,57,10,8),
    EV(8,55,10,4), EV(4,59,10,2), EV(2,62,11,6), EV(6,61,9,4),
    EV(4,57,10,4), EV(4,54,9,4), EV(4,59,11,8),
    EV_END
};

static const uint8_t PAT_VIL_PERC_DAY[] = {
    /* Soft frame-drum & morning shaker groove (4 bars) */
    EV(0,36,8,2), EV(4,64,7,2), EV(4,48,7,2), EV(4,64,6,2),
    EV(4,36,8,2), EV(4,64,7,2), EV(4,48,7,2), EV(4,68,7,2),
    EV(4,36,8,2), EV(4,64,7,2), EV(4,48,7,2), EV(4,64,6,2),
    EV(4,36,9,2), EV(4,48,7,2), EV(4,64,6,2), EV(2,68,7,2), EV(2,48,6,2),
    EV_END
};

/* =========================================================================
 * 2. ANCIENT TEMPLE SANCTUARY SUITE (E Dorian, 74 BPM)
 *    Deep Organ -> Descending Harp & Bronze Bells -> Haunting Low Flute
 * ========================================================================= */
static const uint8_t PAT_TMP_ORGAN[] = {
    /* Sustained modal E Dorian organ fifths: Em - D - Cmaj7 - Bm (4 bars) */
    EV(0,40,12,15), EV(16,38,11,15), EV(16,48,11,15), EV(16,47,11,15),
    EV_END
};

static const uint8_t PAT_TMP_ORGAN_HI[] = {
    /* Upper organ harmony fifth (4 bars) */
    EV(0,59,9,15), EV(16,57,9,15), EV(16,55,9,15), EV(16,54,9,15),
    EV_END
};

static const uint8_t PAT_TMP_HARP[] = {
    /* Sparkling descending sanctuary harp arpeggios (4 bars) */
    EV(0,76,10,8), EV(4,71,9,8), EV(4,67,9,8), EV(4,64,8,8),
    EV(4,74,10,8), EV(4,69,9,8), EV(4,66,9,8), EV(4,62,8,8),
    EV(4,72,10,8), EV(4,67,9,8), EV(4,64,9,8), EV(4,59,8,8),
    EV(4,71,10,8), EV(4,66,9,8), EV(4,64,9,8), EV(4,59,9,8),
    EV_END
};

static const uint8_t PAT_TMP_BELL[] = {
    /* Resonant ancient bronze temple chimes on phrase boundaries (4 bars) */
    EV(0,64,12,15), EV(24,69,10,12), EV(24,67,11,14),
    EV_END
};

static const uint8_t PAT_TMP_FLUTE[] = {
    /* Haunting solo sanctuary bridge flute in E Dorian (4 bars) */
    EV(0,71,11,8), EV(8,74,12,4), EV(4,73,11,4),
    EV(4,71,11,10), EV(12,67,10,4),
    EV(4,69,11,8), EV(8,71,12,4), EV(4,69,10,4),
    EV(4,64,11,14),
    EV_END
};

/* =========================================================================
 * 3. ENDLESS DUNGEON ATMOSPHERIC SUITE (C Minor / Phrygian, 92 BPM)
 *    >= 30% rhythmic breathing space + Investigate/Hunt tension layers!
 * ========================================================================= */
static const uint8_t PAT_DNG_FLUTE[] = {
    /* Sparse haunting hollow flute (~50% silence for cavern drips & Stalker steps) */
    EV(4,67,10,8), EV(14,68,9,6), EV(18,63,10,8), EV(16,62,9,6),
    EV_END
};

static const uint8_t PAT_DNG_PIZZ[] = {
    /* Sparse echoing pizzicato (Phrygian b2 tension: C - Db - G - C) */
    EV(0,48,10,3), EV(8,55,9,3), EV(10,49,10,3), EV(14,48,9,3),
    EV(12,56,9,3), EV(8,55,10,3), EV(10,49,9,3),
    EV_END
};

static const uint8_t PAT_DNG_DRONE[] = {
    /* Deep breathing sub-bass cello drone with rests */
    EV(0,36,11,15), EV(24,37,10,14), EV(24,36,11,14),
    EV_END
};

static const uint8_t PAT_DNG_HEARTBEAT[] = {
    /* Tension Layer 1 (INVESTIGATE): muted low heartbeat war drum */
    EV(0,40,12,3), EV(3,40,8,2), EV(13,40,12,3), EV(3,40,8,2),
    EV(13,40,13,3), EV(3,40,9,2), EV(13,40,12,3), EV(3,40,8,2),
    EV_END
};

static const uint8_t PAT_DNG_CREEP_BASS[] = {
    /* Tension Layer 1 (INVESTIGATE): uneasy chromatic cello tick */
    EV(0,48,9,4), EV(8,49,9,4), EV(8,48,10,4), EV(8,47,9,4),
    EV(8,48,10,4), EV(8,51,9,4), EV(8,49,10,4), EV(8,43,9,4),
    EV_END
};

static const uint8_t PAT_DNG_HUNT_DRUMS[] = {
    /* Tension Layer 2 (HUNT): driving tribal war drums & frame snare */
    EV(0,36,14,2), EV(2,64,9,1), EV(2,48,12,2), EV(2,36,11,2), EV(2,36,13,2), EV(2,64,10,1), EV(2,48,13,2), EV(2,68,9,1),
    EV(2,36,14,2), EV(2,64,9,1), EV(2,48,12,2), EV(2,36,11,2), EV(2,36,14,2), EV(2,48,13,2), EV(2,36,12,2), EV(2,48,12,2),
    EV(2,36,14,2), EV(2,64,9,1), EV(2,48,12,2), EV(2,36,11,2), EV(2,36,13,2), EV(2,64,10,1), EV(2,48,13,2), EV(2,68,9,1),
    EV(2,36,15,2), EV(2,48,13,2), EV(2,36,14,2), EV(2,48,14,2), EV(2,36,14,2), EV(2,48,13,2), EV(2,36,15,2), EV(2,48,15,2),
    EV_END
};

static const uint8_t PAT_DNG_HUNT_BRASS[] = {
    /* Tension Layer 2 (HUNT): sharp low brass stabs */
    EV(0,48,13,4), EV(12,49,13,4), EV(16,48,14,4), EV(12,55,13,4), EV(12,49,14,6),
    EV_END
};

/* =========================================================================
 * 4. VILLAGE GYM GUARDIAN SUITE (A Minor -> B Minor Phase 2, 138 BPM)
 * ========================================================================= */
static const uint8_t PAT_GYM_BRASS[] = {
    /* Heroic battle fanfare: Am - F - G - E (4 bars) */
    EV(0,57,13,6), EV(6,64,13,2), EV(2,69,14,6), EV(2,67,12,2),
    EV(4,65,13,6), EV(6,64,12,2), EV(2,60,12,6), EV(6,62,12,2),
    EV(2,67,14,6), EV(6,65,12,2), EV(2,64,13,6), EV(6,62,12,2),
    EV(2,64,14,12),
    EV_END
};

static const uint8_t PAT_GYM_LEAD[] = {
    /* Agile sawtooth battle lead run (4 bars) */
    EV(0,69,12,2), EV(2,72,11,2), EV(2,76,12,2), EV(2,74,11,2), EV(2,72,12,2), EV(2,71,11,2), EV(2,69,12,4),
    EV(4,65,12,2), EV(2,69,11,2), EV(2,72,12,2), EV(2,74,12,2), EV(2,76,13,4), EV(4,72,11,4),
    EV(4,67,12,2), EV(2,71,11,2), EV(2,74,12,2), EV(2,79,13,4), EV(4,76,12,2), EV(2,74,11,2),
    EV(2,76,13,6), EV(6,74,12,2), EV(2,71,12,2), EV(2,68,12,4),
    EV_END
};

static const uint8_t PAT_GYM_BASS[] = {
    /* Driving octave battle bass (4 bars) */
    EV(0,45,13,2), EV(4,57,10,2), EV(4,45,12,2), EV(4,57,10,2),
    EV(4,41,13,2), EV(4,53,10,2), EV(4,41,12,2), EV(4,53,10,2),
    EV(4,43,13,2), EV(4,55,10,2), EV(4,43,12,2), EV(4,55,10,2),
    EV(4,40,13,2), EV(4,52,11,2), EV(4,40,13,2), EV(4,52,12,2),
    EV_END
};

static const uint8_t PAT_GYM_DRUMS[] = {
    /* Driving temple war drums + snare + offbeat shakers (4 bars) */
    EV(0,36,14,2), EV(2,64,9,1), EV(2,48,13,2), EV(2,64,9,1), EV(2,36,13,2), EV(2,64,10,1), EV(2,48,13,2), EV(2,36,11,2),
    EV(2,36,14,2), EV(2,64,9,1), EV(2,48,13,2), EV(2,64,9,1), EV(2,36,13,2), EV(2,64,10,1), EV(2,48,13,2), EV(2,36,11,2),
    EV(2,36,14,2), EV(2,64,9,1), EV(2,48,13,2), EV(2,64,9,1), EV(2,36,13,2), EV(2,64,10,1), EV(2,48,13,2), EV(2,36,11,2),
    EV(2,36,14,2), EV(2,48,13,2), EV(2,36,14,2), EV(2,48,14,2), EV(2,36,15,2), EV(2,48,14,2), EV(2,36,15,2), EV(2,48,15,2),
    EV_END
};

static const uint8_t PAT_GYM_HARP_P2[] = {
    /* Blazing Phase 2 arpeggio ostinato (transposed +2 into B minor!) */
    EV(0,69,11,2), EV(2,72,10,2), EV(2,76,11,2), EV(2,72,10,2), EV(2,69,11,2), EV(2,72,10,2), EV(2,76,11,2), EV(2,81,12,2),
    EV(2,65,11,2), EV(2,69,10,2), EV(2,72,11,2), EV(2,69,10,2), EV(2,65,11,2), EV(2,69,10,2), EV(2,72,11,2), EV(2,77,12,2),
    EV(2,67,11,2), EV(2,71,10,2), EV(2,74,11,2), EV(2,71,10,2), EV(2,67,11,2), EV(2,71,10,2), EV(2,74,11,2), EV(2,79,12,2),
    EV(2,64,11,2), EV(2,68,10,2), EV(2,71,11,2), EV(2,76,12,2), EV(2,71,10,2), EV(2,68,10,2), EV(2,64,12,2), EV(2,76,12,2),
    EV_END
};

/* Global Pattern Table */
enum {
    PID_VIL_HARP_INTRO = 0,
    PID_VIL_LEAD_A,
    PID_VIL_LEAD_A2,
    PID_VIL_BASS_A,
    PID_VIL_HARP_B,
    PID_VIL_LEAD_B,
    PID_VIL_COUNTER_B,
    PID_VIL_LUTE_BRIDGE,
    PID_VIL_PERC_DAY,
    PID_TMP_ORGAN,
    PID_TMP_ORGAN_HI,
    PID_TMP_HARP,
    PID_TMP_BELL,
    PID_TMP_FLUTE,
    PID_DNG_FLUTE,
    PID_DNG_PIZZ,
    PID_DNG_DRONE,
    PID_DNG_HEARTBEAT,
    PID_DNG_CREEP_BASS,
    PID_DNG_HUNT_DRUMS,
    PID_DNG_HUNT_BRASS,
    PID_GYM_BRASS,
    PID_GYM_LEAD,
    PID_GYM_BASS,
    PID_GYM_DRUMS,
    PID_GYM_HARP_P2,
    PID_COUNT
};

static const uint8_t *const AUDIO_PATTERNS[PID_COUNT] = {
    PAT_VIL_HARP_INTRO,
    PAT_VIL_LEAD_A,
    PAT_VIL_LEAD_A2,
    PAT_VIL_BASS_A,
    PAT_VIL_HARP_B,
    PAT_VIL_LEAD_B,
    PAT_VIL_COUNTER_B,
    PAT_VIL_LUTE_BRIDGE,
    PAT_VIL_PERC_DAY,
    PAT_TMP_ORGAN,
    PAT_TMP_ORGAN_HI,
    PAT_TMP_HARP,
    PAT_TMP_BELL,
    PAT_TMP_FLUTE,
    PAT_DNG_FLUTE,
    PAT_DNG_PIZZ,
    PAT_DNG_DRONE,
    PAT_DNG_HEARTBEAT,
    PAT_DNG_CREEP_BASS,
    PAT_DNG_HUNT_DRUMS,
    PAT_DNG_HUNT_BRASS,
    PAT_GYM_BRASS,
    PAT_GYM_LEAD,
    PAT_GYM_BASS,
    PAT_GYM_DRUMS,
    PAT_GYM_HARP_P2
};

/* =========================================================================
 * Macro-Arranged Sections for All 4 Major Suites
 * Track order (6 music channels): [0]=Lead, [1]=Harmony/Bell, [2]=Harp/Lute,
 *                                 [3]=Bass/Drone, [4]=Tension/Sub, [5]=Perc
 * ========================================================================= */
static const SongSection SECS_VILLAGE[] = {
    /* Intro (8 bars): sunlit solo KS harp */
    { { PAT_SILENT, PAT_SILENT, PID_VIL_HARP_INTRO, PAT_SILENT, PAT_SILENT, PAT_SILENT },
      { 0, 0, 0, 0, 0, 0 },
      { 0, 0, LAYER_BASE, 0, 0, 0 }, 4u, 2u },
    /* Theme A1 (8 bars): Ocarina + Harp + Cello Bass */
    { { PID_VIL_LEAD_A, PAT_SILENT, PID_VIL_HARP_INTRO, PID_VIL_BASS_A, PAT_SILENT, PID_VIL_PERC_DAY },
      { 0, 0, 0, 0, 0, 0 },
      { LAYER_BASE, 0, LAYER_BASE, LAYER_BASE, 0, LAYER_DAY }, 4u, 2u },
    /* Theme A2 (8 bars): soaring resolution */
    { { PID_VIL_LEAD_A2, PAT_SILENT, PID_VIL_HARP_INTRO, PID_VIL_BASS_A, PAT_SILENT, PID_VIL_PERC_DAY },
      { 0, 0, 0, 0, 0, 0 },
      { LAYER_BASE, 0, LAYER_BASE, LAYER_BASE, 0, LAYER_DAY }, 4u, 2u },
    /* Theme B (8 bars): bright Lydian lift + twin flute counter-melody */
    { { PID_VIL_LEAD_B, PID_VIL_COUNTER_B, PID_VIL_HARP_B, PID_VIL_BASS_A, PAT_SILENT, PID_VIL_PERC_DAY },
      { 0, 0, 0, 0, 0, 0 },
      { LAYER_BASE, LAYER_DAY, LAYER_BASE, LAYER_BASE, 0, LAYER_DAY }, 4u, 2u },
    /* Quiet Bridge (12 bars): drums & bass drop out for intimate lute solo */
    { { PAT_SILENT, PID_VIL_LUTE_BRIDGE, PAT_SILENT, PAT_SILENT, PID_VIL_LUTE_BRIDGE, PAT_SILENT },
      { 0, 0, 0, 0, -12, 0 },
      { 0, LAYER_BASE, 0, 0, LAYER_DUSK, 0 }, 4u, 3u },
    /* Reprise & Gentle Cadence (8 bars) */
    { { PID_VIL_LEAD_A2, PID_VIL_COUNTER_B, PID_VIL_HARP_INTRO, PID_VIL_BASS_A, PAT_SILENT, PID_VIL_PERC_DAY },
      { 0, 0, 0, 0, 0, 0 },
      { LAYER_BASE, LAYER_DAY, LAYER_BASE, LAYER_BASE, 0, LAYER_DAY }, 4u, 2u }
};

static const SongSection SECS_TEMPLE[] = {
    /* Intro (8 bars): sustained Cathedral Organ fifths */
    { { PAT_SILENT, PAT_SILENT, PAT_SILENT, PID_TMP_ORGAN, PID_TMP_ORGAN_HI, PAT_SILENT },
      { 0, 0, 0, 0, 0, 0 },
      { 0, 0, 0, LAYER_BASE, LAYER_BASE, 0 }, 4u, 2u },
    /* Main Theme (16 bars): descending harp + bronze temple bells */
    { { PAT_SILENT, PID_TMP_BELL, PID_TMP_HARP, PID_TMP_ORGAN, PID_TMP_ORGAN_HI, PAT_SILENT },
      { 0, 0, 0, 0, 0, 0 },
      { 0, LAYER_BASE, LAYER_BASE, LAYER_BASE, LAYER_BASE, 0 }, 4u, 4u },
    /* Sanctuary Bridge (12 bars): haunting hollow flute over organ & bell */
    { { PID_TMP_FLUTE, PID_TMP_BELL, PID_TMP_HARP, PID_TMP_ORGAN, PAT_SILENT, PAT_SILENT },
      { 0, 0, 0, 0, 0, 0 },
      { LAYER_BASE, LAYER_BASE, LAYER_BASE, LAYER_BASE, 0, 0 }, 4u, 3u },
    /* Reprise (8 bars) */
    { { PID_TMP_FLUTE, PID_TMP_BELL, PID_TMP_HARP, PID_TMP_ORGAN, PID_TMP_ORGAN_HI, PAT_SILENT },
      { 0, 0, 0, 0, 0, 0 },
      { LAYER_BASE, LAYER_BASE, LAYER_BASE, LAYER_BASE, LAYER_BASE, 0 }, 4u, 2u }
};

static const SongSection SECS_DUNGEON[] = {
    /* Sparse breathing exploration with continuous tension layers locked on beat */
    { { PID_DNG_FLUTE, PID_DNG_HUNT_BRASS, PID_DNG_PIZZ, PID_DNG_DRONE, PID_DNG_CREEP_BASS, PID_DNG_HEARTBEAT },
      { 0, 0, 0, 0, 0, 0 },
      { LAYER_BASE, LAYER_HUNT, LAYER_BASE, LAYER_BASE, LAYER_INV, LAYER_INV }, 4u, 3u },
    { { PID_DNG_FLUTE, PID_DNG_HUNT_BRASS, PID_DNG_PIZZ, PID_DNG_DRONE, PID_DNG_CREEP_BASS, PID_DNG_HUNT_DRUMS },
      { -5, 0, 5, 0, 0, 0 },
      { LAYER_BASE, LAYER_HUNT, LAYER_BASE, LAYER_BASE, LAYER_INV, LAYER_HUNT }, 4u, 2u },
    { { PAT_SILENT, PID_DNG_HUNT_BRASS, PID_DNG_PIZZ, PID_DNG_DRONE, PID_DNG_CREEP_BASS, PID_DNG_HEARTBEAT },
      { 0, 1, 0, 1, 1, 0 },
      { 0, LAYER_HUNT, LAYER_BASE, LAYER_BASE, LAYER_INV, LAYER_INV }, 4u, 2u },
    { { PID_DNG_FLUTE, PID_DNG_HUNT_BRASS, PID_DNG_PIZZ, PID_DNG_DRONE, PID_DNG_CREEP_BASS, PID_DNG_HUNT_DRUMS },
      { 0, 0, 0, 0, 0, 0 },
      { LAYER_BASE, LAYER_HUNT, LAYER_BASE, LAYER_BASE, LAYER_INV, LAYER_HUNT }, 4u, 2u }
};

static const SongSection SECS_GYM[] = {
    /* Phase 1: A Minor heroic brass + agile lead + war drums */
    { { PID_GYM_BRASS, PID_GYM_LEAD, PAT_SILENT, PID_GYM_BASS, PAT_SILENT, PID_GYM_DRUMS },
      { 0, 0, 0, 0, 0, 0 },
      { LAYER_BASE, LAYER_BASE, 0, LAYER_BASE, 0, LAYER_BASE }, 4u, 4u },
    /* Phase 2: B Minor (+2 semitones) blazing harp arpeggios + soaring brass & lead */
    { { PID_GYM_BRASS, PID_GYM_LEAD, PID_GYM_HARP_P2, PID_GYM_BASS, PAT_SILENT, PID_GYM_DRUMS },
      { 2, 2, 2, 2, 0, 0 },
      { LAYER_PHASE2, LAYER_PHASE2, LAYER_PHASE2, LAYER_PHASE2, 0, LAYER_PHASE2 }, 4u, 4u }
};

/* Master Song Catalog (indexed by ZONE_VILLAGE / ZONE_TEMPLE / ZONE_DUNGEON / ZONE_GYM) */
static const SongDef AUDIO_SONGS[4] = {
    /* 0: Village Overworld Suite */
    { 0u, 108u, 90u, 18u, (uint8_t)(sizeof(SECS_VILLAGE) / sizeof(SECS_VILLAGE[0])),
      { PATCH_OCARINA, PATCH_LUTE, PATCH_HARP, PATCH_CELLO_BASS, PATCH_LUTE, PATCH_WAR_DRUM },
      { 124u, 138u, 118u, 128u, 136u, 128u },
      { 250u, 238u, 240u, 246u, 235u, 236u },
      SECS_VILLAGE },
    /* 1: Ancient Temple Sanctuary Suite */
    { 1u, 74u, 74u, 102u, (uint8_t)(sizeof(SECS_TEMPLE) / sizeof(SECS_TEMPLE[0])),
      { PATCH_HOLLOW_FLUTE, PATCH_BELL, PATCH_HARP, PATCH_ORGAN, PATCH_ORGAN, PATCH_WAR_DRUM },
      { 122u, 140u, 116u, 128u, 132u, 128u },
      { 248u, 236u, 242u, 240u, 228u, 228u },
      SECS_TEMPLE },
    /* 2: Endless Dungeon Atmospheric Suite */
    { 2u, 92u, 92u, 64u, (uint8_t)(sizeof(SECS_DUNGEON) / sizeof(SECS_DUNGEON[0])),
      { PATCH_HOLLOW_FLUTE, PATCH_BRASS, PATCH_PIZZICATO, PATCH_CELLO_BASS, PATCH_CELLO_BASS, PATCH_WAR_DRUM },
      { 122u, 134u, 140u, 128u, 118u, 128u },
      { 246u, 238u, 246u, 244u, 234u, 250u },
      SECS_DUNGEON },
    /* 3: Village Gym Guardian Suite */
    { 3u, 138u, 138u, 48u, (uint8_t)(sizeof(SECS_GYM) / sizeof(SECS_GYM[0])),
      { PATCH_BRASS, PATCH_BOSS_LEAD, PATCH_HARP, PATCH_CELLO_BASS, PATCH_ORGAN, PATCH_WAR_DRUM },
      { 122u, 136u, 116u, 128u, 128u, 128u },
      { 246u, 238u, 236u, 248u, 228u, 250u },
      SECS_GYM }
};

#endif /* RELIC_DSP_TABLES_H */
