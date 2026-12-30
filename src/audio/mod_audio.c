#include "mod_audio.h"
#include "dsp_tables.h"
#include <string.h>

/* =========================================================================
 * Internal Constants
 * ========================================================================= */
#define AUDIO_CTRL_DIV            16U   /* ADSR / LFO control tick every 16 samples */
#define AUDIO_SVF_Q_GENTLE        5600  /* Smooth Butterworth-like 1/Q */
#define AUDIO_SVF_Q_MED           3600  /* Warm slight focus */
#define AUDIO_SVF_Q_RES           2400  /* Musical resonant lead/filter */
#define AUDIO_HYSTERESIS_BLOCKS   172U  /* ~4.0 s @ 512 frames / 22,050 Hz (scaled dynamically) */

/* Organic 4-stage major zone transition state machine */
enum {
    MTRANS_PLAYING = 0,
    MTRANS_FADING_OUT,
    MTRANS_ATMOSPHERIC_BREATH,
    MTRANS_FADING_IN
};

/* ADSR Envelope Stages */
enum {
    ENV_OFF = 0,
    ENV_ATTACK,
    ENV_DECAY,
    ENV_SUSTAIN,
    ENV_RELEASE
};

/* SFX internal voice modes */
enum {
    SFX_MODE_NONE = 0,
    SFX_MODE_NOISE_SWEEP,
    SFX_MODE_IMPACT,
    SFX_MODE_DIG_ROCK,
    SFX_MODE_DIG_METAL,
    SFX_MODE_FM_CHIME,
    SFX_MODE_TWO_NOTE,
    SFX_MODE_BELL,
    SFX_MODE_HEARTBEAT,
    SFX_MODE_FOOTSTEP,
    SFX_MODE_UI_PLUCK
};

/* =========================================================================
 * Internal DSP Structs (natural C alignment, zero packed attributes)
 * ========================================================================= */
typedef struct {
    uint8_t  stage;
    uint8_t  pad[3];
    int32_t  level_q15;
    int32_t  attack_rate;
    int32_t  decay_coeff;
    int32_t  sustain_q15;
    int32_t  release_coeff;
} AdsrState;

typedef struct {
    int32_t lp;
    int32_t bp;
    int32_t f_q12;
    int32_t q_q12;
} SvfFilter;

typedef struct {
    uint8_t  active;
    uint8_t  damping_q8;
    uint16_t period_int;
    int32_t  frac_q8;
    int32_t  prev_avg;
    uint16_t read_pos;
    int16_t  prev_out;
    int16_t  cur_out;
    int16_t  buf[AUDIO_KS_BUF_LEN];
} KsVoice;

typedef struct {
    uint8_t   active;
    uint8_t   engine;
    uint8_t   patch_id;
    uint8_t   wave;
    uint8_t   midi_note;
    uint8_t   velocity_q8;
    uint8_t   feedback_amt;
    uint8_t   mod_index;
    uint8_t   vibrato_depth;
    uint8_t   breath_amt;
    uint8_t   ks_voice_idx;
    uint8_t   is_perc;
    uint8_t   perc_kind;        /* 0=kick, 1=heartbeat, 2=snare, 3=shaker, 4=open shaker */
    uint8_t   note_ticks_left;  /* remaining 16th-note steps before auto note-off */
    uint16_t  age_ctrl_ticks;
    uint32_t  car_phase;
    uint32_t  car_inc;
    uint32_t  car_inc_end;
    uint32_t  mod_phase;
    uint32_t  mod_inc;
    int16_t   mod_prev;
    int16_t   last_out;
    int32_t   pan_cur_q16;
    int32_t   pan_target_q16;
    int32_t   gain_cur_q16;
    int32_t   gain_target_q16;
    AdsrState amp_env;
    AdsrState mod_env;
    SvfFilter svf;
} SynthChannel;

typedef struct {
    uint8_t  sfx_mode;
    uint8_t  last_sfx_id;
    uint16_t delay_samples;
    uint32_t timer_samples;
    uint32_t total_samples;
    uint32_t second_note_inc;
    uint32_t second_note_at;
    uint8_t  second_note_fired;
    uint8_t  pebble_mask;
    uint16_t pad;
} SfxMeta;

typedef struct {
    int32_t  level_cur_q16;
    int32_t  level_target_q16;
    int32_t  pan_cur_q16;
    int32_t  pan_target_q16;
} AmbEmitter;

typedef struct {
    /* Hardware configuration */
    uint32_t sample_rate;
    uint8_t  out_channels;
    uint8_t  ks_half_rate;      /* 1 when sr > 24000 and KS buf == 512 */
    uint8_t  ks_phase_tog;
    uint8_t  ctrl_counter;

    /* Precomputed sample-rate-accurate SVF lookup table */
    int32_t  svf_f_lut[AUDIO_SVF_LUT_SIZE];
    int32_t  svf_f_outdoor;
    int32_t  svf_f_wood_interior;
    int32_t  svf_f_stone;
    int32_t  svf_f_river_lo;
    int32_t  svf_f_river_hi;
    int32_t  svf_f_breeze;
    int32_t  svf_f_cricket;
    int32_t  svf_f_hearth;
    int32_t  svf_f_cavern;
    int32_t  svf_f_snare;
    int32_t  svf_f_shaker;
    int32_t  svf_f_kick;
    int32_t  svf_f_ui_click;

    /* Deterministic PRNG / LFSR */
    uint16_t lfsr;
    uint16_t pad0;
    uint32_t rng_state;

    /* Shared vibrato LFO (5.2 Hz) & asynchronous river shore LFOs (0.17 / 0.29 Hz) */
    uint32_t vib_phase;
    uint32_t vib_inc;
    uint32_t shore_lfo1_phase;
    uint32_t shore_lfo1_inc;
    uint32_t shore_lfo2_phase;
    uint32_t shore_lfo2_inc;
    uint32_t bird_timer;
    uint32_t bird_phase;
    uint32_t bird_inc;
    uint32_t bird_samples_left;
    uint32_t cricket_timer;
    uint32_t cricket_phase;
    uint32_t cricket_inc;
    uint32_t drip_timer;
    uint32_t drip_phase;
    uint32_t drip_inc;
    uint32_t drip_samples_left;

    /* Pink noise filter state for river & hearth */
    int32_t  pink_b0;
    int32_t  pink_b1;
    int32_t  pink_b2;

    /* Organic music transition & acoustic space state */
    uint8_t  cur_zone;
    uint8_t  pending_zone;
    uint8_t  trans_state;
    uint8_t  acoustic_space;
    uint8_t  time_phase;        /* 0=Morning, 1=Afternoon, 2=Dusk, 3=Night */
    uint8_t  gym_phase2;
    uint8_t  gym_phase2_req;
    uint8_t  dialogue_tick_on;  /* Strictly OFF (0) by default! */

    uint32_t trans_samples_left;
    uint32_t trans_total_samples;
    uint32_t hysteresis_samples;

    int32_t  music_fade_cur_q16;
    int32_t  music_fade_target_q16;
    int32_t  duck_cur_q16;
    int32_t  duck_target_q16;
    uint32_t duck_hold_samples;

    int32_t  indoor_mix_cur_q16;    /* 0 = outdoor open, 65535 = wood wall LPF */
    int32_t  indoor_mix_target_q16;
    int32_t  indoor_step_q16;       /* Exact 0.85 s linear sweep rate */
    int32_t  perc_indoor_cur_q16;   /* 255 outdoor, ~90 (-9 dB) indoors */
    int32_t  perc_indoor_target_q16;

    int32_t  reverb_send_cur_q16;
    int32_t  reverb_send_target_q16;
    int32_t  reverb_lp_state;

    /* Continuous tension & time-of-day slewing */
    int32_t  tension_cur_q16;       /* 0..255 << 8? Actually 0..255 << 8 = 0..65280 */
    int32_t  tension_target_q16;
    int32_t  dusk_mix_cur_q16;      /* 0..65280 (0=Day, 255=Dusk/Night) */
    int32_t  dusk_mix_target_q16;
    int32_t  bpm_cur_q8;
    int32_t  bpm_target_q8;

    /* Sequencer cursors (6 music tracks) */
    uint8_t  sec_idx;
    uint8_t  sec_repeat;
    uint8_t  sec_bar;
    uint8_t  step_in_bar;           /* 0..15 sixteenth-notes */
    uint32_t step_sample_accum;
    uint32_t samples_per_16th;
    uint16_t pat_byte_off[AUDIO_MUSIC_CHANNELS];
    uint8_t  pat_wait_16ths[AUDIO_MUSIC_CHANNELS];
    uint8_t  pat_done[AUDIO_MUSIC_CHANNELS];
    uint8_t  pat_strum_delay[AUDIO_MUSIC_CHANNELS];

    /* Special one-shot fanfare (Relic Chest) & bell state (does not stop music!) */
    uint8_t  fanfare_active;
    uint8_t  fanfare_step;
    uint32_t fanfare_timer;
    uint32_t fanfare_next_at;
    uint8_t  gem_streak;
    uint8_t  sfx_rr;
    uint16_t pad1;
    uint32_t gem_streak_timer;
    uint32_t block_seq;

    /* Canonical Tier 1 channel pool: 6 Music + 2 SFX + 2 Ambience = 10 */
    SynthChannel channels[AUDIO_TOTAL_CHANNELS];
    SfxMeta      sfx_meta[AUDIO_SFX_CHANNELS];
    AmbEmitter   amb_emitters[6];

    /* Master stereo Indoor Acoustic SVF filters */
    SvfFilter master_lpf_l;
    SvfFilter master_lpf_r;
    SvfFilter river_bp_lo;
    SvfFilter river_bp_hi;
    SvfFilter breeze_lp;
    SvfFilter hearth_lp;
    SvfFilter cavern_lp;

    /* Telemetry accumulators for AudioVisSync */
    uint8_t  beat_pulse;
    uint8_t  stalker_heartbeat;
    uint8_t  water_swell;
    uint8_t  impact_flash;
    uint8_t  reverb_depth;
    uint8_t  bass_energy;
    uint16_t pad2;
    int32_t  bass_lp_state;
    uint32_t bass_accum;
    uint32_t bass_samples;

    /* 4 Karplus-Strong physical string voices (512 samples each @ Tier 1) */
    KsVoice ks_voices[AUDIO_KS_VOICES];

    /* 4,096-sample 1-tap circular cavern/temple echo buffer (8 KB) */
    uint16_t echo_pos;
    uint16_t echo_delay_samples;
    int16_t  echo_buf[AUDIO_ECHO_LEN];
} AudioState;

/* Enforce <= 32 KB MediaArena audio footprint at compile time */
typedef char relic_check_audio_state_size[(sizeof(AudioState) <= (32U * 1024U)) ? 1 : -1];

/* =========================================================================
 * Pure Fixed-Point DSP Primitives (Zero UB, Zero Floats)
 * ========================================================================= */
static uint16_t audio_lfsr_next(uint16_t *lfsr) {
    uint16_t s = *lfsr;
    if (s == 0u) {
        s = 0xACE1u;
    }
    s = (uint16_t)((s >> 1) ^ ((s & 1u) ? 0xB400u : 0u));
    *lfsr = s;
    return s;
}

static uint32_t audio_rng_next(uint32_t *rng) {
    uint32_t x = *rng;
    if (x == 0u) {
        x = 0x9E3779B9u;
    }
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *rng = x;
    return x;
}

static int32_t audio_slew_param(int32_t cur_q16, int32_t target_q16, uint8_t shift) {
    int32_t diff = target_q16 - cur_q16;
    int32_t step;
    if (diff == 0) {
        return cur_q16;
    }
    step = audio_sar(diff, shift);
    if (step == 0) {
        step = (diff > 0) ? 1 : -1;
    }
    return cur_q16 + step;
}

static int32_t audio_svf_q_for_idx(uint8_t idx) {
    if (idx == 1u) {
        return AUDIO_SVF_Q_MED;
    }
    if (idx >= 2u) {
        return AUDIO_SVF_Q_RES;
    }
    return AUDIO_SVF_Q_GENTLE;
}

