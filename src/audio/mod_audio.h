#ifndef RELIC_MOD_AUDIO_H
#define RELIC_MOD_AUDIO_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "../core/engine_types.h"

/* =========================================================================
 * Procedural C99 Audio & Continuity Engine (mod_audio)
 * Zero heap allocations, zero floats, zero mutable globals, zero OS headers.
 * Canonical Tier 1: 10 channels (6 Music + 2 SFX + 2 Ambience), 4 KS voices,
 *                   4,096-sample 1-tap cavern/temple echo buffer.
 * ========================================================================= */

/* Required bytes inside MediaArena for AudioState (comfortably inside 32 KB) */
size_t audio_state_size(void);

/* Initialize audio engine in caller-provided static arena memory.
 * sample_rate: 11025, 22050, 44100, or 48000 Hz (any reasonable rate supported).
 * channels: 1 (mono) or 2 (stereo interleaved). */
bool audio_init(void *audio_mem, size_t mem_size, uint32_t sample_rate, uint8_t channels);

/* Lock-free Single-Producer Single-Consumer enqueue (called from 60 Hz sim thread).
 * Drops cleanly if full; never blocks. */
void audio_push_cmd(EngineContext *ctx, AudioCmd cmd);

/* Lock-free SPSC dequeue and command execution (called from audio thread/loop). */
void audio_process_commands(void *audio_mem, EngineContext *ctx);

/* Render interleaved Q15 PCM block (mono or stereo) and update AudioVisSync telemetry. */
void audio_render_block(void *audio_mem, int16_t *pcm_out, uint32_t sample_frames,
                        AudioVisSync *out_av_sync);

/* Fixed-point cubic soft-clipper strictly clamped to [-32767, 32767] (exported for tests). */
int16_t audio_soft_clip_q15(int32_t x);

#endif /* RELIC_MOD_AUDIO_H */
