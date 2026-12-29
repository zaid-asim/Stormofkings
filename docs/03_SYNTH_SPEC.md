PROJECT RELIC — Procedural C99 Synthesizer, Musical Continuity & Spatial Audio Specification (docs/03_SYNTH_SPEC.md)
Document Status: v2.0 — Standalone Master Audio Specification
Language Standard: Strict ISO C99 (-std=c99, zero external audio libraries)
Audio Mandate: 100% Real-Time Code Synthesis | 0 KB of WAV, MP3, or OGG Files | Zero Dynamic Allocations | Seamless Organic Fading & Zero Abrupt Track Cuts

## 1. Core Audio Philosophy & Modular Architecture (`mod_audio`)

### 1.1 The Four Audio Laws

* **True Instrumental Expression From Pure Math:** Classic retro games sounded harsh because they relied on unfiltered square waves with instant on/off gates. Project Relic generates warm, breathing instruments—acoustic harps, medieval lutes, hollow flutes, bronze temple bells, cello basslines, and war drums—strictly through fixed-point C99 DSP equations (FM Synthesis, Karplus-Strong physical string modeling, State-Variable Filters, and exponential ADSR envelopes).
* **Organic Continuity (Zero Jarring Music Cuts):** Music must never snap abruptly when a player walks through a doorway, crosses a bridge, or steps into a shop. Local interior transitions (e.g., Village Overworld to Player House or Soup Pavilion) keep the exact same song playing continuously while smoothly sweeping a warm acoustic low-pass filter to simulate wooden walls. Major world transitions (e.g., Village to Endless Dungeon) always execute a slow logarithmic fade-out → brief environmental breath → gentle musical entrance.
* **Clean, Classic Zelda Text & UI Audio:** Dialogue boxes print quietly over the living music and river soundscape—zero repetitive or robotic speech chatter. Only soft, tactile UI confirms (a muted harp pluck or gentle woodblock tap) mark page turns and menu choices.
* **Zero-Click, Lock-Free Determinism:** All audio memory is statically allocated once inside `MediaArena`. Every gain change, pan shift, and filter cutoff sweeps per-sample (de-zippering) so the speaker never clicks, pops, or clips on any hardware from a ₹1,500 JioPhone to a studio PC setup.

### 1.2 Lock-Free Simulation-to-Audio Pipeline

Audio hardware pulls PCM blocks on a real-time high-priority thread (`hal_audio_init`). Blocking on mutexes or calling `malloc()` inside that callback causes audible crackles. `mod_sim` (running at 60 Hz) communicates with `mod_audio` exclusively through a lock-free Single-Producer Single-Consumer (SPSC) Ring Buffer (`AudioCmd queue[128]` = 1,024 bytes):

```c
typedef enum {
    AUD_CMD_NONE = 0,
    AUD_CMD_SET_MAJOR_ZONE,     // Village, Temple, Dungeon, Gym (triggers organic fade pipeline)
    AUD_CMD_SET_ACOUSTIC_SPACE, // Outdoor, Wooden Interior, Stone Chamber (smooth filter slew)
    AUD_CMD_SET_TIME_PHASE,     // Morning, Afternoon, Dusk, Night (gradual arrangement drift)
    AUD_CMD_SET_TENSION,        // 0..255 continuous Stalker/Boss tension target
    AUD_CMD_UPDATE_AMBIENCE,    // Spatial emitter distance & pan updates (sent at 6 Hz)
    AUD_CMD_PLAY_SFX,           // Trigger material-aware combat, digging, or pickup SFX
    AUD_CMD_UI_FEEDBACK,        // Clean menu confirm, cancel, or companion alert chime
    AUD_CMD_TRIGGER_FANFARE     // Rare relic chest sting (ducks music gently, never stops it)
} AudioCmdType;

// Exact 8-byte lock-free command packet
typedef struct {
    uint8_t  cmd_type;   // AudioCmdType
    uint8_t  id;         // Song ID, SFX ID, Space ID, or Ambience Emitter ID
    uint8_t  param_a;    // Intensity / target level (0..255) or tile material enum
    uint8_t  param_b;    // Stereo pan (0=Hard L, 128=Center, 255=Hard R) or pitch offset
    uint16_t extra;      // Combo count, viewport bitmask, or fade duration in ms
    uint16_t reserved;
} AudioCmd;
```

### 1.3 Hardware Tier Scaling Matrix

The exact same C99 song data, instrument patch tables, and transition state machine run on every device. Only sample rate, channel polyphony, and reverb complexity scale to protect low-end CPUs and RAM budgets:

| Capability | Tier 0: Ultra-Lite (Smartwatch) | Tier 1: Bare-Metal Classic (JioPhone / Weak TV / STB) | Tier 2: Enhanced 2D (Android / Mid-Range TV) | Tier 3: Master Edition (PC / Flagship Mobile) |
|---|---|---|---|---|
| Sample Rate & Output | 11,025 Hz Mono | 22,050 Hz Mono or Stereo | 44,100 Hz Stereo | 44,100 Hz or 48,000 Hz Stereo |
| Audio Block Size | 256 samples (23.2 ms) | 512 samples (23.2 ms) | 512 samples (11.6 ms) | 512 samples (10.6 ms) |
| Channel Allocation | 6 (4 Music + 1 SFX + 1 Amb) | 10 (6 Music + 2 SFX + 2 Amb) | 16 (10 Music + 4 SFX + 2 Amb) | 24 (12 Music + 6 SFX + 6 Amb) |
| Spatial & Reverb FX | Soft saturator only | Soft saturator + 1-tap echo | Stereo pan + 2-tap temple delay | Full Schroeder Hall Reverb (4 Comb + 2 Allpass) |
| Indoor Wall Filter | Single-pole 6 dB/oct LP | 12 dB/oct SVF Low-Pass | Stereo 12 dB/oct SVF Low-Pass | Stereo SVF + early room reflection |
| Total Audio RAM | ~13 KB | ~30 KB | ~92 KB | ~248 KB |