static void audio_svf_process(SvfFilter *s, int32_t input,
                              int32_t *out_lp, int32_t *out_bp, int32_t *out_hp) {
    int32_t hp = input - s->lp - audio_sar(s->q_q12 * s->bp, 12u);
    s->bp += audio_sar(s->f_q12 * hp, 12u);
    if (s->bp > 65535) {
        s->bp = 65535;
    } else if (s->bp < -65535) {
        s->bp = -65535;
    }
    s->lp += audio_sar(s->f_q12 * s->bp, 12u);
    if (s->lp > 65535) {
        s->lp = 65535;
    } else if (s->lp < -65535) {
        s->lp = -65535;
    }
    if (out_lp != NULL) {
        *out_lp = s->lp;
    }
    if (out_bp != NULL) {
        *out_bp = s->bp;
    }
    if (out_hp != NULL) {
        *out_hp = hp;
    }
}

static int16_t audio_adsr_tick(AdsrState *e) {
    int32_t delta;
    switch (e->stage) {
        case ENV_ATTACK:
            e->level_q15 += e->attack_rate;
            if (e->level_q15 >= 32767) {
                e->level_q15 = 32767;
                e->stage = ENV_DECAY;
            }
            break;
        case ENV_DECAY:
            delta = audio_sar((e->level_q15 - e->sustain_q15) * e->decay_coeff, 12u);
            if (delta == 0 && e->level_q15 > e->sustain_q15) {
                delta = 1;
            }
            e->level_q15 -= delta;
            if (e->level_q15 <= e->sustain_q15 + 8) {
                e->level_q15 = e->sustain_q15;
                e->stage = (e->sustain_q15 > 0) ? ENV_SUSTAIN : ENV_RELEASE;
            }
            break;
        case ENV_SUSTAIN:
            break;
        case ENV_RELEASE:
            delta = audio_sar(e->level_q15 * e->release_coeff, 12u);
            if (delta == 0 && e->level_q15 > 0) {
                delta = 1;
            }
            e->level_q15 -= delta;
            if (e->level_q15 <= 4) {
                e->level_q15 = 0;
                e->stage = ENV_OFF;
            }
            break;
        default:
            return 0;
    }
    return (int16_t)e->level_q15;
}

static int32_t audio_apply_detune(uint32_t inc, int32_t permille) {
    /* Adjust phase increment by permille (-40..+40 = +-4%) safely */
    int64_t adj = ((int64_t)inc * (1000LL + (int64_t)permille)) / 1000LL;
    if (adj < 100LL) {
        adj = 100LL;
    }
    if (adj > 0x7FFFFFFFLL) {
        adj = 0x7FFFFFFFLL;
    }
    return (int32_t)adj;
}

static uint32_t audio_samples_per_16th(uint32_t sample_rate, int32_t bpm_q8) {
    uint64_t num;
    uint64_t den;
    if (bpm_q8 < (40 << 8)) {
        bpm_q8 = (40 << 8);
    }
    /* 16th note duration = 60 / (4 * BPM) sec = (15 * sr * 256) / bpm_q8 samples */
    num = (uint64_t)sample_rate * 15ULL * 256ULL;
    den = (uint64_t)bpm_q8;
    return (uint32_t)(num / den);
}

static int32_t audio_scale_rate_for_sr(int32_t rate_at_22050, uint32_t sample_rate) {
    int32_t scaled;
    if (sample_rate == 0u || sample_rate == 22050u) {
        return rate_at_22050;
    }
    scaled = (int32_t)(((uint64_t)(uint32_t)rate_at_22050 * 22050ULL) / (uint64_t)sample_rate);
    if (scaled < 1 && rate_at_22050 > 0) {
        scaled = 1;
    }
    return scaled;
}

/* =========================================================================
 * Exported Soft-Clip Limiter (Strictly clamped to [-32767, 32767])
 * ========================================================================= */
int16_t audio_soft_clip_q15(int32_t x) {
    int32_t neg = 0;
    int32_t ax;
    int32_t x_sq;
    int32_t x_cu;
    int32_t out;
    if (x >= 32767) {
        return 32767;
    }
    if (x <= -32767) {
        return -32767;
    }
    if (x < 0) {
        neg = 1;
        ax = -x;
    } else {
        ax = x;
    }
    x_sq = (int32_t)(((uint32_t)ax * (uint32_t)ax) >> 15);
    x_cu = (int32_t)(((uint32_t)x_sq * (uint32_t)ax) >> 15);
    out = ax - (int32_t)((uint32_t)x_cu >> 2);
    out = (out * 4) / 3;
    if (out > 32767) {
        out = 32767;
    }
    return (int16_t)(neg ? -out : out);
}

/* =========================================================================
 * Karplus-Strong Physical String Engine (512 samples/voice @ 22,050 Hz)
 * ========================================================================= */
static void audio_ks_pluck(AudioState *st, uint8_t voice_idx, uint8_t midi_note,
                           uint8_t damping_q8, uint8_t pick_style, uint8_t vel_q8) {
    KsVoice *v;
    uint32_t eff_sr;
    uint32_t inc;
    uint64_t period_q8;
    uint16_t period_int;
    int32_t  frac_q8;
    uint16_t i;
    int32_t  prev_ex = 0;
    if (voice_idx >= AUDIO_KS_VOICES) {
        return;
    }
    v = &st->ks_voices[voice_idx];
    eff_sr = st->ks_half_rate ? (st->sample_rate >> 1) : st->sample_rate;
    inc = audio_midi_inc_for_sr(midi_note, eff_sr);
    if (inc == 0u) {
        return;
    }
    /* Exact period in Q8 = 2^40 / phase_inc_q0_32 */
    period_q8 = (1ULL << 40) / (uint64_t)inc;
    /* Compensate 0.5-sample group delay of the 2-point damping average */
    if (period_q8 > 1024ULL) {
        period_q8 -= 128ULL;
    }
    period_int = (uint16_t)(period_q8 >> 8);
    frac_q8 = (int32_t)(period_q8 & 0xFFULL);
    if (period_int < 4u) {
        period_int = 4u;
    }
    if (period_int >= AUDIO_KS_BUF_LEN) {
        period_int = (uint16_t)(AUDIO_KS_BUF_LEN - 1u);
        frac_q8 = 0;
    }
    v->active = 1u;
    v->damping_q8 = damping_q8;
    v->period_int = period_int;
    v->frac_q8 = frac_q8;
    v->prev_avg = 0;
    v->read_pos = 0u;
    v->prev_out = 0;
    v->cur_out = 0;

    for (i = 0u; i < period_int; i++) {
        uint16_t n = audio_lfsr_next(&st->lfsr);
        int32_t ex = (int32_t)(n & 0xFFFFu) - 32768;
        ex = audio_sar(ex * (int32_t)vel_q8, 8u);
        if (pick_style == 0u) {
            /* Soft harp fingertip pluck (low-pass smoothed) */
            ex = audio_sar(ex + prev_ex * 3, 2u);
        } else if (pick_style == 1u) {
            /* Lute wooden pick (brighter blend) */
            ex = audio_sar(ex + prev_ex, 1u);
        } else {
            /* Woody muted pizzicato */
            ex = audio_sar(ex + prev_ex * 2, 2u);
        }
        prev_ex = ex;
        if (ex > 24000) {
            ex = 24000;
        } else if (ex < -24000) {
            ex = -24000;
        }
        v->buf[i] = (int16_t)ex;
    }
}

static int16_t audio_ks_step_raw(KsVoice *v) {
    uint16_t idx0;
    uint16_t idx1;
    int32_t  avg;
    int32_t  tuned;
    int16_t  out;
    if (!v->active || v->period_int < 2u) {
        return 0;
    }
    idx0 = v->read_pos;
    idx1 = (uint16_t)(idx0 + 1u);
    if (idx1 >= v->period_int) {
        idx1 = 0u;
    }
    avg = audio_sar((int32_t)v->buf[idx0] + (int32_t)v->buf[idx1], 1u);
    tuned = avg + audio_sar((v->prev_avg - avg) * v->frac_q8, 8u);
    v->prev_avg = avg;
    out = (int16_t)audio_sar(tuned * (int32_t)v->damping_q8, 8u);
    v->buf[idx0] = out;
    v->read_pos = idx1;
    return out;
}

static int16_t audio_ks_sample(AudioState *st, uint8_t voice_idx) {
    KsVoice *v;
    if (voice_idx >= AUDIO_KS_VOICES) {
        return 0;
    }
    v = &st->ks_voices[voice_idx];
    if (!v->active) {
        return 0;
    }
    if (!st->ks_half_rate) {
        v->cur_out = audio_ks_step_raw(v);
        return v->cur_out;
    }
    if (st->ks_phase_tog == 0u) {
        v->prev_out = v->cur_out;
        v->cur_out = audio_ks_step_raw(v);
        return v->cur_out;
    }
    return (int16_t)audio_sar((int32_t)v->prev_out + (int32_t)v->cur_out, 1u);
}

/* =========================================================================
 * 2-Operator FM Engine (UB-safe unsigned shifts)
 * ========================================================================= */
static int16_t audio_fm_step(AudioState *st, SynthChannel *ch, int32_t vib_lfo_q15) {
    int32_t  fb_prod;
    uint32_t fb_offset;
    int32_t  mod_raw;
    int32_t  mod_env;
    int32_t  vib_delta = 0;
    int32_t  fm_prod;
    uint32_t fm_shift;
    int32_t  out;
    int32_t  breath = 0;

    /* 1. Modulator with self-feedback (cast signed product to uint32_t before shift) */
    ch->mod_phase += ch->mod_inc;
    fb_prod = (int32_t)ch->mod_prev * (int32_t)ch->feedback_amt;
    fb_offset = ((uint32_t)fb_prod) << 9;
    mod_raw = (int32_t)audio_lut_sin_interp(ch->mod_phase + fb_offset);
    ch->mod_prev = (int16_t)mod_raw;
    mod_env = audio_sar(mod_raw * ch->mod_env.level_q15, 15u);

    /* 2. Delayed 5.2 Hz vibrato (ramps in softly after ~250 ms) */
    if (ch->vibrato_depth > 0u && ch->age_ctrl_ticks > 320u) {
        int32_t ramp = (int32_t)(ch->age_ctrl_ticks - 320u);
        if (ramp > 256) {
            ramp = 256;
        }
        vib_delta = audio_sar(vib_lfo_q15 * (int32_t)ch->vibrato_depth * ramp, 13u);
    }

    /* 3. Carrier modulated by shaped modulator (cast signed product to uint32_t before shift) */
    ch->car_phase = ch->car_phase + ch->car_inc + (uint32_t)vib_delta;
    fm_prod = mod_env * (int32_t)ch->mod_index;
    fm_shift = ((uint32_t)fm_prod) << 11;
    out = (int32_t)audio_lut_sin_interp(ch->car_phase + fm_shift);

    /* 4. Optional subtle onset breath puff during first ~35 ms */
    if (ch->breath_amt > 0u && ch->age_ctrl_ticks < 48u) {
        int32_t n = (int32_t)(audio_lfsr_next(&st->lfsr) & 0xFFFFu) - 32768;
        int32_t puff_env = (int32_t)(48u - ch->age_ctrl_ticks);
        breath = audio_sar(n * (int32_t)ch->breath_amt * puff_env, 14u);
        out += breath;
    }

    /* 5. Apply exponential amplitude envelope & velocity */
    out = audio_sar(out * ch->amp_env.level_q15, 15u);
    out = audio_sar(out * (int32_t)ch->velocity_q8, 8u);
    return (int16_t)out;
}

/* =========================================================================
 * Subtractive Multi-Wave + SVF Engine
 * ========================================================================= */
static int16_t audio_sub_step(SynthChannel *ch, int32_t vib_lfo_q15) {
    uint32_t p;
    int32_t  raw;
    int32_t  lp = 0;
    int32_t  vib_delta = 0;
    if (ch->vibrato_depth > 0u && ch->age_ctrl_ticks > 280u) {
        vib_delta = audio_sar(vib_lfo_q15 * (int32_t)ch->vibrato_depth, 6u);
    }
    ch->car_phase = ch->car_phase + ch->car_inc + (uint32_t)vib_delta;
    p = ch->car_phase;
    if (ch->wave == AUDIO_WAVE_TRI) {
        uint32_t t = p >> 16; /* 0..65535 */
        if (t < 32768u) {
            raw = (int32_t)(t * 2u) - 32767;
        } else {
            raw = 32767 - (int32_t)((t - 32768u) * 2u);
        }
        /* Warm cello body: blend 75% tri + 25% sawtooth */
        raw = audio_sar(raw * 3 + ((int32_t)(p >> 16) - 32768), 2u);
    } else if (ch->wave == AUDIO_WAVE_SAW) {
        raw = (int32_t)(p >> 16) - 32768;
    } else {
        /* Gentle warm pulse (40% duty) filtered immediately through SVF */
        raw = ((p >> 16) < 26214u) ? 20000 : -20000;
    }
    audio_svf_process(&ch->svf, raw, &lp, NULL, NULL);
    lp = audio_sar(lp * ch->amp_env.level_q15, 15u);
    lp = audio_sar(lp * (int32_t)ch->velocity_q8, 8u);
    if (lp > 32767) {
        lp = 32767;
    } else if (lp < -32767) {
        lp = -32767;
    }
    return (int16_t)lp;
}

