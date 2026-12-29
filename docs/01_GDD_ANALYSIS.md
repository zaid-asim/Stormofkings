# Analysis & Spec Reconciliation: `docs/01_GDD.md` vs `AGENTS.md`

Created: 2026-12-29  
Priority Rule (from `AGENTS.md` §1.1): **`docs/05_AI_RULES_AND_GUARDRAILS.md` (`AGENTS.md`) ALWAYS overrides conflicting details in `docs/01_GDD.md`.**

## 1. Cross-Spec Conflicts / Deltas to Enforce During Implementation

| Area | `docs/01_GDD.md` (v1.0) | `AGENTS.md` / `05_AI_RULES_AND_GUARDRAILS.md` (Authoritative) | Resolution |
|---|---|---|---|
| **Sub-tile progress scale** | `move_progress` `0..15` (4-bit) in `NpcRuntime` & `NetPlayerPacket` | `step_progress` `255` down to `0` (`step_speed`: 21 walk, 43 dash, 16 stairs) in 8.8 Logical World Units (256 units/tile) | Simulate internally with `255..0`; pack `step_progress >> 4` into the 4-bit wire field of `NetPlayerPacket`. |
| **Y-sort key** | `(elevation_z * 1024) + pixel_y` | `((uint32_t)elevation_z << 16) \| (uint16_t)(world_y & 0xFFFF)` | Use `AGENTS.md` 32-bit key with logical `world_y` (resolution-independent across Tier 0–3). |
| **Pixel constants in core** | Mentions `16×16` grid, `2-pixel` shake, `320×240` | Core MUST speak exclusively in Logical Tile Units (256 units/tile) and `anim_phase` (`0..255`) | Keep pixel sizes (`320×240`, `16×16`, shake pixels) strictly inside `src/gfx/` and `src/hal/`; core emits logical offsets. |
| **Struct packing / serialization** | Uses `__attribute__((packed))` on `NetPlayerPacket` | Strict ISO C99 (`-pedantic`) and explicit Little-Endian byte packers (`write_u16_le`, `read_u32_le`) inside TLV chunks + CRC32 | Do NOT use `__attribute__((packed))` or raw `fwrite`/pointer casts; serialize byte-by-byte into fixed `uint8_t` buffers. |
| **Floating-point prose formulas** | Gym HP: `Base_HP * (1.0 + 0.45 * (Party_Size - 1))`; Clock: `0.666 s` | Zero `float`/`double`/`math.h` in `src/core/` or `src/audio/` | Use integer formulas: `(base_hp * (100 + 45 * (party_size - 1))) / 100` and exact `40` ticks/minute at 60 Hz. |
| **Entity struct size ceiling** | States 20 named villagers = `1,280 B` (`20 × 64 B`); example `NpcRuntime` is ~12 B | `TileCell` strictly `4 B`; unified `Actor` strictly `≤ 48 B` | Keep `Actor ≤ 48 B`; store extra NPC metadata (schedule pointer, flags) in ROM or separate compact tables inside the `SessionArena` ceiling. |
| **RAM ceiling** | Lists `~308 KB` total (`150 KB` FB + `28 KB` rooms + `64 KB` cache + `2 KB` pal + `16 KB` entities + `32 KB` audio + `16 KB` net) | Tier 1 `≤ 350 KB` (Perm `32 KB` + Session `54 KB` + Media `248 KB` + Scratch `16 KB`); Headless server `≤ 128 KB` | Reconcile exact arena placements in `docs/02_ENGINE_SPEC.md` (`150 KB` FB + `64 KB` cache + `2 KB` pal + `32 KB` audio = `248 KB` fits `MediaArena` exactly!). |
| **Audio dynamic layering** | Says "unmutes the percussion and tension bass channels on the very next musical beat" | Strict Zero-Click Law (`slew_param()` + `vol_lut[256]`, zero instant register jumps, indoor SVF LPF sweep, 4-stage zone fade) | Keep layers phase-locked and slew their gains smoothly via `vol_lut[256]`—never hard-unmute. |
| **Speech bubbles / dialogue** | Companions "shout `! STALKER!`" bubble; villagers talk | Zero villager talking/speech blips or flapping mouths; quiet ambience + 18 ms confirm on A | Render `! STALKER!` visually only (plus optional non-vocal alert chime in synth spec, never per-letter voice blips). |
| **Double-buffered saves** | Mentions single checksummed `save.bin` (~3 KB) | Double-buffered A/B slots (`save_a.bin` / `save_b.bin`) + atomic write + CRC32 + `generation_id` | Implement A/B slot rotation in `src/persist/` while keeping payload ~3 KB for sync code upload/download. |
| **Stalker line-of-sight & torch radius** | Dungeon torch/sightlines described generally | `7` tiles base visibility, `9` tiles with Sera; strictly enforced on wide PC monitors too | Enforce exact logical tile radius cap across all rendering tiers. |
| **Hitbox timing** | Table lists frame counts (`2/4/6`, `2/4/7`, `4/6/10` = 12/13/20 ticks) | Phase-locked `anim_phase` (`48..144`), 12/13/20 tick combo totals | Map combo ticks cleanly onto normalized `anim_phase` (`0..255`). |

*Note:* `150 KB + 64 KB + 2 KB + 32 KB = 248 KB` — notice how `docs/01_GDD.md`'s media footprint matches `AGENTS.md`'s exact `248 KB` `MediaArena` cap!

## 2. Key Technical Insights & Risks in `docs/01_GDD.md`

- **Single-tick destination reservation:** Stepping from `(5,5)` to `(6,5)` must reserve `(6,5)` on tick 0 so two actors (players, companions, Stalkers, or generic villagers) never collide on arrival.
- **Destructible tile tiers & noise radius:** Soft Ruin Earth (4), Cracked Sandstone (7), Dense Basalt (10), Obsidian Vault (12) feed directly into the Stalker Manhattan + wall-attenuation noise system and the shared `2,304 B` BFS flow field (`flow_dirty = 1` on dig).
- **4-Way Split-Screen zero extra pixel cost:** `4 × (160×120) = 76,800` pixels/frame equals `1 × (320×240)`, provided every draw call clips strictly to `vp->clip_x0..clip_y1`.
- **Single music bed in split-screen:** `01_GDD.md` allows 4 simultaneous rooms (Village, Temple, Dungeon, Gym); `AGENTS.md` enforces one highest-drama music bed with 4-second hysteresis lock + quadrant stereo SFX panning.
- **Generic Villagers (Owner Addendum 2026-12-29):**
  - Keep generic villagers **strictly ambient / non-recruitable** unless explicitly promoted later, so the 6 recruitable companions and 20 named villagers retain their distinct mechanical identity.
  - Drive all generic villager movement deterministically from `world_minute` + compact ROM route archetypes (zero network traffic, zero A*, zero `malloc`).
  - Use the exact same modular 4bpp body + hair/hat + 32-byte palette-swap system as named villagers so adding e.g. 12–32 ambient townsfolk costs minimal ROM and fits inside the existing entity RAM ceiling (`Actor ≤ 48 B`, `SessionArena ≤ 54 KB`).
  - Watch corridor congestion in the `64×64` Village: keep generic villagers off doorways, narrow stairs, and shop counters, and decide whether they yield/allow pass-through or strictly occupy sidewalk tiles.
- **Missing specs still needed before core implementation:** `docs/02_ENGINE_SPEC.md`, `docs/03_SYNTH_SPEC.md`, and `docs/04_ART_AND_ANIM.md`.