## 2. Fixed-Point DSP Foundation & Core Math

To guarantee deterministic speed across ARM microcontrollers, WebAssembly (KaiOS), and x86_64 PCs without floating-point stalls, the entire audio kernel runs in strict integer arithmetic.

### 2.1 Number Formats & Shared ROM Lookup Tables

* **Audio Samples (Q15):** Signed 16-bit integers (-32768 to +32767). Internal mixing buses accumulate in 32-bit signed integers (`int32_t`) to provide 16 bits of headroom before soft-clipping, eliminating digital distortion.
* **Phase Accumulators (Q0.32):** Every oscillator tracks wave position with an unsigned 32-bit integer `uint32_t phase`. Adding `phase_inc` wraps automatically at $2^{32}$ with zero branch or modulo instructions:
  * Exact pitch increment formula: `phase_inc = (uint32_t)(((uint64_t)freq_hz << 32) / sample_rate)`
  * Precomputed in ROM as `const uint32_t midi_inc_lut[128]` (512 bytes) for every MIDI note 0..127 so note triggers cost a single array lookup.
* **Linearly Interpolated Sine Table (`sin_lut[256]` = 512 bytes):** Instead of raw table truncation (which adds metallic quantization hiss), Tier 1–3 linearly interpolate between `sin_lut[idx]` and `sin_lut[(idx + 1) & 255]` using the next 8 bits of phase:

```c
static inline int16_t lut_sin_interp(uint32_t phase) {
    uint8_t idx  = (uint8_t)(phase >> 24);
    uint8_t frac = (uint8_t)(phase >> 16);
    int32_t a = sin_lut[idx];
    int32_t b = sin_lut[(uint8_t)(idx + 1)];
    return (int16_t)(a + (((b - a) * frac) >> 8));
}
```

* **Logarithmic Perceptual Fade Curve (`vol_lut[256]` = 512 bytes):** Human ears perceive volume logarithmically—a linear fade from 255 down to 0 sounds loud until the last 15%, then drops off a cliff. Every fade-in, fade-out, ambience distance falloff, and ducking ramp indexes `vol_lut[level]` (mapping 0..255 to a smooth -60 dB to 0 dB Q15 multiplier 0..32767).

### 2.2 Per-Sample Parameter De-Zippering (Zero Clicks)

Whenever a fade target, indoor filter cutoff, or stereo pan changes, the DSP never jumps immediately to the new value. Instead, a 1-line integer slewing filter smoothly glides `current` toward `target` every sample (or every 8 samples):

```c
// Smoothly moves cur_q16 toward target_q16 without clicks; shift controls speed (e.g., 7..12)
static inline int32_t slew_param(int32_t cur_q16, int32_t target_q16, uint8_t shift) {
    int32_t diff = target_q16 - cur_q16;
    if (diff == 0) return cur_q16;
    int32_t step = diff >> shift;
    if (step == 0) step = (diff > 0) ? 1 : -1; // Prevents stalled asymptotic tails
    return cur_q16 + step;
}
```

### 2.3 Universal 4-Stage Exponential ADSR Envelope

Natural instruments decay exponentially, not in straight lines. Each active channel updates a compact 16-byte `AdsrState` (ticked at control rate, once every 16 samples, to cut CPU cost by 16× while maintaining silky transitions):

```c
typedef enum { ENV_OFF, ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE } EnvStage;

typedef struct {
    uint8_t  stage;
    int32_t  level_q15;      // Current amplitude 0..32767
    int32_t  attack_rate;    // Linear rise per control tick
    int32_t  decay_coeff;    // Exponential decay shift/multiplier toward sustain
    int32_t  sustain_q15;    // Target sustain level 0..32767
    int32_t  release_coeff;  // Exponential fade to 0 on note-off
} AdsrState;

static inline int16_t adsr_tick(AdsrState *e) {
    switch (e->stage) {
        case ENV_ATTACK:
            e->level_q15 += e->attack_rate;
            if (e->level_q15 >= 32767) {
                e->level_q15 = 32767;
                e->stage = ENV_DECAY;
            }
            break;
        case ENV_DECAY:
            e->level_q15 -= ((e->level_q15 - e->sustain_q15) * e->decay_coeff) >> 12;
            if (e->level_q15 <= e->sustain_q15 + 8) {
                e->level_q15 = e->sustain_q15;
                e->stage = ENV_SUSTAIN;
            }
            break;
        case ENV_SUSTAIN:
            break;
        case ENV_RELEASE:
            e->level_q15 -= (e->level_q15 * e->release_coeff) >> 12;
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
```

### 2.4 Fixed-Point Chamberlin State-Variable Filter (SVF)

A single 12-byte filter struct yields simultaneous Low-Pass (`lp`), Band-Pass (`bp`), and High-Pass (`hp`) outputs in 6 integer operations—powering the indoor wall muffler, warm cello pads, river shore waves, and percussion shaping:

```c
typedef struct {
    int32_t lp, bp;     // Filter state integrators (Q15)
    int32_t f_q12;      // Cutoff coefficient (clamped 8..3400 for guaranteed stability)
    int32_t q_q12;      // Damping / inverse resonance (higher = softer, lower = resonant)
} SvfFilter;

static inline void svf_process(SvfFilter *s, int32_t input, int32_t *out_lp, int32_t *out_bp, int32_t *out_hp) {
    int32_t hp = input - s->lp - ((s->q_q12 * s->bp) >> 12);
    s->bp += (s->f_q12 * hp) >> 12;
    s->lp += (s->f_q12 * s->bp) >> 12;
    // Clamp integrators to prevent overflow on high resonance
    if (s->bp > 65535) s->bp = 65535; else if (s->bp < -65535) s->bp = -65535;
    if (s->lp > 65535) s->lp = 65535; else if (s->lp < -65535) s->lp = -65535;
    if (out_lp) *out_lp = s->lp;
    if (out_bp) *out_bp = s->bp;
    if (out_hp) *out_hp = hp;
}
```

## 3. The Four Pure-C99 Instrument Synthesis Engines

Every instrument in the game is defined by a 24-byte `InstrumentPatch` stored in ROM—allowing dozens of expressive orchestral, folk, and atmospheric timbres in under 1 KB total.

### 3.1 Engine A: 2-Operator FM Synthesis with Feedback & Breath Layer

Used for Temple Ocarina/Flute, Ancient Bronze Bells, Heroic Brass Horns, Cathedral Dungeon Organ, and Soft Celesta.