/* =========================================================================
 * LFSR Noise & Pitch-Swept Percussion Engine
 * ========================================================================= */
static int16_t audio_perc_step(AudioState *st, SynthChannel *ch) {
    int32_t noise = (int32_t)(audio_lfsr_next(&st->lfsr) & 0xFFFFu) - 32768;
    int32_t lp = 0;
    int32_t bp = 0;
    int32_t hp = 0;
    int32_t body;
    int32_t out;
    if (ch->perc_kind <= 1u) {
        /* War Drum / Kick or Heartbeat: pitch-swept sine + low thump */
        if (ch->car_inc > ch->car_inc_end) {
            uint32_t dec = (ch->car_inc - ch->car_inc_end) >> 9;
            if (dec == 0u) {
                dec = 1u;
            }
            ch->car_inc -= dec;
        }
        ch->car_phase += ch->car_inc;
        body = (int32_t)audio_lut_sin_interp(ch->car_phase);
        audio_svf_process(&ch->svf, noise, &lp, NULL, NULL);
        out = audio_sar(body * 5 + lp, 2u);
    } else if (ch->perc_kind == 2u) {
        /* Wooden Frame Drum / Snare */
        ch->car_phase += ch->car_inc;
        body = (int32_t)audio_lut_sin_interp(ch->car_phase);
        audio_svf_process(&ch->svf, noise, NULL, &bp, NULL);
        out = audio_sar(bp * 3 + body, 2u);
    } else {
        /* Soft Shaker / Brush Hi-Hat */
        audio_svf_process(&ch->svf, noise, NULL, NULL, &hp);
        out = audio_sar(hp, 1u);
    }
    out = audio_sar(out * ch->amp_env.level_q15, 15u);
    out = audio_sar(out * (int32_t)ch->velocity_q8, 8u);
    if (out > 32767) {
        out = 32767;
    } else if (out < -32767) {
        out = -32767;
    }
    return (int16_t)out;
}

/* =========================================================================
 * Channel Trigger Helpers
 * ========================================================================= */
static void audio_trigger_music_note(AudioState *st, uint8_t ch_idx, uint8_t patch_id,
                                     uint8_t midi_note, uint8_t vel_0_15, uint8_t dur_16ths) {
    SynthChannel *ch;
    const InstrumentPatch *p;
    uint32_t base_inc;
    uint8_t vel_q8;
    if (ch_idx >= AUDIO_MUSIC_CHANNELS || patch_id >= PATCH_COUNT) {
        return;
    }
    ch = &st->channels[ch_idx];
    p = &AUDIO_PATCHES[patch_id];
    vel_q8 = (uint8_t)((vel_0_15 * 17u) > 255u ? 255u : (vel_0_15 * 17u));

    ch->active = 1u;
    ch->engine = p->engine;
    ch->patch_id = patch_id;
    ch->wave = p->wave;
    ch->midi_note = midi_note;
    ch->velocity_q8 = vel_q8;
    ch->feedback_amt = p->feedback_amt;
    ch->mod_index = p->mod_index;
    ch->vibrato_depth = p->vibrato_depth;
    ch->breath_amt = p->breath_amt;
    ch->is_perc = p->is_perc;
    ch->note_ticks_left = (dur_16ths == 0u) ? 1u : dur_16ths;
    ch->age_ctrl_ticks = 0u;
    ch->mod_prev = 0;

    ch->amp_env.stage = ENV_ATTACK;
    ch->amp_env.attack_rate = audio_scale_rate_for_sr((int32_t)p->attack_rate, st->sample_rate);
    ch->amp_env.decay_coeff = audio_scale_rate_for_sr((int32_t)p->decay_coeff, st->sample_rate);
    ch->amp_env.sustain_q15 = (int32_t)p->sustain_q15;
    ch->amp_env.release_coeff = audio_scale_rate_for_sr((int32_t)p->release_coeff, st->sample_rate);

    ch->mod_env.stage = ENV_ATTACK;
    ch->mod_env.level_q15 = 0;
    ch->mod_env.attack_rate = audio_scale_rate_for_sr((int32_t)p->mod_attack, st->sample_rate);
    ch->mod_env.decay_coeff = audio_scale_rate_for_sr((int32_t)p->mod_decay, st->sample_rate);
    ch->mod_env.sustain_q15 = (int32_t)p->mod_sustain;
    ch->mod_env.release_coeff = ch->amp_env.release_coeff;

    ch->svf.f_q12 = st->svf_f_lut[p->filter_idx & (AUDIO_SVF_LUT_SIZE - 1u)];
    ch->svf.q_q12 = audio_svf_q_for_idx(p->filter_q_idx);

    if (p->engine == AUDIO_ENG_KS) {
        uint8_t ks_idx = (uint8_t)(ch_idx & (AUDIO_KS_VOICES - 1u));
        ch->ks_voice_idx = ks_idx;
        audio_ks_pluck(st, ks_idx, midi_note, p->ks_damping_q8, p->wave, vel_q8);
        ch->amp_env.level_q15 = 32767;
        ch->amp_env.stage = ENV_DECAY;
    } else if (p->engine == AUDIO_ENG_PERC) {
        ch->amp_env.level_q15 = 32767;
        ch->amp_env.stage = ENV_DECAY;
        ch->car_phase = 0u;
        if (midi_note < 40u) {
            /* Temple War Drum / Kick: 145 Hz -> 44 Hz */
            ch->perc_kind = 0u;
            ch->car_inc = (uint32_t)(((uint64_t)145ULL << 32) / (uint64_t)st->sample_rate);
            ch->car_inc_end = (uint32_t)(((uint64_t)44ULL << 32) / (uint64_t)st->sample_rate);
            ch->svf.f_q12 = st->svf_f_kick;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(95, st->sample_rate);
        } else if (midi_note < 45u) {
            /* Muted Heartbeat Drum (Stalker tension) */
            ch->perc_kind = 1u;
            ch->car_inc = (uint32_t)(((uint64_t)92ULL << 32) / (uint64_t)st->sample_rate);
            ch->car_inc_end = (uint32_t)(((uint64_t)38ULL << 32) / (uint64_t)st->sample_rate);
            ch->svf.f_q12 = st->svf_f_kick;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(115, st->sample_rate);
            st->stalker_heartbeat = (uint8_t)((vel_q8 > 220u) ? 255u : vel_q8 + 30u);
        } else if (midi_note < 60u) {
            /* Wooden Frame Drum / Snare */
            ch->perc_kind = 2u;
            ch->car_inc = (uint32_t)(((uint64_t)210ULL << 32) / (uint64_t)st->sample_rate);
            ch->car_inc_end = ch->car_inc;
            ch->svf.f_q12 = st->svf_f_snare;
            ch->svf.q_q12 = AUDIO_SVF_Q_MED;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(165, st->sample_rate);
        } else {
            /* Soft Shaker / Brush Hi-Hat */
            ch->perc_kind = (midi_note >= 67u) ? 4u : 3u;
            ch->svf.f_q12 = st->svf_f_shaker;
            ch->svf.q_q12 = AUDIO_SVF_Q_GENTLE;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(
                (ch->perc_kind == 4u) ? 210 : 340, st->sample_rate);
        }
    } else {
        base_inc = audio_midi_inc_for_sr(midi_note, st->sample_rate);
        ch->car_inc = base_inc * (uint32_t)p->car_ratio;
        ch->mod_inc = base_inc * (uint32_t)p->mod_ratio;
        if (ch->amp_env.stage == ENV_OFF) {
            ch->car_phase = 0u;
            ch->mod_phase = 0u;
        }
    }
}

static void audio_reset_sequencer_for_zone(AudioState *st, uint8_t zone_id) {
    uint8_t t;
    const SongDef *song;
    if (zone_id >= 4u) {
        zone_id = 0u;
    }
    song = &AUDIO_SONGS[zone_id];
    st->cur_zone = zone_id;
    st->sec_idx = 0u;
    st->sec_repeat = 0u;
    st->sec_bar = 0u;
    st->step_in_bar = 0u;
    st->step_sample_accum = 0u;
    st->gym_phase2 = 0u;
    st->gym_phase2_req = 0u;

    if (zone_id == ZONE_VILLAGE && st->time_phase >= 2u) {
        st->bpm_target_q8 = (int32_t)song->bpm_dusk << 8;
        st->dusk_mix_target_q16 = (255 << 8);
    } else {
        st->bpm_target_q8 = (int32_t)song->bpm_day << 8;
        st->dusk_mix_target_q16 = 0;
    }
    st->bpm_cur_q8 = st->bpm_target_q8;
    st->samples_per_16th = audio_samples_per_16th(st->sample_rate, st->bpm_cur_q8);
    st->reverb_send_target_q16 = (int32_t)song->reverb_send_q8 << 8;

    for (t = 0u; t < AUDIO_MUSIC_CHANNELS; t++) {
        SynthChannel *ch = &st->channels[t];
        ch->active = 0u;
        ch->amp_env.stage = ENV_OFF;
        ch->amp_env.level_q15 = 0;
        ch->pan_target_q16 = (int32_t)song->track_pan[t] << 8;
        ch->pan_cur_q16 = ch->pan_target_q16;
        ch->gain_target_q16 = (int32_t)song->track_gain_q8[t] << 8;
        ch->gain_cur_q16 = ch->gain_target_q16;
        ch->is_perc = AUDIO_PATCHES[song->track_patch[t]].is_perc;
        st->pat_byte_off[t] = 0u;
        st->pat_wait_16ths[t] = 0u;
        st->pat_done[t] = 0u;
        st->pat_strum_delay[t] = 0u;
    }
    for (t = 0u; t < AUDIO_KS_VOICES; t++) {
        st->ks_voices[t].active = 0u;
    }
}

static void audio_update_layer_gains(AudioState *st) {
    const SongDef *song = &AUDIO_SONGS[st->cur_zone];
    const SongSection *sec = &song->sections[st->sec_idx];
    uint8_t t;
    int32_t tension_u8 = st->tension_cur_q16 >> 8;
    int32_t dusk_u8 = st->dusk_mix_cur_q16 >> 8;

    for (t = 0u; t < AUDIO_MUSIC_CHANNELS; t++) {
        uint8_t mask = sec->layer_mask[t];
        int32_t base_g = (int32_t)song->track_gain_q8[t];
        int32_t mult_q8 = 0;

        if ((mask & LAYER_BASE) != 0u) {
            mult_q8 = 255;
        }
        if ((mask & LAYER_DAY) != 0u) {
            int32_t m = 255 - dusk_u8;
            if (m > mult_q8) {
                mult_q8 = m;
            }
        }
        if ((mask & LAYER_DUSK) != 0u) {
            if (dusk_u8 > mult_q8) {
                mult_q8 = dusk_u8;
            }
        }
        if ((mask & LAYER_INV) != 0u) {
            int32_t m = 0;
            if (tension_u8 >= 41) {
                m = ((tension_u8 - 40) * 255) / 110;
                if (m > 255) {
                    m = 255;
                }
            }
            if (m > mult_q8) {
                mult_q8 = m;
            }
        }
        if ((mask & LAYER_HUNT) != 0u) {
            int32_t m = 0;
            if (tension_u8 >= 151) {
                m = ((tension_u8 - 150) * 255) / 105;
                if (m > 255) {
                    m = 255;
                }
            }
            if (m > mult_q8) {
                mult_q8 = m;
            }
        }
        if ((mask & LAYER_PHASE2) != 0u && st->gym_phase2 != 0u) {
            mult_q8 = 255;
        }

        if (st->channels[t].is_perc != 0u) {
            int32_t indoor_perc = st->perc_indoor_cur_q16 >> 8;
            mult_q8 = (mult_q8 * indoor_perc) / 255;
        }
        st->channels[t].gain_target_q16 = ((base_g * mult_q8) / 255) << 8;
    }
}

