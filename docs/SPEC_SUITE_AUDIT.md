# Complete 5-Document Spec Suite Audit (`01_GDD` – `05_AI_RULES_AND_GUARDRAILS`)

Created: 2026-12-29  
Scope: All five Phase 0 specifications are now committed in `docs/` (with `AGENTS.md` mirrored byte-for-byte to `docs/05_AI_RULES_AND_GUARDRAILS.md`).  
Priority Rule: **`AGENTS.md` (`05_AI_RULES_AND_GUARDRAILS.md`) always overrides conflicting details in lower docs.**

---

## 1. Critical Memory & Budget Bugs Caught (Fix Before Writing `src/core/`)

| # | Spec Location | Actual Byte Math | Violation / Impact | Recommended Fix |
|---|---|---|---|---|
| 1 | `02_ENGINE_SPEC.md` §5.2 `RoomInstance` | `tiles[64*64]` (`16,384 B`) + `flow_dist[48*48]` (`2,304 B`) + header (`~8 B`) ≈ **`18,696 B` per room** | `4` rooms = **`74.8 KB`**, blowing **`SessionArena = 54 KB`** (and `01_GDD.md`'s `~28 KB` estimate). | Split pool: `1` Village buffer (`64×64` = `16 KB`, no `flow_dist` needed) + `3` Dungeon/Interior buffers (`48×48` = `9,216 B` + `flow_dist` `2,304 B` = `11.5 KB` each) → `16 + 34.5 = 50.5 KB` — wait: still leaves only `3.5 KB` for `SessionWorldState`, 20 NPCs, generic villagers, 16 players, and net buffers! Even tighter: dynamically bind `TileCell` storage from a **room-typed slot pool** (or `48×48` = `9 KB` tiles + shared `2.3 KB` flow fields computed only for dungeon rooms), or compress/delta-store non-dungeon static rooms (Village/Temple/Gym only need static ROM base + tiny mutable delta list, zero `16 KB` RAM copy!). |
| 2 | `02_ENGINE_SPEC.md` §4 & `AGENTS.md` §2.3 Headless Server (`≤ 128 KB`) | `16` full `RoomInstance`s × `18.7 KB` = **`299 KB`** | Blows **`128 KB` headless server RAM ceiling** by >2.3×! | Store `ROM` base map read-only + compact per-room dug-tile bitset/delta array (`48×48 / 8 = 288 B` + HP nibbles for cracked tiles ≈ `1.5 KB` per dungeon instance!) and compute `flow_dist` in `FrameScratchArena` on demand. |
| 3 | `03_SYNTH_SPEC.md` §10 Tier 1 Audio RAM | `1.0 + 1.0 + 2.0 + 1.5 + 8.0 + 2.5 + 4.0 + 2.0 = 22.0 KB` | Fits cleanly under both `02_ENGINE_SPEC.md`/`01_GDD.md` (`32 KB`) and `03_SYNTH_SPEC.md` (`30 KB`). Note `2.5 KB` ROM LUTs live in ROM/`PermanentArena`, leaving `~19.5 KB` in `MediaArena`. | Reconcile `MediaArena` exact byte map in `src/core/engine_types.h` with `_Static_assert` / C99 compile-time array size checks. |
| 4 | `02_ENGINE_SPEC.md` §5.2 `Actor` struct | Exact aligned fields: `2+1+1+1+1+2+2+2+2+1+1+1+(1 pad)+2+1+1+2+2+1+1+1+1+2` = **`32 B`** | **PASSES** `≤ 48 B` ceiling with **16 bytes headroom** for tap-to-turn timer, combo queue, aggro/owner ID, and damage flash! | Enforce with C99 compile-time size assertion (`typedef char actor_size_check[(sizeof(Actor) <= 48) ? 1 : -1];`). |
| 5 | `02_ENGINE_SPEC.md` §5.2 `TileCell` struct | `2 + 1 + 1` = **`4 B`** | **PASSES** `== 4 B` strictly. | Enforce with C99 compile-time size assertion (`sizeof(TileCell) == 4`). |
| 6 | `03_SYNTH_SPEC.md` §9 `AudioVisSync` | `6 × u8 + 2 pad` = **`8 B`** | Clean, exact. | Lock-free atomic/single-writer snapshot from audio thread to renderer. |

---

## 2. Exact C99 / UBSan / `-Wconversion` / `-pedantic` Bugs in Spec Code Snippets

Fix all of these when writing the actual `.c` modules:

1. **`engine_step_frame()` (`02_ENGINE_SPEC.md` §5.1):**
   - If `MAX_CATCHUP_TICKS` hits (e.g., `dt_us = 100000`), `accumulator_us` remains `33336` → `(33336 * 255) / 16666 = 509`, which **wraps `uint8_t alpha`**! Fix: clamp `alpha` to `255U` (or clamp residual `accumulator_us` to `SIM_TICK_US - 1`).
2. **`room_rebuild_flow_field()` (`02_ENGINE_SPEC.md` §9.1):**
   - **Out-of-bounds risk:** `flow_dist` is `48×48` (`2,304 B`), while `tiles` is `64×64` (`4,096 B`). Calling it on a `64×64` room overflows `flow_dist` and `scratch_queue`! Add bounds guard `room->width * room->height <= 2304U` and `goal_x/goal_y` bounds checks, plus `tail < 2304U`.
   - **Missing elevation/stairs handling:** Does not check `elevation_z` connectivity between neighboring tiles.
   - **Strict `-Wconversion` fixes:** `uint8_t next_dist = (uint8_t)(room->flow_dist[curr] + 1U);`, explicit `(int16_t)` / `(uint16_t)` casts on `%`, `/`, and `dx`/`dy`.
   - **Goal-tile check:** Ensure starting tile is within bounds before indexing `room->flow_dist[start_idx]`.
3. **`soft_clip_q15()` (`03_SYNTH_SPEC.md` §8.1):**
   - **`int16_t` overflow bug at `x = 32767`!** `x_sq = (32767*32767)>>15 = 32766`, `x_cu = (32766*32767)>>15 = 32765`, `out = 32767 - 8191 = 24576`, `(24576 * 4) / 3 = 32768`, which **overflows `int16_t` to `-32768` (loud pop/click!)**. Fix: clamp result to `[-32768, 32767]` and avoid implementation-defined right-shifts on negative signed integers.
4. **`engine_fm_step()` (`03_SYNTH_SPEC.md` §3.1):**
   - **Signed left-shift Undefined Behavior (UBSan fail!):** `(ch->mod_prev * ch->feedback_amt) << 9` and `(mod_env * ch->mod_index) << 11` shift potentially negative `int32_t` values left — UB in ISO C99! Cast operands to `uint32_t` before shifting.
5. **`engine_ks_step()` (`03_SYNTH_SPEC.md` §3.2) & `lfsr` (`03_SYNTH_SPEC.md` §3.4):**
   - Cast `idx1` cleanly for `-Wconversion`; replace `-(lfsr & 1u)` with `(lfsr & 1u) ? 0xB400u : 0u` for strict portability.
   - Check `v->period_int > 0` before indexing.
6. **`__attribute__((packed))` structs (`01_GDD.md`, `03_SYNTH_SPEC.md`, `04_ART_AND_ANIM.md`):**
   - Appears on `NetPlayerPacket`, `NoteEvent`, `RpakHeader`, and `RpakEntry`. Per `AGENTS.md` §2.1, **NEVER use compiler extensions or raw struct casts** in wire/disk code; use explicit Little-Endian byte readers/writers (`read_u16_le`, `read_u32_le`, `write_u16_le`, `write_u32_le`).
7. **Pixel-vs-Logical-Unit leak check (`04_ART_AND_ANIM.md` §6.3):**
   - Keep `±2` pixel micro-shake strictly inside `src/gfx/`; `src/core/` emits only logical shake intensity/ticks.

---

## 3. Cross-Doc Spec Mismatches Reconciled

| Item | Conflict Across Docs | Canonical Resolution (`AGENTS.md` Wins) |
|---|---|---|
| **`.rpak` `RpakEntry` size** | `02_ENGINE_SPEC.md` §7.1 says **16 bytes**; `04_ART_AND_ANIM.md` §8.2 defines a **24-byte** `RpakEntry` (with `frame_table_off` + `unpacked_frame_sz`). | Adopt **`04_ART_AND_ANIM.md`'s 24-byte layout** (required for per-frame RLE4/LZ4 streaming without unpacking whole sheets!). Update byte parser accordingly. |
| **`.rpak` `RpakHeader` size** | Both say **32 bytes**. | Verified: `4+2+1+1+2+2+4+4+4+4+4 = 32 B`. Matches! |
| **Y-sort formula** | `01_GDD.md`: `(elevation_z * 1024) + pixel_y`; `02`, `04`, `05`: `((uint32_t)elevation_z << 16) \| (uint16_t)(world_y & 0xFFFF)`. | Use `((uint32_t)elevation_z << 16) \| (uint16_t)(world_y & 0xFFFF)` with logical `world_y`. |
| **Sub-tile `step_progress`** | `01_GDD.md`: `0..15` (`move_progress`); `02`, `05`: `255..0` (`step_progress`). | Simulate as `255..0` internally; pack `step_progress >> 4` into 4-bit `NetPlayerPacket` wire field. |
| **Audio channel density on Tier 1** | `01_GDD.md` & `02_ENGINE_SPEC.md`: **8 channels** @ 22,050 Hz; `03_SYNTH_SPEC.md` v2.0: **10 channels** (6 Music + 2 SFX + 2 Amb) @ 22,050 Hz. | Adopt **`03_SYNTH_SPEC.md` v2.0** (10 channels, `~22 KB` total — fits inside the `30/32 KB` budget). |
| **Dialogue / Alert bubbles** | `01_GDD.md`: `! STALKER!` shout; `03_SYNTH_SPEC.md` v2.0: **silent text**, optional 2-note chime (`A5 → E6`, 90 ms) for Stalker alert, 18 ms confirm on A. | Zero talking/voice blips; visual `! STALKER!` bubble + 90 ms non-vocal metallic chime. |
| **Save format** | `01_GDD.md`: single `save.bin`; `02_ENGINE_SPEC.md` & `AGENTS.md`: double-buffered `save_a.bin` / `save_b.bin` with `generation_id` + CRC32 + TLV chunks. | Use **double-buffered A/B slots + TLV + Little-Endian + CRC32**. |
| **Generic Villagers addendum** | `01_GDD.md` Owner Addendum requires **generic villagers** alongside the 20 named villagers; `02`/`03`/`04` only mention the 20 named villagers. | Reuse `04_ART_AND_ANIM.md` §5.1 modular 4-layer sprite stack + 32-byte palette swaps + deterministic `world_minute` schedules inside `SessionArena`. **Need owner input on:** (a) target generic villager count/cap, (b) collision behavior (yield/pass-through vs solid), and (c) whether they are strictly ambient (non-recruitable). |
| **Sword combo active phase** | `01_GDD` / `04_ART`: `12 / 13 / 20` ticks; `02` / `05`: `anim_phase` `48..144`. | Note: for Hit 1 (`2/4/6 = 12 ticks`), frames `2..5` ≈ `anim_phase 42..127`; Hit 2 (`2/4/7 = 13 ticks`) ≈ `39..118`; Hit 3 (`4/6/10 = 20 ticks`) ≈ `51..128`. Exact phase bounds (`48..144`) in `mod_sim` are canonical per `AGENTS.md`. |
| **Tier 1 `rpak` compression** | `02_ENGINE_SPEC.md`: RLE or LZ4; `04_ART_AND_ANIM.md`: RLE4 (Tier 0/1) & LZ4 (Tier 2/3). | RLE4 for Tier 0/1, LZ4 for Tier 2/3. |