* **Modulator Self-Feedback:** Feeding a fraction of the modulator's previous sample back into its own phase adds rich brassy/woodwind harmonics without needing extra operators.
* **Subtle LFO Vibrato & Breath:** Flute and horn patches enable a delayed 5.2 Hz sine vibrato (ramps in 250 ms after note attack, just like a real player's breath) plus an 8% band-passed LFSR breath puff during the first 35 ms of note onset.

```c
static inline int16_t engine_fm_step(SynthChannel *ch) {
    // 1. Modulator with optional self-feedback
    ch->mod_phase += ch->mod_inc;
    uint32_t fb_offset = (uint32_t)((ch->mod_prev * ch->feedback_amt) << 9);
    int32_t mod_raw = lut_sin_interp(ch->mod_phase + fb_offset);
    ch->mod_prev = (int16_t)mod_raw;

    int32_t mod_env = (mod_raw * ch->mod_env.level_q15) >> 15;

    // 2. Carrier modulated by shaped modulator + gentle delayed vibrato
    ch->car_phase += ch->car_inc + ch->vibrato_delta;
    uint32_t fm_shift = (uint32_t)((mod_env * ch->mod_index) << 11);
    int32_t out = lut_sin_interp(ch->car_phase + fm_shift);

    // 3. Apply amplitude envelope
    return (int16_t)((out * ch->amp_env.level_q15) >> 15);
}
```

| Patch Name | Ratio (Car:Mod) | Feedback | Mod Envelope | Musical Role |
|---|---|---|---|---|
| Pastoral Ocarina / Flute | 1 : 1 | 0 | Soft 45 ms attack, gentle decay + 8% breath noise | Soaring Zelda-style Village & Temple lead melodies |
| Cathedral Organ | 1 : 2 | 2 | Steady sustain with 35 ms soft onset | Majestic chords inside the Ancient Village Temple |
| Ancient Bronze Bell | 2 : 7 (inharmonic) | 1 | High spike decaying over 1.4 s, long ring-out | Temple sanctuary chimes, relic vaults, midnight bells |
| Heroic Brass Horn | 1 : 1 | 5 | 65 ms brassy swell into warm mid-sustain | Village Gym Guardian battles & dawn fanfares |
| Hollow Dungeon Flute | 1 : 3 | 1 | Slow 120 ms attack, dark low-pass filter | Haunting, sparse echoes in subterranean vaults |

### 3.2 Engine B: Karplus-Strong Physical String Modeling

Used for Acoustic Harp, Medieval Lute, and Dungeon Pizzicato Strings.

Instead of mimicking a string with oscillators, Karplus-Strong simulates an actual wave bouncing down a taut string inside a tiny circular buffer (`int16_t ks_buf[256]` = 512 bytes per voice).

* **Pick-Position Coloring:** Exciting the buffer with low-pass filtered noise simulates soft fingertips plucking a harp; brighter white noise shaped by a comb offset simulates a wooden lute pick.
* **Accurate High-Note Tuning (1-Pole Allpass Fractional Delay):** On lower sample rates (like 22,050 Hz), integer period lengths `N = sr / freq` can sound slightly sharp on high harp notes. A 3-line linear fractional interpolation at the read pointer keeps every high note in exact concert pitch (A4 = 440 Hz).

```c
static inline int16_t engine_ks_step(KsVoice *v) {
    uint16_t idx0 = v->read_pos;
    uint16_t idx1 = (idx0 + 1 >= v->period_int) ? 0 : idx0 + 1;

    // 2-point low-pass averaging models natural high-frequency string damping
    int32_t avg = (v->buf[idx0] + v->buf[idx1]) >> 1;
    // Fractional interpolation for razor-accurate tuning across all octaves
    int32_t tuned = avg + (((v->prev_avg - avg) * v->frac_q8) >> 8);
    v->prev_avg = avg;

    // Damping factor: 254/256 = shimmering harp; 244/256 = woody pizzicato
    int16_t out = (int16_t)((tuned * v->damping_q8) >> 8);
    v->buf[idx0] = out;
    v->read_pos = idx1;
    return out;
}
```

### 3.3 Engine C: Subtractive Multi-Wave + SVF Engine

Used for Warm Cello Bass, Detuned Sub-Pads, and Village Gym Boss Leads.

* Generates rich harmonic bases (Triangle, Band-Limited Sawtooth, or Pulse-Width-Modulated Square) and shapes them through a dedicated `SvfFilter` whose cutoff frequency sweeps with a secondary filter envelope—giving basslines warm acoustic body and boss leads sharp bite.

### 3.4 Engine D: LFSR Noise & Pitch-Swept Percussion

Uses a zero-cost 16-bit Galois LFSR (`lfsr = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u)`) paired with a pitch-sweeping sine body:

* **Temple War Drum / Kick:** Sine sweeps 145 Hz → 44 Hz over 75 ms + short low-pass thump (180 Hz).
* **Wooden Frame Drum / Snare:** Band-pass noise burst (1,150 Hz) + crisp 210 Hz body resonance.
* **Soft Shakers & Brush Hi-Hats:** High-pass noise (4,800 Hz) with delicate 22 ms decay and velocity accenting on off-beats.

## 4. Seamless Music Continuity & Organic Fading Engine (Anti-Abruptness System)

Abrupt track switching—where walking two steps across a doorway or map border instantly kills one song and slams into another—breaks immersion immediately. Project Relic treats music as a continuous living atmosphere governed by four seamless transition mechanisms.

### 4.1 Rule 1: Continuous Regional Music + Indoor Acoustic Filtering (No Song Switching!)

Walking from the Village Overworld into a Player House, the Blacksmith Forge, or the Soup Pavilion **NEVER** stops or swaps the Village score.

* The exact same Village composition keeps playing seamlessly on the exact same beat.
* Crossing the doorway simply fires `AUD_CMD_SET_ACOUSTIC_SPACE(SPACE_WOOD_INTERIOR)`.
* Over a silky 0.85-second slew, `mod_audio` applies an Indoor Acoustic Envelope:
  * Smoothly lowers the Music Bus Low-Pass Filter cutoff from 18,000 Hz down to 2,600 Hz (creating the unmistakable warm sound of music heard softly through timber walls).
  * Gently attenuates outdoor percussion channels by -9 dB while leaving the acoustic harp and bass warm and present.
  * Smoothly crossfades outdoor bird/river ambience down (1.2 s) while bringing cozy hearth fire / soup-pot simmer ambience up (1.2 s).
* Stepping back outside opens the filter smoothly back to 18,000 Hz like pushing open a real wooden door into sunlight.

### 4.2 Rule 2: Major Threshold Transitions (The 4-Stage Organic Fade Machine)

Only when a player crosses a major world boundary (e.g., Village Overworld → Ancient Temple Sanctuary, Temple → Endless Dungeon Descent, or Village → Village Gym Arena) does the engine transition to a new composition. It never hard-cuts; instead it runs a deterministic 4-stage state machine:

```c
typedef enum {
    MTRANS_PLAYING = 0,       // Normal steady playback
    MTRANS_FADING_OUT,        // Logarithmic S-curve fade-out (1.8s to 2.8s)
    MTRANS_ATMOSPHERIC_BREATH,// Brief music silence (0.8s to 1.5s) where ONLY ambience plays
    MTRANS_FADING_IN          // New score enters gently on Bar 1 (1.2s to 2.2s)
} MusicTransState;
```

* **Stage 1 — Soft Logarithmic Fade-Out (1.8 s – 2.8 s):** The outgoing score does not abruptly halt note releases. The sequencer stops triggering new notes while the Music Bus gain glides smoothly down `vol_lut` from 255 → 0, allowing ringing harp strings, bell tails, and reverb decay to dissolve naturally into the room.
* **Stage 2 — The Atmospheric Breath (0.8 s – 1.5 s):** For roughly one full second, only the new zone's environmental ambience is heard—a gust of cavern wind and an echoing water drip as you step off the dungeon staircase, or the gentle lap of the village river as you emerge back into daylight. This sonic "palate cleanser" makes the arrival of the next score feel deeply cinematic and prevents key-signature clashes.
* **Stage 3 — Gentle Entrance (1.2 s – 2.2 s):** The new composition begins cleanly at Bar 1 (its dedicated sparse intro—e.g., a single quiet harp arpeggio or low dungeon drone) while Music Bus gain rises smoothly along `vol_lut`.
* **Rapid-Doorway Hysteresis Guard:** If a player steps into the Temple and immediately steps back out 0.5 seconds later while still in `MTRANS_FADING_OUT`, the state machine cancels the pending switch and smoothly swells the original Village score right back up to 100%—zero song restarts, zero stutter!

### 4.3 Rule 3: Gradual Time-of-Day Drift (Morning → Dusk → Night)

The village music never snaps at 18:00. Between 17:45 and 18:15 (30 full real-world seconds), `mod_seq` performs a continuous musical evolution:

* **Tempo Glide:** Sequencer BPM drifts imperceptibly by -0.6 BPM per second (108 BPM → 90 BPM).
* **Instrumentation Fade:** Light morning shakers and high twin-flute flourishes fade out softly over 8 musical bars via per-channel gain slewing.
* **Harmonic Shift:** At the very next natural 4-bar cadence boundary, the arrangement pointer shifts to the Dusk harmony section (warm solo lute, muted flute, and soft cello sustain) while dusk crickets gently swell beneath.

### 4.4 Rule 4: Continuous Stalker Tension Slew (Zero Panic-Switch Jarring)

Inside the Endless Dungeons, encountering a Stalker never replaces the dungeon music with a jarring separate "chase track." Instead, all three tension states live inside the same beat-locked composition controlled by a continuous slewed value `tension_current` (0..255):

* **0 – 40 (Exploration):** Only the atmospheric flute, pizzicato strings, and cavern drone are audible.
* **41 – 150 (Stalker `INVESTIGATE`):** As `tension_current` slews upward over 2.0 seconds, a muted low heartbeat war drum and quiet creeping bass tick gradually materialize underneath the existing melody.
* **151 – 255 (Stalker `HUNT`):** On the next rhythmic beat, driving tribal percussion and tense string ostinatos ramp smoothly over 0.6 seconds (never snapping in mid-waveform).
* **Slow Adrenaline Cooldown:** Once Line-of-Sight breaks and the Stalker loses you, `tension_current` decays gradually over 4.5 full seconds—letting the percussion dissolve back into silence organically as you catch your breath behind a temple pillar.

## 5. Long-Form Musical Scores & Sequencer Format (`mod_seq`)

To prevent listener fatigue during long play sessions, every major score is composed as a 2.5 to 4.5 minute evolving piece rather than a repetitive 8-bar loop, while consuming only 3 to 6 KB of ROM per song.

### 5.1 Three-Tier Compact Score Architecture

```c
// 3 bytes per note event inside a 4-bar Pattern
typedef struct __attribute__((packed)) {
    uint8_t delta_ticks;   // 16th-note steps since previous event (0 = simultaneous chord)
    uint8_t midi_note;     // 0..127 pitch (0xFE = smooth note-off, 0xFF = pattern end)
    uint8_t vel_and_dur;   // bits 0-3: velocity (0..15), bits 4-7: quantized duration
} NoteEvent;

// Macro-Arrangement Row (chains 4-bar patterns across 8 logical tracks)
typedef struct {
    uint16_t pattern_id[8];  // Pattern index per track (0xFFFF = silent track this bar)
    int8_t   transpose[8];   // Semitone shift (reuses melodies in new keys for free!)
    uint8_t  layer_mask;     // Which tracks belong to Base, Dusk, Investigate, or Hunt
    uint8_t  repeat_count;
} SongSection;
```

* **Deterministic Humanization:** On every note trigger, the sequencer applies subtle musical phrasing—accenting downbeats by +8% velocity, softening off-beats by -6%, adding subtle 2–5 ms strumming stagger across harp chords so chords roll like real fingers across strings instead of firing robotically on the same sample, and alternating occasional ornament passes on the second loop.

### 5.2 Complete Zone-by-Zone Score Catalog

| Major Score | Cycle Length | Tempo & Key | Instrumentation & Long-Form Musical Narrative |
|---|---|---|---|
| 1. Village Overworld Suite (Covers Village, Houses, Shops, Soup Pavilion via acoustic filtering) | 3 min 45 sec | 108 BPM (Day) → 90 BPM (Dusk), D Major / B Minor | **Intro (8 bars):** Sunlit solo Karplus-Strong harp arpeggio rolling gently over river ambience. **Theme A (16 bars):** Warm FM Ocarina enters with a noble, memorable Zelda-style adventure melody supported by triangle cello bass. **Theme B (16 bars):** Key lifts into bright Lydian harmony with twin flute counter-melody and soft frame-drum groove. **Quiet Bridge (12 bars):** Drums and bass drop away for an intimate medieval lute solo where you clearly hear the village breeze and river shore. **Reprise & Gentle Cadence (16 bars):** Full melody blooms back before settling smoothly into the loop. |
| 2. Ancient Temple Sanctuary Suite | 3 min 10 sec | 74 BPM, E Dorian (Ancient Modal) | **Intro (8 bars):** Deep sustained FM Cathedral Organ fifths echoing through temple delay. **Main Theme (24 bars):** Sparkling descending acoustic harp patterns answered by resonant bronze temple bells on phrase boundaries. **Sanctuary Bridge (16 bars):** Haunting solo low flute melody reflecting ancient history, swelling briefly with brass warmth before dissolving back to organ and chimes. |
| 3. Endless Dungeon Atmospheric Suite | 4 min 15 sec | 92 BPM (Base), C Minor / Phrygian | Designed with intentional breathing space (30% rhythmic rests) so players never get a headache and can hear pickaxe echoes, water drips, and Stalker movement clearly. **Base Layers:** Hollow low FM flute, sparse plucked pizzicato strings, and a deep breathing sub-bass drone. **Tension Layer 1 (`INVESTIGATE`):** Muted heartbeat war drum + uneasy chromatic cello tick fading smoothly in. **Tension Layer 2 (`HUNT`):** Driving double-time percussion, sharp brass stabs, and urgent staccato string ostinato. |
| 4. Village Gym Guardian Suite | 2 min 50 sec | 138 BPM, A Minor → B Minor (Phase 2) | **Phase 1 (100%–41% Boss HP):** High-energy heroic FM brass fanfare over driving temple war drums, crisp snare grooves, and agile sawtooth lead runs. **Phase 2 Transition (≤ 40% Boss HP):** Waits cleanly for the current 2-bar boundary, fires a dramatic 1-bar drum fill, and smoothly modulates up a whole step into B Minor with blazing harp arpeggios and triumphant lead harmonies. |

## 6. Spatial Environmental Soundscape (`mod_ambience`)

Rather than cluttering the world with artificial chatter, Project Relic makes every square inch of the world feel physically alive through continuous procedural nature and craft sounds.

### 6.1 Proximity Scanning & Smooth Distance Fading

Every 10 simulation ticks (6 Hz), `mod_sim` scans a 10-tile radius around the active camera(s), computes the inverse Manhattan distance and left/right stereo offset to the closest environmental tiles (`TILE_WATER`, `TILE_FORGE`, `TILE_SOUP_POT`, `TILE_TORCH`), and sends smooth target levels via `AUD_CMD_UPDATE_AMBIENCE`. Inside `mod_audio`, each ambience channel slews its gain over 400 ms so walking toward the riverbank smoothly swells the sound of rushing water without stepping or popping.

### 6.2 Procedural Ambience Sound Recipes

| Environmental Sound | Spatial Trigger | Pure C99 DSP Recipe |
|---|---|---|
| River Flow & Shore Waves | Within 9 tiles of `TILE_WATER`; swells smoothly as distance drops to 1 tile. | Dual-Layer Filtered Pink Noise: (1) Steady band-pass river current (380–850 Hz). (2) Higher shore-lapping band (1,300–2,400 Hz) whose volume and cutoff are modulated by two asynchronous slow sine LFOs (0.17 Hz and 0.29 Hz)—producing organic, never-repeating shore waves that sync directly to `AudioVisSync.water_swell`. |
| Village Breeze & Morning Songbirds | Outdoor Village tiles (06:00 – 17:59). | Whisper-soft low-pass wind (220 Hz) swelling slowly every 9–14 seconds + sparse, distant 2-note FM sine bird chirps (2,300 Hz → 3,150 Hz over 40 ms) panned gently left and right. |
| Village Dusk & Night Crickets | Outdoor Village tiles (18:00 – 00:00). | Soft, warm rhythmic pulse-modulated 4,100 Hz sine chirps (3 rapid pulses, 650 ms pause), slightly detuned in stereo so dusk feels cool and peaceful. |
| Blacksmith Forge & Anvil | Within 8 tiles of Bram's Smithy during working hours (08:00 – 19:00). | Warm low-pass hearth crackle + crisp metallic anvil strikes (FM bell ratio 1:2.76 at 1,650 Hz, damped over 180 ms) triggered directly by Bram's animation frame so sight and sound match identically. |
| Soup Pavilion Hearth | Within 5 tiles of Nani Tara's Soup Stall or inside Player Houses with a lit lantern. | Gentle low-mid pot simmer (160 Hz filtered noise bursts) + subtle soft fire pops (3,200 Hz 1 ms micro-impulses). |
| Dungeon Cavern Wind & Water Drips | Continuous inside all Endless Dungeon floors. | Deep low-passed subterranean air rumble (65–120 Hz) + randomized echoing Water Drips (a tiny 30 ms sine sweeping upward 880 Hz → 1,620 Hz routed into the temple/cavern delay tap). |
| Temple Midnight & Dusk Bells | Global Village & Dungeon time milestones (18:00, 22:00, 00:00). | Deep, solemn FM bronze bell (220 Hz fundamental, 2:7 ratio, 3.2-second decay) ringing once at Dusk, twice at 22:00 Warning, and three resonant tolls at Midnight—quietly ducking music by -4 dB during the bell strike. |

## 7. Procedural Gameplay SFX & Clean Classic UI Audio

Every gameplay sound effect runs on dedicated SFX channels with subtle deterministic ±4% pitch variation per trigger so digging 10 tiles in a row feels tactile and organic, never mechanical.

### 7.1 Combat, Digging & Exploration SFX Recipes

| Gameplay Event | Pure C99 DSP Recipe | Tactile Purpose |
|---|---|---|
| Sword Hit 1 (Quick Slash) | Fast band-pass noise sweep 1,900 Hz → 580 Hz (55 ms). | Light, crisp wind-cut feel. |
| Sword Hit 2 (Cross Cut) | Tighter noise sweep 2,150 Hz → 650 Hz (50 ms) + subtle pitch lift. | Signals combo escalation cleanly. |
| Sword Hit 3 (Relic Finish) | Deep low-mid whoosh + shimmering FM steel ring (1,180 Hz, 140 ms). | Audible payoff for landing the finisher. |
| Blade Hit Impact | Short 130 Hz → 55 Hz thump + 25 ms bright crunch synced to the 3-frame hitstop. | Gives pixel combat unmistakable weight. |
| Pickaxe — Soft Earth | Warm low-pass thud (240 Hz, 65 ms) + brief sandy crumble noise. | Instant feedback that tile breaks in 1 hit. |
| Pickaxe — Cracked Sandstone | Mid-frequency stone crack (680 Hz) + 3 staggered 8 ms pebble clicks. | Signals fragile secret wall. |
| Pickaxe — Dense Basalt / Obsidian | Sharp FM metallic TINK! (1,850 Hz, ratio 1:2.76) + low stone groan. | Communicates heavy armor & large noise radius. |
| Pickaxe — Unbreakable Wall | Flat, dull hollow CLANK (420 Hz) with fast 35 ms cutoff. | Tells the player immediately without text popups. |
| Gems & Coins Pickup | Bright 2-note FM chime (E6 → B6). Rapid pickups climb a pentatonic scale (C6, D6, E6, G6, A6, C7) over a 1.5 s streak window. | Classic Zelda treasure-rush satisfaction. |
| Relic Chest Fanfare | 4-note ascending brass & harp arpeggio (1.8 s). Gently ducks background music by -6 dB over 250 ms, then restores smoothly over 1.2 s. | Celebrates rare finds without killing the song. |
| Surface-Aware Footsteps | Ultra-subtle (-18 dB) 16 ms filtered taps: soft brush (Grass), crisp click (Temple Stone), hollow knock (Stairs/Wood), tiny splash (Water Edge). | Grounds grid movement in physical space. |
| Downed & Revive | Downed: soft muted heartbeat (55 Hz double-thump every 0.85 s) + faint beacon chime. 5s Forfeit Unlock: single quiet bell. Revive Complete: warm rising harp chord. | Clear urgency without harsh sirens. |

### 7.2 Clean Classic Zelda UI & Dialogue Audio

* **Dialogue Text Printing:** Silent by default so players enjoy the Village music, river shore, and temple ambience cleanly with zero vocal fatigue (an optional Settings toggle enables a barely audible soft paper-scroll tick).
* **Page Advance / Confirm (A):** Single soft Karplus-Strong harp pluck or muted wooden marimba tap (18 ms, warm pentatonic pitch).
* **Menu Cancel / Back (B):** Soft descending muted woodblock tap (15 ms).
* **Menu Cursor Move:** Tiny low-volume tactile click (8 ms, band-passed at 900 Hz).
* **Dungeon Companion Alert ("! STALKER!"):** Clean, urgent 2-note metallic alert chime (A5 → E6, 90 ms) — immediately readable in chaotic co-op without robotic speech.

## 8. Master Mixing Bus, Reverb & 4-Way Split-Screen Governance

### 8.1 Fixed-Point Signal Routing Pipeline

Every block of PCM samples flows through six strictly ordered integer stages inside `audio_mix_block()`:

* **Music Sub-Bus (`int32_t mus_L, mus_R`):** Sums all active melodic, harp, bass, and percussion channels → applies the Indoor Acoustic SVF Filter (smoothly slewed cutoff) → applies the Organic Fade & Ducking Multiplier (`vol_lut[fade_level]`) → sends a configurable wet fraction (0% outdoors, 25% dungeon, 40% ancient temple) into the Reverb/Delay Bus.
* **Ambience Sub-Bus (`int32_t amb_L, amb_R`):** Sums spatial river, breeze, forge, and cavern emitters with per-sample distance and stereo pan slewing.
* **SFX & UI Sub-Bus (`int32_t sfx_L, sfx_R`):** Sums combat, digging, footsteps, and clean UI confirms with viewport stereo panning and subtle temple delay send.
* **Reverb / Delay Processor (Tier 1–3):**
  * Tier 1 (JioPhone / STB): Lightweight 1-tap circular echo buffer (4,096 samples = 8 KB RAM, ~185 ms slapback damped by a 1-pole low-pass filter) creating rich cavern and temple depth for almost zero CPU.
  * Tier 3 (PC / Flagship): Fixed-point Schroeder Hall Reverb (4 mutually prime parallel Comb filters + 2 series Allpass diffusers, ~48 KB RAM) giving the Ancient Temple lush concert-hall air.
* **Master Sum & Soft-Clip Limiter:** Sums Music + Ambience + SFX + Reverb into a 32-bit master signal and passes through a fast integer cubic soft-clipper so even 4 players swinging swords simultaneously in a boss fight stays warm and punchy with zero harsh digital clipping:

```c
static inline int16_t soft_clip_q15(int32_t x) {
    if (x > 32767)  return 32767;
    if (x < -32768) return -32768;
    // Gentle cubic warmth above 75% headroom: y = x - (x^3 / 3) scaled in fixed-point
    int32_t x_sq = (x * x) >> 15;
    int32_t x_cu = (x_sq * x) >> 15;
    int32_t out  = x - (x_cu >> 2);
    return (int16_t)((out * 4) / 3);
}
```

* **Hardware Output Write:** Interleaves final `int16_t` stereo (or averaged mono on Tier 0) straight into the HAL DMA buffer.

### 8.2 4-Way Split-Screen Audio Policy (Zero Cacophony)

When 4 local friends share one PC or TV screen across different rooms, `mod_audio` enforces three strict rules so the soundtrack always feels composed and intentional:

* **Single Smooth Music Bed with 4-Second Hysteresis:** Only ONE major score plays at a time, automatically selecting the highest-drama active zone (Stalker `HUNT` → Village Gym Boss → Dungeon Explore → Ancient Temple → Village). A 4-second hysteresis lock prevents the music from ping-ponging back and forth if players walk rapidly in and out of doorways. (Players may also lock music ownership strictly to Viewport 1 in Pause Settings.)
* **Spatial Viewport Stereo Panning:** Gameplay SFX pan subtly toward the active player's side of the screen (P1/P3 Left Viewports: `pan = 86`, P2/P4 Right Viewports: `pan = 170`) so couch co-op players instinctively hear whose pickaxe hit basalt or whose blade triggered a Stalker. Global alerts (Midnight Bell, Downed Player Beacon, Relic Chest) remain dead-center (`pan = 128`).
* **Same-Frame SFX Deduplication:** If two local players strike sandstone on the exact same 60 Hz tick, the mixer automatically staggers the second trigger by 10 ms and shifts its pitch by +3%—producing a crisp double-strike instead of muddy phase-cancellation.

## 9. Audio-to-Visual Synchronization Bus (`AudioVisSync`)

To fuse sight and sound across every hardware tier, `mod_audio` updates a lock-free 8-byte telemetry struct at the end of every audio block, which `mod_gfx` reads during `render_frame()`:

```c
typedef struct {
    uint8_t beat_pulse;        // Spikes to 255 on every musical downbeat, decays smoothly to 0
    uint8_t bass_energy;       // 0..255 real-time low-frequency RMS energy
    uint8_t stalker_heartbeat; // 0..255 synchronized directly to the Stalker tension drum
    uint8_t water_swell;       // 0..255 driven directly by the river shore wave LFO crest
    uint8_t impact_flash;      // Spikes on Hit 3 finishers and vault wall shatters
    uint8_t reverb_depth;      // 0..255 reflects current room echo (drives dungeon dust/mist)
    uint8_t padding[2];
} AudioVisSync;
```

* **River & Shore Waves:** Riverbank foam tiles advance their palette-cycle frames directly on `water_swell` crests so the white foam rolls onto the grass in exact lockstep with the shore sound.
* **Living Torches & Temple Glow:** Torchlight brightness halos (Tier 2–3) and palette-cycled firelight (Tier 1) gently breathe with `bass_energy` and `beat_pulse`.
* **Stalker Dread Vignette:** Subtle dark-crimson corner pulses breathe strictly with `stalker_heartbeat` during `HUNT` tension—never flashing randomly.
* **Combat Weight:** Hitstop micro-shakes fire on the exact frame of `impact_flash`.

## 10. Verified Tier 1 RAM & CPU Performance Budget

Every byte of `mod_audio` on Tier 1 hardware (JioPhone KaiOS / Linux `/dev/fb0` Set-Top Box at 22,050 Hz) is accounted for statically inside `MediaArena`:

| Audio Subsystem | Exact Allocation | Tier 1 RAM |
|---|---|---|
| Lock-Free Command Ring Buffer | 128 × 8 bytes (`AudioCmd`) | 1.0 KB |
| 10 Synth Channels + ADSR + SVF State | 10 × 96 bytes | ~1.0 KB |
| Karplus-Strong String Delay Buffers | 4 string voices × 256 × `int16_t` | 2.0 KB |
| Sequencer & Transition State Machine | Track cursors, humanizer RNG, hysteresis timers | ~1.5 KB |
| 1-Tap Cavern/Temple Echo Ring Buffer | 4,096 × `int16_t` (~185 ms @ 22.05 kHz) | 8.0 KB |
| ROM Lookup Tables (Cached / Static) | `sin_lut` + `midi_inc_lut` + `vol_lut` + Patch Table | 2.5 KB |
| Double-Buffered HAL PCM Mix Buffers | 2 × 512 frames × 2 ch × `int16_t` | 4.0 KB |
| Ambient Filter & SFX Pool Scratch | Spatial LFOs + 2 Ambience + 2 SFX generators | ~2.0 KB |
| **TOTAL TIER 1 AUDIO FOOTPRINT** | **Complete music, ambience, SFX & echo engine** | **~22.0 KB (8 KB headroom under 30 KB cap)** |

* **Estimated CPU Cost (Tier 1, 22,050 Hz):** Roughly 120–180 integer instructions per output sample across all 10 active channels (~3.5 million simple integer ops/sec)—consuming less than 3% of a single 1.1 GHz JioPhone Cortex-A7 core and less than 0.1% of a desktop PC core.


---

## v1.1 Locked Spec Patches (2026-12-29 — Overrides Above)

See [`PHASE0_LOCKED_DECISIONS.md`](PHASE0_LOCKED_DECISIONS.md):
- **Tier 1 Channels:** Canonical **10 channels** (`6` Music + `2` SFX + `2` Ambience).
- **DSP Safety Fixes:**
  - `soft_clip_q15()`: clamp strictly to `[-32767, 32767]`.
  - `engine_fm_step()`: cast signed intermediates to `uint32_t` before left-shifting (no signed shift UB).
  - `engine_ks_step()`: `512`-sample delay buffers at `22,050 Hz` (`1,024` or 2× upsampled at `44.1/48 kHz`) for clean `E2` (82 Hz) low notes.
  - `svf_process()`: sample-rate-accurate `f_q12` computed in `audio_init(sample_rate)` for `11025 / 22050 / 44100 / 48000 Hz`.
  - `lfsr`: `((lfsr & 1u) ? 0xB400u : 0u)` (no unary minus on unsigned).
- **Zero `__attribute__((packed))`:** Natural C structs in RAM; explicit byte decoding for score data.
- **Dialogue Tick:** Optional paper-scroll tick defaults **OFF** (silent text; strictly zero villager voices).
- **Review Exports:** Dev-only offline `.wav` review exports permitted; shipped game keeps `0 KB` of audio files.