static void audio_sequencer_step_16th(AudioState *st) {
    const SongDef *song;
    const SongSection *sec;
    uint8_t t;
    if (st->trans_state == MTRANS_FADING_OUT || st->trans_state == MTRANS_ATMOSPHERIC_BREATH) {
        return; /* Let tails ring naturally; never trigger new notes while fading out */
    }
    song = &AUDIO_SONGS[st->cur_zone];
    sec = &song->sections[st->sec_idx];

    /* Downbeat telemetry pulse */
    if (st->step_in_bar == 0u) {
        st->beat_pulse = 255u;
    } else if ((st->step_in_bar & 3u) == 0u) {
        if (st->beat_pulse < 150u) {
            st->beat_pulse = 150u;
        }
    }

    /* Trigger events on all 6 music tracks */
    for (t = 0u; t < AUDIO_MUSIC_CHANNELS; t++) {
        SynthChannel *ch = &st->channels[t];
        uint16_t pid = sec->pattern_id[t];
        const uint8_t *pat;
        uint8_t ready_after_wait = 0u;

        /* Decrement active note duration gate */
        if (ch->note_ticks_left > 0u) {
            ch->note_ticks_left--;
            if (ch->note_ticks_left == 0u && ch->amp_env.stage != ENV_OFF && !ch->is_perc) {
                ch->amp_env.stage = ENV_RELEASE;
                ch->mod_env.stage = ENV_RELEASE;
            }
        }
        if (pid == PAT_SILENT || pid >= PID_COUNT || st->pat_done[t] != 0u) {
            continue;
        }
        if (st->pat_wait_16ths[t] > 0u) {
            st->pat_wait_16ths[t]--;
            if (st->pat_wait_16ths[t] > 0u) {
                continue;
            }
            ready_after_wait = 1u;
        }
        pat = AUDIO_PATTERNS[pid];
        /* Consume all zero-delta simultaneous chord/event entries */
        while (st->pat_done[t] == 0u) {
            uint16_t off = st->pat_byte_off[t];
            uint8_t delta = pat[off];
            uint8_t note = pat[off + 1u];
            uint8_t vd = pat[off + 2u];
            if (delta == NOTE_END_EVT) {
                st->pat_done[t] = 1u;
                break;
            }
            if (delta > 0u && ready_after_wait == 0u) {
                st->pat_wait_16ths[t] = delta;
                break;
            }
            ready_after_wait = 0u;
            /* Note-on or note-off */
            st->pat_byte_off[t] = (uint16_t)(off + 3u);
            if (note == NOTE_OFF_EVT) {
                ch->amp_env.stage = ENV_RELEASE;
                ch->mod_env.stage = ENV_RELEASE;
            } else if (note == NOTE_END_EVT) {
                st->pat_done[t] = 1u;
                break;
            } else {
                int32_t transposed = (int32_t)note + (int32_t)sec->transpose[t];
                uint8_t vel = (uint8_t)(vd & 0x0Fu);
                uint8_t dur = (uint8_t)((vd >> 4) & 0x0Fu);
                /* Subtle deterministic musical humanization (+8% downbeat, -6% offbeat) */
                if ((st->step_in_bar & 3u) == 0u) {
                    if (vel < 15u) {
                        vel++;
                    }
                } else if ((st->step_in_bar & 1u) == 1u) {
                    if (vel > 2u) {
                        vel--;
                    }
                }
                if (transposed < 24) {
                    transposed = 24;
                } else if (transposed > 108) {
                    transposed = 108;
                }
                audio_trigger_music_note(st, t, song->track_patch[t], (uint8_t)transposed, vel, dur);
            }
            /* Stop after scheduling wait for the next event */
            if (pat[st->pat_byte_off[t]] == NOTE_END_EVT) {
                st->pat_done[t] = 1u;
                break;
            }
            if (pat[st->pat_byte_off[t]] > 0u) {
                st->pat_wait_16ths[t] = pat[st->pat_byte_off[t]];
                break;
            }
        }
    }

    /* Advance bar / section cursors */
    st->step_in_bar++;
    if (st->step_in_bar >= 16u) {
        st->step_in_bar = 0u;
        st->sec_bar++;

        /* Village Gym Phase 2 modulation waits cleanly for bar boundary! */
        if (st->cur_zone == ZONE_GYM && st->gym_phase2_req != 0u && st->gym_phase2 == 0u) {
            st->gym_phase2 = 1u;
            st->sec_idx = (song->section_count > 1u) ? 1u : 0u;
            st->sec_repeat = 0u;
            st->sec_bar = 0u;
            for (t = 0u; t < AUDIO_MUSIC_CHANNELS; t++) {
                st->pat_byte_off[t] = 0u;
                st->pat_wait_16ths[t] = 0u;
                st->pat_done[t] = 0u;
            }
            return;
        }

        if (st->sec_bar >= sec->bars) {
            st->sec_bar = 0u;
            st->sec_repeat++;
            if (st->sec_repeat >= sec->repeat_count) {
                st->sec_repeat = 0u;
                if (st->cur_zone == ZONE_GYM && st->gym_phase2 != 0u) {
                    st->sec_idx = (song->section_count > 1u) ? 1u : 0u;
                } else {
                    st->sec_idx++;
                    if (st->sec_idx >= song->section_count) {
                        st->sec_idx = 0u;
                    }
                    if (st->cur_zone == ZONE_GYM && st->gym_phase2 == 0u) {
                        st->sec_idx = 0u;
                    }
                }
            }
            for (t = 0u; t < AUDIO_MUSIC_CHANNELS; t++) {
                st->pat_byte_off[t] = 0u;
                st->pat_wait_16ths[t] = 0u;
                st->pat_done[t] = 0u;
            }
        }
    }
}

/* =========================================================================
 * SFX Trigger Recipes (All docs/03_SYNTH_SPEC.md Section 7 recipes)
 * ========================================================================= */
static void audio_trigger_sfx(AudioState *st, uint8_t sfx_id, uint8_t intensity, uint8_t pan) {
    uint8_t slot;
    uint8_t ch_idx;
    SynthChannel *ch;
    SfxMeta *m;
    int32_t jitter;
    uint32_t sr = st->sample_rate;
    uint32_t stagger = 0u;

    /* Pick SFX slot (0 or 1) */
    slot = (uint8_t)(st->sfx_rr & 1u);
    st->sfx_rr++;
    ch_idx = (uint8_t)(AUDIO_MUSIC_CHANNELS + slot);
    ch = &st->channels[ch_idx];
    m = &st->sfx_meta[slot];

    /* Same-frame SFX deduplication: stagger by 10 ms and lift pitch +3% */
    if (m->last_sfx_id == sfx_id && ch->active != 0u && m->timer_samples < (sr / 60u)) {
        stagger = sr / 100u; /* ~10 ms */
        jitter = 30;
    } else {
        /* Subtle deterministic +-4% pitch variation */
        jitter = (int32_t)(audio_rng_next(&st->rng_state) % 81u) - 40;
    }

    if (intensity == 0u) {
        intensity = 200u;
    }
    ch->active = 1u;
    ch->velocity_q8 = intensity;
    ch->pan_target_q16 = (int32_t)pan << 8;
    ch->pan_cur_q16 = ch->pan_target_q16;
    ch->gain_target_q16 = 230 << 8;
    ch->gain_cur_q16 = 230 << 8;
    ch->age_ctrl_ticks = 0u;
    ch->car_phase = 0u;
    ch->mod_phase = 0u;
    ch->mod_prev = 0;

    m->last_sfx_id = sfx_id;
    m->delay_samples = (uint16_t)stagger;
    m->timer_samples = 0u;
    m->second_note_fired = 0u;
    m->second_note_at = 0u;
    m->second_note_inc = 0u;
    m->pebble_mask = 0u;

    switch (sfx_id) {
        case SFX_SWORD_1:
        case SFX_SWORD_2:
            m->sfx_mode = SFX_MODE_NOISE_SWEEP;
            m->total_samples = (sr * (sfx_id == SFX_SWORD_1 ? 55u : 50u)) / 1000u;
            ch->svf.f_q12 = audio_calc_svf_f_q12(sfx_id == SFX_SWORD_1 ? 1900u : 2150u, sr);
            ch->svf.q_q12 = AUDIO_SVF_Q_MED;
            ch->amp_env.level_q15 = 30000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(240, sr);
            ch->amp_env.sustain_q15 = 0;
            ch->amp_env.release_coeff = audio_scale_rate_for_sr(320, sr);
            break;

        case SFX_SWORD_3:
            m->sfx_mode = SFX_MODE_DIG_METAL;
            m->total_samples = (sr * 145u) / 1000u;
            ch->car_inc = (uint32_t)audio_apply_detune(audio_midi_inc_for_sr(86u, sr), jitter);
            ch->mod_inc = (uint32_t)(((uint64_t)ch->car_inc * 276ULL) / 100ULL);
            ch->mod_index = 6u;
            ch->feedback_amt = 1u;
            ch->amp_env.level_q15 = 32767;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(85, sr);
            ch->amp_env.sustain_q15 = 0;
            ch->mod_env.level_q15 = 32767;
            ch->mod_env.stage = ENV_DECAY;
            ch->mod_env.decay_coeff = audio_scale_rate_for_sr(130, sr);
            ch->mod_env.sustain_q15 = 0;
            st->impact_flash = 64u;
            break;

        case SFX_HIT_IMPACT:
            m->sfx_mode = SFX_MODE_IMPACT;
            m->total_samples = (sr * 80u) / 1000u;
            ch->car_inc = (uint32_t)(((uint64_t)130ULL << 32) / (uint64_t)sr);
            ch->car_inc_end = (uint32_t)(((uint64_t)55ULL << 32) / (uint64_t)sr);
            ch->svf.f_q12 = st->svf_f_snare;
            ch->svf.q_q12 = AUDIO_SVF_Q_GENTLE;
            ch->amp_env.level_q15 = 32767;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(180, sr);
            ch->amp_env.sustain_q15 = 0;
            st->impact_flash = 72u;
            break;

        case SFX_DIG_EARTH:
            m->sfx_mode = SFX_MODE_IMPACT;
            m->total_samples = (sr * 70u) / 1000u;
            ch->car_inc = (uint32_t)audio_apply_detune(
                (uint32_t)(((uint64_t)240ULL << 32) / (uint64_t)sr), jitter);
            ch->car_inc_end = (uint32_t)(((uint64_t)75ULL << 32) / (uint64_t)sr);
            ch->svf.f_q12 = audio_calc_svf_f_q12(520u, sr);
            ch->svf.q_q12 = AUDIO_SVF_Q_GENTLE;
            ch->amp_env.level_q15 = 29000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(165, sr);
            ch->amp_env.sustain_q15 = 0;
            break;

        case SFX_DIG_SANDSTONE:
            m->sfx_mode = SFX_MODE_DIG_ROCK;
            m->total_samples = (sr * 110u) / 1000u;
            ch->car_inc = (uint32_t)audio_apply_detune(
                (uint32_t)(((uint64_t)680ULL << 32) / (uint64_t)sr), jitter);
            ch->svf.f_q12 = audio_calc_svf_f_q12(1350u, sr);
            ch->svf.q_q12 = AUDIO_SVF_Q_MED;
            ch->amp_env.level_q15 = 30000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(140, sr);
            ch->amp_env.sustain_q15 = 0;
            break;

        case SFX_DIG_BASALT:
            m->sfx_mode = SFX_MODE_DIG_METAL;
            m->total_samples = (sr * 165u) / 1000u;
            ch->car_inc = (uint32_t)audio_apply_detune(
                (uint32_t)(((uint64_t)1850ULL << 32) / (uint64_t)sr), jitter);
            ch->mod_inc = (uint32_t)(((uint64_t)ch->car_inc * 276ULL) / 100ULL);
            ch->mod_index = 8u;
            ch->feedback_amt = 2u;
            ch->amp_env.level_q15 = 32000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(95, sr);
            ch->amp_env.sustain_q15 = 0;
            ch->mod_env.level_q15 = 32000;
            ch->mod_env.stage = ENV_DECAY;
            ch->mod_env.decay_coeff = audio_scale_rate_for_sr(160, sr);
            ch->mod_env.sustain_q15 = 0;
            break;

        case SFX_DIG_UNBREAKABLE:
            m->sfx_mode = SFX_MODE_DIG_METAL;
            m->total_samples = (sr * 45u) / 1000u;
            ch->car_inc = (uint32_t)(((uint64_t)420ULL << 32) / (uint64_t)sr);
            ch->mod_inc = ch->car_inc * 2u;
            ch->mod_index = 5u;
            ch->feedback_amt = 1u;
            ch->amp_env.level_q15 = 24000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(320, sr);
            ch->amp_env.sustain_q15 = 0;
            ch->mod_env.level_q15 = 22000;
            ch->mod_env.stage = ENV_DECAY;
            ch->mod_env.decay_coeff = audio_scale_rate_for_sr(400, sr);
            ch->mod_env.sustain_q15 = 0;
            break;

        case SFX_GEM_PICKUP: {
            static const uint8_t penta[6] = { 84u, 86u, 88u, 91u, 93u, 96u };
            uint8_t n0 = penta[st->gem_streak % 6u];
            uint8_t n1 = (uint8_t)(n0 + 7u);
            if (st->gem_streak_timer > 0u && st->gem_streak < 5u) {
                st->gem_streak++;
            } else {
                st->gem_streak = 0u;
            }
            st->gem_streak_timer = (sr * 15u) / 10u; /* 1.5 s streak window */
            m->sfx_mode = SFX_MODE_TWO_NOTE;
            m->total_samples = (sr * 190u) / 1000u;
            m->second_note_at = (sr * 55u) / 1000u;
            ch->car_inc = audio_midi_inc_for_sr(n0, sr);
            ch->mod_inc = ch->car_inc * 2u;
            m->second_note_inc = audio_midi_inc_for_sr(n1, sr);
            ch->mod_index = 4u;
            ch->feedback_amt = 0u;
            ch->amp_env.level_q15 = 26000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(90, sr);
            ch->amp_env.sustain_q15 = 0;
            ch->mod_env.level_q15 = 20000;
            ch->mod_env.stage = ENV_DECAY;
            ch->mod_env.decay_coeff = audio_scale_rate_for_sr(130, sr);
            ch->mod_env.sustain_q15 = 0;
            break;
        }

        case SFX_FOOTSTEP:
            m->sfx_mode = SFX_MODE_FOOTSTEP;
            m->total_samples = (sr * 18u) / 1000u;
            ch->velocity_q8 = (uint8_t)(intensity >> 2); /* Subtle -18 dB */
            ch->svf.f_q12 = audio_calc_svf_f_q12(700u, sr);
            ch->svf.q_q12 = AUDIO_SVF_Q_GENTLE;
            ch->amp_env.level_q15 = 16000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(600, sr);
            ch->amp_env.sustain_q15 = 0;
            break;

        case SFX_DOWNED_PULSE:
            m->sfx_mode = SFX_MODE_HEARTBEAT;
            m->total_samples = (sr * 240u) / 1000u;
            ch->car_inc = (uint32_t)(((uint64_t)55ULL << 32) / (uint64_t)sr);
            ch->amp_env.level_q15 = 29000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(100, sr);
            ch->amp_env.sustain_q15 = 0;
            st->stalker_heartbeat = 220u;
            break;

        case SFX_FORFEIT_READY:
        case SFX_BELL_TOLL:
            m->sfx_mode = SFX_MODE_BELL;
            m->total_samples = (sr * (sfx_id == SFX_BELL_TOLL ? 3000u : 1200u)) / 1000u;
            ch->car_inc = (uint32_t)(((uint64_t)(sfx_id == SFX_BELL_TOLL ? 220ULL : 440ULL) << 32) /
                                     (uint64_t)sr);
            ch->mod_inc = (uint32_t)(((uint64_t)ch->car_inc * 7ULL) / 2ULL);
            ch->mod_index = 8u;
            ch->feedback_amt = 1u;
            ch->amp_env.level_q15 = 30000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(
                sfx_id == SFX_BELL_TOLL ? 10 : 28, sr);
            ch->amp_env.sustain_q15 = 0;
            ch->mod_env.level_q15 = 32767;
            ch->mod_env.stage = ENV_DECAY;
            ch->mod_env.decay_coeff = audio_scale_rate_for_sr(20, sr);
            ch->mod_env.sustain_q15 = 0;
            ch->pan_target_q16 = 128 << 8;
            ch->pan_cur_q16 = 128 << 8;
            if (sfx_id == SFX_BELL_TOLL) {
                /* Gently duck music by -4 dB without stopping it */
                st->duck_target_q16 = 160 << 8;
                st->duck_hold_samples = sr * 2u;
            }
            break;

        case SFX_REVIVE_COMPLETE:
            m->sfx_mode = SFX_MODE_TWO_NOTE;
            m->total_samples = (sr * 420u) / 1000u;
            m->second_note_at = (sr * 110u) / 1000u;
            ch->car_inc = audio_midi_inc_for_sr(62u, sr);
            ch->mod_inc = ch->car_inc * 2u;
            m->second_note_inc = audio_midi_inc_for_sr(74u, sr);
            ch->mod_index = 3u;
            ch->amp_env.level_q15 = 26000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(45, sr);
            ch->amp_env.sustain_q15 = 0;
            ch->mod_env.level_q15 = 18000;
            ch->mod_env.stage = ENV_DECAY;
            ch->mod_env.decay_coeff = audio_scale_rate_for_sr(65, sr);
            ch->mod_env.sustain_q15 = 0;
            break;

        case SFX_STALKER_ALERT:
            /* Clean urgent 2-note metallic alert chime: A5 -> E6 */
            m->sfx_mode = SFX_MODE_TWO_NOTE;
            m->total_samples = (sr * 160u) / 1000u;
            m->second_note_at = (sr * 45u) / 1000u;
            ch->car_inc = audio_midi_inc_for_sr(81u, sr);
            ch->mod_inc = ch->car_inc * 2u;
            m->second_note_inc = audio_midi_inc_for_sr(88u, sr);
            ch->mod_index = 6u;
            ch->amp_env.level_q15 = 28000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(90, sr);
            ch->amp_env.sustain_q15 = 0;
            ch->mod_env.level_q15 = 26000;
            ch->mod_env.stage = ENV_DECAY;
            ch->mod_env.decay_coeff = audio_scale_rate_for_sr(120, sr);
            ch->mod_env.sustain_q15 = 0;
            break;

        case SFX_UI_CONFIRM:
            m->sfx_mode = SFX_MODE_UI_PLUCK;
            m->total_samples = (sr * 32u) / 1000u;
            ch->car_inc = audio_midi_inc_for_sr(74u, sr);
            ch->mod_inc = ch->car_inc * 2u;
            ch->mod_index = 2u;
            ch->amp_env.level_q15 = 20000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(320, sr);
            ch->amp_env.sustain_q15 = 0;
            ch->mod_env.level_q15 = 12000;
            ch->mod_env.stage = ENV_DECAY;
            ch->mod_env.decay_coeff = audio_scale_rate_for_sr(420, sr);
            ch->mod_env.sustain_q15 = 0;
            break;

        case SFX_UI_CANCEL:
            m->sfx_mode = SFX_MODE_UI_PLUCK;
            m->total_samples = (sr * 28u) / 1000u;
            ch->car_inc = audio_midi_inc_for_sr(67u, sr);
            ch->mod_inc = ch->car_inc * 2u;
            ch->mod_index = 2u;
            ch->amp_env.level_q15 = 18000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(360, sr);
            ch->amp_env.sustain_q15 = 0;
            ch->mod_env.level_q15 = 10000;
            ch->mod_env.stage = ENV_DECAY;
            ch->mod_env.decay_coeff = audio_scale_rate_for_sr(460, sr);
            ch->mod_env.sustain_q15 = 0;
            break;

        case SFX_UI_CURSOR:
            m->sfx_mode = SFX_MODE_FOOTSTEP;
            m->total_samples = (sr * 10u) / 1000u;
            ch->svf.f_q12 = st->svf_f_ui_click;
            ch->svf.q_q12 = AUDIO_SVF_Q_MED;
            ch->amp_env.level_q15 = 14000;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(800, sr);
            ch->amp_env.sustain_q15 = 0;
            break;

        case SFX_PLAYER_HURT:
            m->sfx_mode = SFX_MODE_IMPACT;
            m->total_samples = (sr * 150u) / 1000u;
            ch->car_inc = (uint32_t)(((uint64_t)185ULL << 32) / (uint64_t)sr);
            ch->car_inc_end = (uint32_t)(((uint64_t)60ULL << 32) / (uint64_t)sr);
            ch->svf.f_q12 = audio_calc_svf_f_q12(650u, sr);
            ch->svf.q_q12 = AUDIO_SVF_Q_GENTLE;
            ch->amp_env.level_q15 = 32767;
            ch->amp_env.stage = ENV_DECAY;
            ch->amp_env.decay_coeff = audio_scale_rate_for_sr(100, sr);
            ch->amp_env.sustain_q15 = 0;
            st->impact_flash = 96u;
            break;

        default:
            ch->active = 0u;
            m->sfx_mode = SFX_MODE_NONE;
            break;
    }
}

static int16_t audio_render_sfx_voice(AudioState *st, uint8_t slot) {
    SynthChannel *ch = &st->channels[AUDIO_MUSIC_CHANNELS + slot];
    SfxMeta *m = &st->sfx_meta[slot];
    int32_t noise;
    int32_t lp = 0;
    int32_t bp = 0;
    int32_t out = 0;

    if (!ch->active || m->sfx_mode == SFX_MODE_NONE) {
        return 0;
    }
    if (m->delay_samples > 0u) {
        m->delay_samples--;
        return 0;
    }
    m->timer_samples++;
    if (m->timer_samples >= m->total_samples || ch->amp_env.stage == ENV_OFF) {
        ch->active = 0u;
        m->sfx_mode = SFX_MODE_NONE;
        return 0;
    }

    noise = (int32_t)(audio_lfsr_next(&st->lfsr) & 0xFFFFu) - 32768;

    switch (m->sfx_mode) {
        case SFX_MODE_NOISE_SWEEP:
            if (ch->svf.f_q12 > 140) {
                ch->svf.f_q12 -= 1;
            }
            audio_svf_process(&ch->svf, noise, NULL, &bp, NULL);
            out = audio_sar(bp * ch->amp_env.level_q15, 15u);
            break;

        case SFX_MODE_IMPACT:
            if (ch->car_inc > ch->car_inc_end) {
                uint32_t d = (ch->car_inc - ch->car_inc_end) >> 8;
                if (d == 0u) {
                    d = 1u;
                }
                ch->car_inc -= d;
            }
            ch->car_phase += ch->car_inc;
            audio_svf_process(&ch->svf, noise, &lp, NULL, NULL);
            out = audio_sar((int32_t)audio_lut_sin_interp(ch->car_phase) * 3 + lp, 2u);
            out = audio_sar(out * ch->amp_env.level_q15, 15u);
            break;

        case SFX_MODE_DIG_ROCK:
            ch->car_phase += ch->car_inc;
            audio_svf_process(&ch->svf, noise, NULL, &bp, NULL);
            out = audio_sar((int32_t)audio_lut_sin_interp(ch->car_phase) + bp * 2, 2u);
            out = audio_sar(out * ch->amp_env.level_q15, 15u);
            break;

        case SFX_MODE_TWO_NOTE:
            if (!m->second_note_fired && m->timer_samples >= m->second_note_at) {
                m->second_note_fired = 1u;
                ch->car_inc = m->second_note_inc;
                ch->mod_inc = ch->car_inc * 2u;
                ch->amp_env.level_q15 = 28000;
            }
            out = (int32_t)audio_fm_step(st, ch, 0);
            return (int16_t)out;

        case SFX_MODE_DIG_METAL:
        case SFX_MODE_BELL:
        case SFX_MODE_UI_PLUCK:
            out = (int32_t)audio_fm_step(st, ch, 0);
            return (int16_t)out;

        case SFX_MODE_HEARTBEAT:
            ch->car_phase += ch->car_inc;
            out = audio_sar((int32_t)audio_lut_sin_interp(ch->car_phase) * ch->amp_env.level_q15, 15u);
            break;

        case SFX_MODE_FOOTSTEP:
            audio_svf_process(&ch->svf, noise, NULL, &bp, NULL);
            out = audio_sar(bp * ch->amp_env.level_q15, 15u);
            break;

        default:
            break;
    }

    out = audio_sar(out * (int32_t)ch->velocity_q8, 8u);
    if (out > 32767) {
        out = 32767;
    } else if (out < -32767) {
        out = -32767;
    }
    return (int16_t)out;
}

/* =========================================================================
 * Spatial Environmental Soundscape (2 dedicated Ambience buses)
 * ========================================================================= */
static void audio_render_ambience(AudioState *st, int32_t *out_l, int32_t *out_r,
                                  int32_t *out_echo_send) {
    int32_t white = (int32_t)(audio_lfsr_next(&st->lfsr) & 0xFFFFu) - 32768;
    int32_t pink;
    int32_t amb_l = 0;
    int32_t amb_r = 0;
    int32_t echo_send = 0;
    uint8_t i;

    /* Fast 3-pole integer pinking filter */
    st->pink_b0 = audio_sar(st->pink_b0 * 63 + white, 6u);
    st->pink_b1 = audio_sar(st->pink_b1 * 15 + white, 4u);
    st->pink_b2 = audio_sar(st->pink_b2 * 3 + white, 2u);
    pink = audio_sar(st->pink_b0 * 2 + st->pink_b1 + st->pink_b2, 2u);

    /* Update river shore asynchronous LFOs (0.17 Hz and 0.29 Hz) */
    st->shore_lfo1_phase += st->shore_lfo1_inc;
    st->shore_lfo2_phase += st->shore_lfo2_inc;

    for (i = 0u; i < 6u; i++) {
        AmbEmitter *em = &st->amb_emitters[i];
        int32_t lvl_u8;
        int32_t gain;
        int32_t pan;
        int32_t sig = 0;
        int32_t gl;
        int32_t gr;

        em->level_cur_q16 = audio_slew_param(em->level_cur_q16, em->level_target_q16, 10u);
        em->pan_cur_q16 = audio_slew_param(em->pan_cur_q16, em->pan_target_q16, 9u);
        lvl_u8 = em->level_cur_q16 >> 8;
        if (lvl_u8 <= 0) {
            continue;
        }
        if (lvl_u8 > 255) {
            lvl_u8 = 255;
        }
        gain = (int32_t)AUDIO_VOL_LUT[lvl_u8];
        pan = em->pan_cur_q16 >> 8;
        if (pan < 0) {
            pan = 0;
        } else if (pan > 255) {
            pan = 255;
        }

        if (i == AMB_RIVER) {
            int32_t bp_lo = 0;
            int32_t bp_hi = 0;
            int32_t s1 = (int32_t)audio_lut_sin_interp(st->shore_lfo1_phase);
            int32_t s2 = (int32_t)audio_lut_sin_interp(st->shore_lfo2_phase);
            int32_t swell = audio_sar((s1 + s2) + 65536, 9u); /* ~0..255 */
            if (swell < 0) {
                swell = 0;
            } else if (swell > 255) {
                swell = 255;
            }
            st->water_swell = (uint8_t)swell;
            st->river_bp_lo.f_q12 = st->svf_f_river_lo;
            st->river_bp_hi.f_q12 = st->svf_f_river_hi + (swell << 1);
            if (st->river_bp_hi.f_q12 > 3000) {
                st->river_bp_hi.f_q12 = 3000;
            }
            audio_svf_process(&st->river_bp_lo, pink, NULL, &bp_lo, NULL);
            audio_svf_process(&st->river_bp_hi, pink, NULL, &bp_hi, NULL);
            sig = audio_sar(bp_lo, 1u) + audio_sar(bp_hi * swell, 9u);
        } else if (i == AMB_BREEZE) {
            int32_t lp = 0;
            st->breeze_lp.f_q12 = st->svf_f_breeze;
            audio_svf_process(&st->breeze_lp, pink, &lp, NULL, NULL);
            sig = audio_sar(lp, 1u);
            /* Sparse distant 2-note FM bird chirp during daytime */
            if (st->time_phase < 2u) {
                if (st->bird_samples_left > 0u) {
                    st->bird_phase += st->bird_inc;
                    st->bird_inc += st->sample_rate / 12u;
                    sig += audio_sar((int32_t)audio_lut_sin_interp(st->bird_phase), 4u);
                    st->bird_samples_left--;
                } else if (st->bird_timer == 0u) {
                    st->bird_timer = st->sample_rate * (4u + (audio_rng_next(&st->rng_state) % 6u));
                    st->bird_inc = (uint32_t)(((uint64_t)2300ULL << 32) / (uint64_t)st->sample_rate);
                    st->bird_phase = 0u;
                    st->bird_samples_left = (st->sample_rate * 40u) / 1000u;
                } else {
                    st->bird_timer--;
                }
            }
        } else if (i == AMB_CRICKET) {
            uint32_t cycle = st->sample_rate; /* ~1 s cycle */
            uint32_t pos = st->cricket_timer % cycle;
            st->cricket_timer++;
            if (pos < (st->sample_rate / 6u)) {
                uint32_t pulse = (pos / (st->sample_rate / 36u)) & 1u;
                if (pulse == 0u) {
                    st->cricket_phase += st->cricket_inc;
                    sig = audio_sar((int32_t)audio_lut_sin_interp(st->cricket_phase), 4u);
                }
            }
        } else if (i == AMB_FORGE || i == AMB_HEARTH) {
            int32_t lp = 0;
            st->hearth_lp.f_q12 = st->svf_f_hearth;
            audio_svf_process(&st->hearth_lp, pink, &lp, NULL, NULL);
            sig = audio_sar(lp, 1u);
            if ((audio_lfsr_next(&st->lfsr) & 0x3FFu) == 1u) {
                sig += audio_sar(white, 3u); /* Gentle fire crackle */
            }
        } else if (i == AMB_CAVERN) {
            int32_t lp = 0;
            st->cavern_lp.f_q12 = st->svf_f_cavern;
            audio_svf_process(&st->cavern_lp, pink, &lp, NULL, NULL);
            sig = audio_sar(lp, 1u);
            /* Echoing cavern water drip (880 -> 1,620 Hz 30 ms sine) */
            if (st->drip_samples_left > 0u) {
                int32_t drip;
                st->drip_phase += st->drip_inc;
                st->drip_inc += st->sample_rate / 16u;
                drip = audio_sar((int32_t)audio_lut_sin_interp(st->drip_phase), 3u);
                sig += drip;
                echo_send += drip;
                st->drip_samples_left--;
            } else if (st->drip_timer == 0u) {
                st->drip_timer = st->sample_rate * (2u + (audio_rng_next(&st->rng_state) % 4u));
                st->drip_inc = (uint32_t)(((uint64_t)880ULL << 32) / (uint64_t)st->sample_rate);
                st->drip_phase = 0u;
                st->drip_samples_left = (st->sample_rate * 30u) / 1000u;
            } else {
                st->drip_timer--;
            }
        }

        sig = audio_sar(sig * gain, 15u);
        gl = (int32_t)AUDIO_VOL_LUT[(pan <= 128) ? 255 : (255 - ((pan - 128) * 2 - 1))];
        gr = (int32_t)AUDIO_VOL_LUT[(pan >= 128) ? 255 : (pan * 2)];
        amb_l += audio_sar(sig * gl, 15u);
        amb_r += audio_sar(sig * gr, 15u);
    }

    *out_l = amb_l;
    *out_r = amb_r;
    *out_echo_send = echo_send;
}

/* =========================================================================
 * Public API Implementation
 * ========================================================================= */
size_t audio_state_size(void) {
    return sizeof(AudioState);
}

bool audio_init(void *audio_mem, size_t mem_size, uint32_t sample_rate, uint8_t channels) {
    AudioState *st;
    uint32_t i;
    if (audio_mem == NULL || mem_size < sizeof(AudioState)) {
        return false;
    }
    if (sample_rate < 8000u) {
        sample_rate = 22050u;
    }
    if (channels < 1u) {
        channels = 1u;
    } else if (channels > 2u) {
        channels = 2u;
    }

    memset(audio_mem, 0, sizeof(AudioState));
    st = (AudioState *)audio_mem;
    st->sample_rate = sample_rate;
    st->out_channels = channels;
    st->ks_half_rate = (sample_rate > 24000u && AUDIO_KS_BUF_LEN <= 512u) ? 1u : 0u;
    st->lfsr = 0xACE1u;
    st->rng_state = 0x13579BDFu;
    st->dialogue_tick_on = 0u; /* Strictly OFF by default (zero talking blips!) */

    /* Precompute sample-rate-accurate Chamberlin SVF f_q12 coefficients */
    for (i = 0u; i < AUDIO_SVF_LUT_SIZE; i++) {
        st->svf_f_lut[i] = audio_calc_svf_f_q12(AUDIO_SVF_REF_HZ[i], sample_rate);
    }
    st->svf_f_outdoor = audio_calc_svf_f_q12(18000u, sample_rate);
    st->svf_f_wood_interior = audio_calc_svf_f_q12(2600u, sample_rate);
    st->svf_f_stone = audio_calc_svf_f_q12(12000u, sample_rate);
    st->svf_f_river_lo = audio_calc_svf_f_q12(560u, sample_rate);
    st->svf_f_river_hi = audio_calc_svf_f_q12(1450u, sample_rate);
    st->svf_f_breeze = audio_calc_svf_f_q12(220u, sample_rate);
    st->svf_f_cricket = audio_calc_svf_f_q12(4100u, sample_rate);
    st->svf_f_hearth = audio_calc_svf_f_q12(180u, sample_rate);
    st->svf_f_cavern = audio_calc_svf_f_q12(95u, sample_rate);
    st->svf_f_snare = audio_calc_svf_f_q12(1150u, sample_rate);
    st->svf_f_shaker = audio_calc_svf_f_q12(4800u, sample_rate);
    st->svf_f_kick = audio_calc_svf_f_q12(180u, sample_rate);
    st->svf_f_ui_click = audio_calc_svf_f_q12(900u, sample_rate);

    /* LFO phase increments */
    st->vib_inc = (uint32_t)(((uint64_t)52ULL << 32) / ((uint64_t)sample_rate * 10ULL));
    st->shore_lfo1_inc = (uint32_t)(((uint64_t)17ULL << 32) / ((uint64_t)sample_rate * 100ULL));
    st->shore_lfo2_inc = (uint32_t)(((uint64_t)29ULL << 32) / ((uint64_t)sample_rate * 100ULL));
    st->cricket_inc = (uint32_t)(((uint64_t)4100ULL << 32) / (uint64_t)sample_rate);
    st->bird_timer = sample_rate * 3u;
    st->drip_timer = sample_rate * 2u;

    /* Echo delay time: ~185 ms capped strictly to buffer length */
    {
        uint32_t d = (sample_rate * 185u) / 1000u;
        if (d < 64u) {
            d = 64u;
        }
        if (d >= AUDIO_ECHO_LEN) {
            d = AUDIO_ECHO_LEN - 1u;
        }
        st->echo_delay_samples = (uint16_t)d;
    }

    /* Master LPF filters start wide open (outdoor sunlit clarity) */
    st->master_lpf_l.f_q12 = st->svf_f_outdoor;
    st->master_lpf_l.q_q12 = AUDIO_SVF_Q_GENTLE;
    st->master_lpf_r.f_q12 = st->svf_f_outdoor;
    st->master_lpf_r.q_q12 = AUDIO_SVF_Q_GENTLE;
    st->river_bp_lo.q_q12 = AUDIO_SVF_Q_MED;
    st->river_bp_hi.q_q12 = AUDIO_SVF_Q_MED;
    st->breeze_lp.q_q12 = AUDIO_SVF_Q_GENTLE;
    st->hearth_lp.q_q12 = AUDIO_SVF_Q_GENTLE;
    st->cavern_lp.q_q12 = AUDIO_SVF_Q_GENTLE;

    /* Exact 0.85 s indoor LPF sweep rate: 65535 / (0.85 * sr) */
    {
        uint32_t sweep_samples = (sample_rate * 85u) / 100u;
        if (sweep_samples < 1u) {
            sweep_samples = 1u;
        }
        st->indoor_step_q16 = (int32_t)(65535u / sweep_samples);
        if (st->indoor_step_q16 < 1) {
            st->indoor_step_q16 = 1;
        }
    }

    /* Initial steady playback state on Village Overworld Suite */
    st->music_fade_cur_q16 = 255 << 8;
    st->music_fade_target_q16 = 255 << 8;
    st->duck_cur_q16 = 255 << 8;
    st->duck_target_q16 = 255 << 8;
    st->perc_indoor_cur_q16 = 255 << 8;
    st->perc_indoor_target_q16 = 255 << 8;
    st->indoor_mix_cur_q16 = 0;
    st->indoor_mix_target_q16 = 0;

    for (i = 0u; i < 6u; i++) {
        st->amb_emitters[i].pan_cur_q16 = 128 << 8;
        st->amb_emitters[i].pan_target_q16 = 128 << 8;
    }

    audio_reset_sequencer_for_zone(st, ZONE_VILLAGE);
    audio_update_layer_gains(st);
    return true;
}

void audio_push_cmd(EngineContext *ctx, AudioCmd cmd) {
    uint16_t head;
    uint16_t next;
    if (ctx == NULL) {
        return;
    }
    head = ctx->audio_q_head;
    next = (uint16_t)((head + 1u) & (MAX_AUDIO_CMDS - 1u));
    if (next == ctx->audio_q_tail) {
        return; /* Ring buffer full: drop gracefully without blocking */
    }
    ctx->audio_queue[head] = cmd;
    ctx->audio_q_head = next;
}

static void audio_handle_command(AudioState *st, AudioCmd cmd) {
    switch (cmd.cmd_type) {
        case AUD_CMD_SET_MAJOR_ZONE: {
            uint8_t zone = cmd.id & 3u;
            /* Rapid-doorway hysteresis: stepping back to original zone cancels transition cleanly! */
            if (zone == st->cur_zone) {
                if (st->trans_state == MTRANS_FADING_OUT) {
                    st->trans_state = MTRANS_PLAYING;
                    st->music_fade_target_q16 = 255 << 8;
                    st->pending_zone = zone;
                } else if (st->trans_state == MTRANS_ATMOSPHERIC_BREATH) {
                    audio_reset_sequencer_for_zone(st, zone);
                    st->trans_state = MTRANS_FADING_IN;
                    st->trans_total_samples = (st->sample_rate * 15u) / 10u;
                    st->trans_samples_left = st->trans_total_samples;
                    st->music_fade_cur_q16 = 0;
                    st->music_fade_target_q16 = 255 << 8;
                    st->pending_zone = zone;
                } else {
                    st->music_fade_target_q16 = 255 << 8;
                    st->pending_zone = zone;
                }
                break;
            }
            if (st->trans_state != MTRANS_PLAYING && zone == st->pending_zone) {
                break;
            }
            if (st->trans_state == MTRANS_FADING_OUT || st->trans_state == MTRANS_ATMOSPHERIC_BREATH) {
                /* Already fading out or breathing: retarget pending zone seamlessly without a click */
                st->pending_zone = zone;
                st->hysteresis_samples = st->sample_rate * 4u;
                break;
            }
            /* Begin 4-stage organic transition: Fade-Out (2.0 s) -> Breath (1.0 s) -> Fade-In (1.5 s) */
            {
                uint32_t total = (cmd.extra >= 400u)
                    ? (st->sample_rate * (uint32_t)cmd.extra) / 1000u
                    : (st->sample_rate * 20u) / 10u;
                int32_t cur = st->music_fade_cur_q16;
                if (cur < 0) {
                    cur = 0;
                } else if (cur > (255 << 8)) {
                    cur = 255 << 8;
                }
                st->pending_zone = zone;
                st->trans_state = MTRANS_FADING_OUT;
                st->trans_total_samples = total;
                st->trans_samples_left = (uint32_t)(
                    ((uint64_t)total * (uint64_t)cur) / (255ULL << 8));
                st->music_fade_target_q16 = 0;
                st->hysteresis_samples = st->sample_rate * 4u;
            }
            break;
        }

        case AUD_CMD_SET_ACOUSTIC_SPACE: {
            /* NEVER stop or swap the song! Smoothly sweep indoor low-pass filter */
            st->acoustic_space = cmd.id;
            if (cmd.id == SPACE_WOOD_INTERIOR) {
                st->indoor_mix_target_q16 = 65535;
                st->perc_indoor_target_q16 = 90 << 8; /* -9 dB outdoor percussion */
                st->reverb_send_target_q16 = 16 << 8;
            } else if (cmd.id == SPACE_STONE_CHAMBER) {
                st->indoor_mix_target_q16 = 16384;
                st->perc_indoor_target_q16 = 220 << 8;
                st->reverb_send_target_q16 = 96 << 8;
            } else {
                st->indoor_mix_target_q16 = 0;
                st->perc_indoor_target_q16 = 255 << 8;
                st->reverb_send_target_q16 = (int32_t)AUDIO_SONGS[st->cur_zone].reverb_send_q8 << 8;
            }
            break;
        }

        case AUD_CMD_SET_TIME_PHASE:
            st->time_phase = cmd.id;
            if (st->cur_zone == ZONE_VILLAGE) {
                const SongDef *song = &AUDIO_SONGS[ZONE_VILLAGE];
                if (cmd.id >= 2u) {
                    st->bpm_target_q8 = (int32_t)song->bpm_dusk << 8;
                    st->dusk_mix_target_q16 = 255 << 8;
                } else {
                    st->bpm_target_q8 = (int32_t)song->bpm_day << 8;
                    st->dusk_mix_target_q16 = 0;
                }
            }
            break;

        case AUD_CMD_SET_TENSION:
            st->tension_target_q16 = (int32_t)cmd.param_a << 8;
            if (st->cur_zone == ZONE_GYM && cmd.param_a >= 180u) {
                st->gym_phase2_req = 1u;
            }
            break;

        case AUD_CMD_UPDATE_AMBIENCE:
            if (cmd.id < 6u) {
                st->amb_emitters[cmd.id].level_target_q16 = (int32_t)cmd.param_a << 8;
                st->amb_emitters[cmd.id].pan_target_q16 = (int32_t)cmd.param_b << 8;
            }
            break;

        case AUD_CMD_PLAY_SFX:
            audio_trigger_sfx(st, cmd.id, cmd.param_a, cmd.param_b);
            break;

        case AUD_CMD_UI_FEEDBACK:
            /* Zero villager speech blips! Only clean classic confirms/cancels/alerts */
            if (cmd.id == 0u) {
                audio_trigger_sfx(st, SFX_UI_CONFIRM, (cmd.param_a ? cmd.param_a : 180u), 128u);
            } else if (cmd.id == 1u) {
                audio_trigger_sfx(st, SFX_UI_CANCEL, (cmd.param_a ? cmd.param_a : 160u), 128u);
            } else if (cmd.id == 2u) {
                audio_trigger_sfx(st, SFX_UI_CURSOR, (cmd.param_a ? cmd.param_a : 120u), 128u);
            } else if (cmd.id == 3u && st->dialogue_tick_on != 0u) {
                audio_trigger_sfx(st, SFX_UI_CURSOR, 70u, 128u);
            } else if (cmd.id == 4u) {
                audio_trigger_sfx(st, SFX_STALKER_ALERT, 220u, 128u);
            }
            break;

        case AUD_CMD_TRIGGER_FANFARE:
            /* 4-note ascending Relic Chest arpeggio; ducks music by -6 dB, never stops it */
            st->fanfare_active = 1u;
            st->fanfare_step = 0u;
            st->fanfare_timer = 0u;
            st->fanfare_next_at = 0u;
            st->duck_target_q16 = 128 << 8; /* ~-6 dB */
            st->duck_hold_samples = (st->sample_rate * 18u) / 10u;
            break;

        default:
            break;
    }
}

void audio_process_commands(void *audio_mem, EngineContext *ctx) {
    AudioState *st;
    uint16_t tail;
    if (audio_mem == NULL || ctx == NULL) {
        return;
    }
    st = (AudioState *)audio_mem;
    tail = ctx->audio_q_tail;
    while (tail != ctx->audio_q_head) {
        AudioCmd cmd = ctx->audio_queue[tail];
        tail = (uint16_t)((tail + 1u) & (MAX_AUDIO_CMDS - 1u));
        audio_handle_command(st, cmd);
    }
    ctx->audio_q_tail = tail;
}

void audio_render_block(void *audio_mem, int16_t *pcm_out, uint32_t sample_frames,
                        AudioVisSync *out_av_sync) {
    AudioState *st;
    uint32_t f;
    uint8_t  t;
    uint8_t  ch_out;

    if (audio_mem == NULL || pcm_out == NULL) {
        return;
    }
    st = (AudioState *)audio_mem;
    ch_out = st->out_channels;
    st->block_seq++;

    for (f = 0u; f < sample_frames; f++) {
        int32_t vib_lfo;
        int32_t mus_l = 0;
        int32_t mus_r = 0;
        int32_t sfx_l = 0;
        int32_t sfx_r = 0;
        int32_t amb_l = 0;
        int32_t amb_r = 0;
        int32_t amb_echo = 0;
        int32_t mus_fade_g;
        int32_t duck_g;
        int32_t total_mus_g;
        int32_t rev_send;
        int32_t wet_in;
        int32_t echo_rd;
        int32_t master_l;
        int32_t master_r;
        int16_t out_l;
        int16_t out_r;

        /* Control-rate tick (every 16 samples): ADSR, tension/time slewing, transitions */
        if (st->ctrl_counter == 0u) {
            for (t = 0u; t < (AUDIO_MUSIC_CHANNELS + AUDIO_SFX_CHANNELS); t++) {
                SynthChannel *ch = &st->channels[t];
                if (ch->active != 0u) {
                    (void)audio_adsr_tick(&ch->amp_env);
                    (void)audio_adsr_tick(&ch->mod_env);
                    if (ch->age_ctrl_ticks < 65000u) {
                        ch->age_ctrl_ticks++;
                    }
                    if (t < AUDIO_MUSIC_CHANNELS && ch->amp_env.stage == ENV_OFF &&
                        ch->engine != AUDIO_ENG_KS) {
                        ch->active = 0u;
                    }
                }
            }
            /* Tension slew: faster rise for Hunt, slower cooldown (~4.5 s) */
            if (st->tension_target_q16 > st->tension_cur_q16) {
                st->tension_cur_q16 = audio_slew_param(st->tension_cur_q16, st->tension_target_q16, 8u);
            } else {
                st->tension_cur_q16 = audio_slew_param(st->tension_cur_q16, st->tension_target_q16, 11u);
            }
            /* Gradual time-of-day BPM glide & dusk mix */
            st->dusk_mix_cur_q16 = audio_slew_param(st->dusk_mix_cur_q16, st->dusk_mix_target_q16, 12u);
            st->bpm_cur_q8 = audio_slew_param(st->bpm_cur_q8, st->bpm_target_q8, 12u);
            st->samples_per_16th = audio_samples_per_16th(st->sample_rate, st->bpm_cur_q8);
            audio_update_layer_gains(st);

            /* Smooth indoor percussion attenuation & reverb send */
            st->perc_indoor_cur_q16 = audio_slew_param(
                st->perc_indoor_cur_q16, st->perc_indoor_target_q16, 8u);
            st->reverb_send_cur_q16 = audio_slew_param(
                st->reverb_send_cur_q16, st->reverb_send_target_q16, 9u);

            if (st->gem_streak_timer > AUDIO_CTRL_DIV) {
                st->gem_streak_timer -= AUDIO_CTRL_DIV;
            } else {
                st->gem_streak_timer = 0u;
                st->gem_streak = 0u;
            }
            if (st->hysteresis_samples > AUDIO_CTRL_DIV) {
                st->hysteresis_samples -= AUDIO_CTRL_DIV;
            } else {
                st->hysteresis_samples = 0u;
            }
        }
        st->ctrl_counter = (uint8_t)((st->ctrl_counter + 1u) & (AUDIO_CTRL_DIV - 1u));

        /* 4-Stage Organic Music Transition State Machine */
        if (st->trans_state == MTRANS_FADING_OUT) {
            if (st->trans_samples_left > 0u) {
                st->trans_samples_left--;
            }
            if (st->trans_total_samples > 0u) {
                st->music_fade_cur_q16 = (int32_t)(
                    ((uint64_t)st->trans_samples_left * (255ULL << 8)) /
                    (uint64_t)st->trans_total_samples);
            }
            if (st->trans_samples_left == 0u) {
                /* Stage 2: Atmospheric Breath (1.0 s ambience-only palate cleanser) */
                st->trans_state = MTRANS_ATMOSPHERIC_BREATH;
                st->trans_total_samples = st->sample_rate;
                st->trans_samples_left = st->trans_total_samples;
                st->music_fade_cur_q16 = 0;
            }
        } else if (st->trans_state == MTRANS_ATMOSPHERIC_BREATH) {
            if (st->trans_samples_left > 0u) {
                st->trans_samples_left--;
            }
            if (st->trans_samples_left == 0u) {
                /* Stage 3: Gentle Bar-1 Entrance (1.5 s smooth logarithmic fade-in) */
                audio_reset_sequencer_for_zone(st, st->pending_zone);
                st->trans_state = MTRANS_FADING_IN;
                st->trans_total_samples = (st->sample_rate * 15u) / 10u;
                st->trans_samples_left = st->trans_total_samples;
                st->music_fade_cur_q16 = 0;
                st->music_fade_target_q16 = 255 << 8;
            }
        } else if (st->trans_state == MTRANS_FADING_IN) {
            if (st->trans_samples_left > 0u) {
                st->trans_samples_left--;
            }
            if (st->trans_total_samples > 0u) {
                uint32_t done = st->trans_total_samples - st->trans_samples_left;
                st->music_fade_cur_q16 = (int32_t)(
                    ((uint64_t)done * (255ULL << 8)) / (uint64_t)st->trans_total_samples);
            }
            if (st->trans_samples_left == 0u) {
                st->trans_state = MTRANS_PLAYING;
                st->music_fade_cur_q16 = 255 << 8;
                st->music_fade_target_q16 = 255 << 8;
            }
        } else {
            st->music_fade_cur_q16 = audio_slew_param(
                st->music_fade_cur_q16, st->music_fade_target_q16, 10u);
        }

        /* Gentle music ducking (bells & Relic Chest fanfare) */
        if (st->duck_hold_samples > 0u) {
            st->duck_hold_samples--;
        } else {
            st->duck_target_q16 = 255 << 8;
        }
        st->duck_cur_q16 = audio_slew_param(st->duck_cur_q16, st->duck_target_q16, 10u);

        /* Exact 0.85 s indoor LPF sweep */
        if (st->indoor_mix_cur_q16 < st->indoor_mix_target_q16) {
            st->indoor_mix_cur_q16 += st->indoor_step_q16;
            if (st->indoor_mix_cur_q16 > st->indoor_mix_target_q16) {
                st->indoor_mix_cur_q16 = st->indoor_mix_target_q16;
            }
        } else if (st->indoor_mix_cur_q16 > st->indoor_mix_target_q16) {
            st->indoor_mix_cur_q16 -= st->indoor_step_q16;
            if (st->indoor_mix_cur_q16 < st->indoor_mix_target_q16) {
                st->indoor_mix_cur_q16 = st->indoor_mix_target_q16;
            }
        }

        /* Relic Chest 4-note ascending fanfare scheduler */
        if (st->fanfare_active != 0u) {
            static const uint8_t fanfare_notes[4] = { 62u, 66u, 69u, 74u };
            if (st->fanfare_timer >= st->fanfare_next_at) {
                if (st->fanfare_step < 4u) {
                    audio_trigger_music_note(
                        st, 1u, PATCH_BRASS, fanfare_notes[st->fanfare_step],
                        13u, (st->fanfare_step == 3u) ? 14u : 4u);
                    audio_trigger_music_note(
                        st, 2u, PATCH_HARP, (uint8_t)(fanfare_notes[st->fanfare_step] + 12u),
                        12u, 8u);
                    st->fanfare_step++;
                    st->fanfare_next_at += (st->sample_rate * 22u) / 100u;
                } else {
                    st->fanfare_active = 0u;
                }
            }
            st->fanfare_timer++;
        }

        /* Sequencer step timer */
        if (st->step_sample_accum == 0u) {
            audio_sequencer_step_16th(st);
        }
        st->step_sample_accum++;
        if (st->step_sample_accum >= st->samples_per_16th) {
            st->step_sample_accum = 0u;
        }

        /* Shared vibrato LFO */
        st->vib_phase += st->vib_inc;
        vib_lfo = (int32_t)audio_lut_sin_interp(st->vib_phase);

        /* Toggle Karplus-Strong half-rate interpolation flag for 44.1 / 48 kHz */
        st->ks_phase_tog ^= 1u;

        /* 1. Sum all 6 Music channels */
        for (t = 0u; t < AUDIO_MUSIC_CHANNELS; t++) {
            SynthChannel *ch = &st->channels[t];
            int32_t s = 0;
            int32_t g_u8;
            int32_t g;
            int32_t pan;
            int32_t gl;
            int32_t gr;

            ch->gain_cur_q16 = audio_slew_param(ch->gain_cur_q16, ch->gain_target_q16, 9u);
            ch->pan_cur_q16 = audio_slew_param(ch->pan_cur_q16, ch->pan_target_q16, 9u);
            if (!ch->active) {
                continue;
            }
            if (ch->engine == AUDIO_ENG_FM) {
                s = (int32_t)audio_fm_step(st, ch, vib_lfo);
            } else if (ch->engine == AUDIO_ENG_KS) {
                s = audio_sar((int32_t)audio_ks_sample(st, ch->ks_voice_idx) *
                              (int32_t)AUDIO_PATCHES[ch->patch_id].base_gain_q8, 8u);
            } else if (ch->engine == AUDIO_ENG_SUB) {
                s = (int32_t)audio_sub_step(ch, vib_lfo);
            } else {
                s = (int32_t)audio_perc_step(st, ch);
            }

            g_u8 = ch->gain_cur_q16 >> 8;
            if (g_u8 < 0) {
                g_u8 = 0;
            } else if (g_u8 > 255) {
                g_u8 = 255;
            }
            g = (int32_t)AUDIO_VOL_LUT[g_u8];
            s = audio_sar(s * g, 15u);

            pan = ch->pan_cur_q16 >> 8;
            if (pan < 0) {
                pan = 0;
            } else if (pan > 255) {
                pan = 255;
            }
            gl = (int32_t)AUDIO_VOL_LUT[(pan <= 128) ? 255 : (255 - ((pan - 128) * 2 - 1))];
            gr = (int32_t)AUDIO_VOL_LUT[(pan >= 128) ? 255 : (pan * 2)];
            mus_l += audio_sar(s * gl, 15u);
            mus_r += audio_sar(s * gr, 15u);
        }

        /* Balanced headroom trim on 6-voice music bus (0.75x) */
        mus_l = audio_sar(mus_l * 3, 2u);
        mus_r = audio_sar(mus_r * 3, 2u);

        /* Indoor Acoustic SVF Low-Pass Filter (smooth dry/wet crossfade over 0.85 s) */
        {
            int32_t mix_q8 = st->indoor_mix_cur_q16 >> 8; /* 0..255 */
            int32_t lp_l = 0;
            int32_t lp_r = 0;
            int32_t target_f = st->svf_f_outdoor +
                audio_sar((st->svf_f_wood_interior - st->svf_f_outdoor) * mix_q8, 8u);
            st->master_lpf_l.f_q12 = target_f;
            st->master_lpf_r.f_q12 = target_f;
            audio_svf_process(&st->master_lpf_l, mus_l, &lp_l, NULL, NULL);
            audio_svf_process(&st->master_lpf_r, mus_r, &lp_r, NULL, NULL);
            mus_l = audio_sar(mus_l * (255 - mix_q8) + lp_l * mix_q8, 8u);
            mus_r = audio_sar(mus_r * (255 - mix_q8) + lp_r * mix_q8, 8u);
        }

        /* Logarithmic organic fade & ducking multipliers */
        {
            int32_t fi = st->music_fade_cur_q16 >> 8;
            int32_t di = st->duck_cur_q16 >> 8;
            if (fi < 0) { fi = 0; } else if (fi > 255) { fi = 255; }
            if (di < 0) { di = 0; } else if (di > 255) { di = 255; }
            mus_fade_g = (int32_t)AUDIO_VOL_LUT[fi];
            duck_g = (int32_t)AUDIO_VOL_LUT[di];
            total_mus_g = audio_sar(mus_fade_g * duck_g, 15u);
            mus_l = audio_sar(mus_l * total_mus_g, 15u);
            mus_r = audio_sar(mus_r * total_mus_g, 15u);
        }

        /* 2. Sum 2 SFX channels */
        for (t = 0u; t < AUDIO_SFX_CHANNELS; t++) {
            int32_t s = (int32_t)audio_render_sfx_voice(st, t);
            SynthChannel *ch = &st->channels[AUDIO_MUSIC_CHANNELS + t];
            int32_t pan = ch->pan_cur_q16 >> 8;
            int32_t gl;
            int32_t gr;
            if (pan < 0) { pan = 0; } else if (pan > 255) { pan = 255; }
            gl = (int32_t)AUDIO_VOL_LUT[(pan <= 128) ? 255 : (255 - ((pan - 128) * 2 - 1))];
            gr = (int32_t)AUDIO_VOL_LUT[(pan >= 128) ? 255 : (pan * 2)];
            sfx_l += audio_sar(s * gl, 15u);
            sfx_r += audio_sar(s * gr, 15u);
        }
        /* Gentle SFX bus trim (0.75x) so peaks leave headroom over music */
        sfx_l = audio_sar(sfx_l * 3, 2u);
        sfx_r = audio_sar(sfx_r * 3, 2u);

        /* 3. Render 2 Ambience buses (6 smooth spatial emitters) */
        audio_render_ambience(st, &amb_l, &amb_r, &amb_echo);

        /* 4. 1-Tap Circular Cavern/Temple Echo Buffer (4,096 samples) */
        {
            uint16_t rd = (uint16_t)((st->echo_pos + AUDIO_ECHO_LEN - st->echo_delay_samples) &
                                     (AUDIO_ECHO_LEN - 1u));
            int32_t damped;
            echo_rd = (int32_t)st->echo_buf[rd];
            rev_send = st->reverb_send_cur_q16 >> 8;
            if (rev_send < 0) { rev_send = 0; } else if (rev_send > 255) { rev_send = 255; }
            st->reverb_depth = (uint8_t)rev_send;
            wet_in = audio_sar((mus_l + mus_r + sfx_l + sfx_r) * rev_send, 10u) +
                     audio_sar(amb_echo, 1u);
            /* 1-pole low-pass damping on feedback tail so echoes sound stone-warm */
            damped = audio_sar(echo_rd * 3 + st->reverb_lp_state, 2u);
            st->reverb_lp_state = damped;
            st->echo_buf[st->echo_pos] = audio_soft_clip_q15(wet_in + audio_sar(damped * 105, 8u));
            st->echo_pos = (uint16_t)((st->echo_pos + 1u) & (AUDIO_ECHO_LEN - 1u));
        }

        /* 5. Master Sum + Cubic Soft-Clip Limiter (clamped strictly to [-32767, 32767]) */
        master_l = mus_l + sfx_l + amb_l + audio_sar(echo_rd, 1u);
        master_r = mus_r + sfx_r + amb_r + audio_sar(echo_rd, 1u);

        /* Real-time low-frequency energy telemetry for AudioVisSync */
        {
            int32_t mono = audio_sar(master_l + master_r, 1u);
            int32_t am;
            st->bass_lp_state = audio_sar(st->bass_lp_state * 31 + mono, 5u);
            am = (st->bass_lp_state >= 0) ? st->bass_lp_state : -st->bass_lp_state;
            st->bass_accum += (uint32_t)am;
            st->bass_samples++;
        }

        out_l = audio_soft_clip_q15(master_l);
        out_r = audio_soft_clip_q15(master_r);
        if (ch_out == 1u) {
            pcm_out[f] = audio_soft_clip_q15(audio_sar((int32_t)out_l + (int32_t)out_r, 1u));
        } else {
            pcm_out[f * 2u] = out_l;
            pcm_out[f * 2u + 1u] = out_r;
        }
    }

    /* Update AudioVisSync telemetry at block boundary */
    if (st->bass_samples > 0u) {
        uint32_t avg = st->bass_accum / st->bass_samples;
        uint32_t scaled = avg >> 4;
        st->bass_energy = (scaled > 255u) ? 255u : (uint8_t)scaled;
        st->bass_accum = 0u;
        st->bass_samples = 0u;
    }
    if (out_av_sync != NULL) {
        out_av_sync->beat_pulse = st->beat_pulse;
        out_av_sync->bass_energy = st->bass_energy;
        out_av_sync->stalker_heartbeat = st->stalker_heartbeat;
        out_av_sync->water_swell = st->water_swell;
        out_av_sync->impact_flash = st->impact_flash;
        out_av_sync->reverb_depth = st->reverb_depth;
        out_av_sync->padding[0] = 0u;
        out_av_sync->padding[1] = 0u;
    }
    /* Smooth decay on block-rate visual pulse spikes */
    st->beat_pulse = (uint8_t)((st->beat_pulse * 210u) >> 8);
    st->stalker_heartbeat = (uint8_t)((st->stalker_heartbeat * 195u) >> 8);
    st->impact_flash = (uint8_t)((st->impact_flash * 170u) >> 8);
}
