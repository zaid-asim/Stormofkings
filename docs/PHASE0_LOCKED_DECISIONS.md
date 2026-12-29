# Phase 0 Locked Decisions & Spec Patches (v1.1 — Authoritative)

Locked: 2026-12-29  
Official Title: **`Zaid Asim`** (STRICT ZERO-SLOGAN RULE: use ONLY `Zaid Asim` on title screen, window title, repo launcher, and headers — never subtitles, taglines, or greetings like "Welcome to the Village" or "The Legend of Zaid Asim").

---

## 1. Branding & Character Customization

- **Official Title (Q1):** `Zaid Asim`
- **Character Customization (New Lock):**
  - Available on New Profile creation AND anytime at Player House Mirror or Lina's Tailor Shop.
  - Stored in **8 compact bytes** inside `PlayerProfile` (`PROF`/`GEAR` TLV chunks) + 12-byte ASCII name:
    1. `body_archetype` (`0..1`: Standard / Agile-Tall)
    2. `skin_tone` (`0..5`: swaps Palette Indices 2–4)
    3. `hair_style` (`0..11`: modular overlay above base body)
    4. `hair_color` (`0..7`: recolors hair overlay palette)
    5. `tunic_palette` (`0..15`: swaps Palette Indices 5–8)
    6. `boots_accent` (`0..7`: swaps Palette Indices 9–11)
    7. `cloak_style` (`0..5`: modular back/shoulder overlay)
    8. `reserved_flags` (`0`: future unlock flags)
  - Rendered dynamically via palette swaps and modular overlays on Tier 0–3 — zero duplicate sprite sheets.

## 2. Scope, Day/Night Cycle & Persistence

- **Target v1.0 Scope (Q2):** Full Scope (Village, Ancient Temple, Village Gym with 5 Guardians, Endless Hand-Crafted Dungeons 4+ floors, 20 Named + 12 Ambient Villagers, enterable named villager homes, House Customization, Character Customization, Soup Pavilion, full Procedural C99 Audio, Crossplay Networking). Delivered iteratively via `builds/v1/`, `builds/v2/`, ...
- **Day/Night & Sleep (Q34):**
  - Total day = **10 real-world minutes** (36,000 ticks @ 60 Hz; `1 in-game min ≈ 33.33 ticks` → use exact integer accumulator `3` in-game min per `100` ticks = exact `1800 / 3 * 100` → `36,000` ticks for `1080` in-game minutes `06:00 → 00:00`!).
  - Wait — exact phase timings requested by owner:
    - Morning + Afternoon (`06:00–17:59`, 720 min) = **7.5 real min** (`27,000` ticks → `37.5` ticks/min, i.e., `2` min per `75` ticks).
    - Dusk (`18:00–21:59`, 240 min) = **1.5 real min** (`5,400` ticks → `22.5` ticks/min, i.e., `2` min per `45` ticks).
    - Night (`22:00–00:00`, 120 min) = **1.0 real min** (`3,600` ticks → exact `30` ticks/min).
    - Total = `27,000 + 5,400 + 3,600 = 36,000` ticks = **exact 10.0 real minutes**! Zero floats!
  - **No Day-Skip Sleeping:** Lying in bed anytime heals HP, grants bed buff, and triggers save — never skips the day.
  - **Zero-Penalty Midnight:** Reaching `00:00` inside a dungeon wakes you safely in your village bed at `06:00` Dawn with **100% of loot intact**. Unbanked loot drops ONLY on Downed + 5-second Forfeit.
- **Mid-Dungeon Persistence (Q33):** Dug walls & opened chests persist during the same in-game day across exit/re-entry and save/resume. Midnight resets/refills all dungeons cleanly.

## 3. Controls, Combat, Darkness, Mobs, Economy & Gym

- **Dungeon Dash (Q4):** Double-tap same D-Pad direction (tap-release-tap within `12` ticks / `200 ms`) → 1-tile Dash (`6` ticks/tile, `24`-tick cooldown). `A = Sword`, `B = Pickaxe`, `Start = Pause/Map`.
- **Sword Hit 3 (Q5):** Tier 1–2 (`Bronze` / `Iron`) = 2-tile forward thrust (`1.8×` DMG). Tier 3–4 (`Temple Knight` / `Sun-Forged Relic`) = `3×3` spin (`1.8×` DMG; Tier 4 adds 2-tile shockwave at full Hearts).
- **Diagonal Keyboard Input (Q6):** Last-pressed axis wins.
- **Co-op Collision (Q7) & Friendly Fire (Q8):** Players pass through each other in 1-tile tunnels; friendly fire OFF.
- **Post-Hit I-Frames (Q9):** `75` ticks (`1.25 s`) i-frames + sprite blink + 1-tile knockback onto valid walkable tile.
- **Gym Dodge Roll:** `B` in Gym = 1-tile roll (`6` ticks duration, `8` ticks i-frames, `30`-tick cooldown).
- **Torch Fog-of-War (Q10):** Unexplored = pitch black. Explored outside logical radius (`7` tiles base, `9` tiles with Sera) = dimmed static architecture ONLY; live Stalkers/mobs hidden.
- **Minor Dungeon Mobs (Q11):**
  - Temple Slime: `4 HP`, `1 Heart`, `20 ticks/tile`, slow wander + hop, `5–10` Gems.
  - Ruin Scarab: `3 HP`, `1 Heart`, `14 ticks/tile`, fast tunnel skitter + brief flee, `8–15` Gems.
  - Cave Bat: `2 HP`, `1 Heart`, `12 ticks/tile`, 3-tile swoop ignoring `z=0` floor gaps, `5–12` Gems.
  - Bone Guard: `8 HP`, `2 Hearts`, `16 ticks/tile`, patrols vaults, blocks frontal Hit 1 unless flanked/staggered, `20–35` Gems / Heart Shard chance.
- **Economy & Endless Scaling:**
  - Upgrades: `150 / 450 / 1,200` Gems (Tiers 2 / 3 / 4). Soups: `25–50` Gems. Furniture/Outfits: `40–300` Gems.
  - Floor `F >= 4`: deterministic remix by `(day_number, F)`, Mob HP `+1` per `3` floors (cap `2×`), `3` Stalkers, Gem value `+15%` per floor (cap `+150%`), higher Basalt/Obsidian density.
- **Village Gym (Q12):** All 5 Guardians (`Stone Warden`, `Twin Sand Serpents`, `Clockwork Automaton`, `Hollow Sentinel`, `Obsidian Champion`).

## 4. Villagers, Homes, Art, Maps & Dialogue

- **Ambient Villagers (Q13–Q17):** Fixed deterministic ROM roster of `12` (`8` active on Tier 0 Watch, `12` on Tier 1–3). Short 1-line silent flavor text on `A`. Soft pass-through/yield collision. Placed in outdoor Village, Soup Stall, Temple steps, and Gym crowd.
- **Homes (Q18):** Named villagers' homes are enterable (compact interiors). In solo mode, other 3 cottage plots hold decorative cottages / empty plots.
- **Dialogue UI (Q26):** **NO portraits.** Pure Pokémon GBA-style full-width bottom text box, crisp silent reveal, zero talking blips. Optional paper-scroll tick defaults OFF.
- **Tier 1 Art (Q23–Q24):** Path C — deterministic Python/C99 pixel-art generator scripts producing genuine `16×16`/`16×24` 4bpp sprites matching final `.rpak` anchors, ≤16 hue-shifted colors, modular layers (Body, Hair/Hat, Cloak, Tool, Smear), swappable with hand-authored Aseprite PNGs later. Lock Tier 1 completely before Tier 2/3.
- **Maps (Q25):** JSON (ASCII-grid + metadata) compiled at build time into `const` ROM C arrays.
- **Font (Q27):** English ASCII `5×7` bitmap font (`640 B` ROM).

## 5. Mandatory Architecture, RAM, C99 & DSP Fixes

- **`RoomInstance` RAM Fix (Q19):** Read-only `const` ROM base maps + compact mutable deltas in `SessionArena` (`dug_open` `288 B` + `chest_opened` `32 B` + `damaged_tiles[32]` `128 B` < `1.5 KB/room`). Tier 1 `≤ 350 KB`; 16-room headless server `≤ 128 KB`.
- **Bridges (Q20):** Compact ROM `BridgeSpan` overlay list per room for `z=0` under `z=1`.
- **Flow Fields (Q21):** Removed from `RoomInstance`; computed sequentially in `FrameScratchArena` (up to `64×64 = 4,096 B`) per unique goal, honoring `elevation_z` and stair directions.
- **Entity Pools & Tile Defs:** Stalkers, mobs, bosses, loot piles, caltrops, tall props live in fixed `SessionArena` pools tagged with `room_id`. Static tile properties live in `const TileMaterialDef tile_defs[256]` in ROM.
- **Exact Step Math (Q22):** `STEP_MAX = 240`: Walk `20` (`12t`), Dash `40` (`6t`), Stairs/Patrol `15` (`16t`), Hunt `24` (`10t`), Investigate `19` (`13t`).
- **Hitbox Phase:** Locked strictly to `anim_phase 48..144` inside `mod_sim`.
- **DSP & C99 Fixes:**
  - `soft_clip_q15()`: clamped strictly to `[-32767, 32767]`.
  - `engine_fm_step()`: cast signed intermediates to `uint32_t` before left-shift.
  - `engine_ks_step()` (Q29): `512`-sample delay buffers at `22,050 Hz` (`1,024` or 2× upsampled at `44.1/48 kHz`) for clean `E2` (82 Hz) low notes.
  - `svf_process()`: sample-rate-accurate `f_q12` computed in `audio_init(sample_rate)`.
  - `lfsr`: `((lfsr & 1u) ? 0xB400u : 0u)`.
  - `engine_step_frame()`: clamp `accumulator_us` to `SIM_TICK_US - 1` when `MAX_CATCHUP_TICKS` hits.
  - Zero `__attribute__((packed))`; natural structs in RAM + explicit Little-Endian packers on wire/disk.
- **Canonical Formats:** `RpakEntry = 24 B`; Tier 1 Audio = `10` channels (`6` Music + `2` SFX + `2` Amb); local A/B saves `save_a.bin`/`save_b.bin` with CRC32; Sync Code `K7M2-9P4X` + 6-digit PIN + salted KDF + rate-limit + TTL + SHA-256.
- **Multiplayer Cleanup:** Shared Floor `N` per Day `D` (`EXPIRING` rule); companion reassigns or returns to Village on disconnect/forfeit; dropped loot clears when zero living players remain in instance; host disconnect ends session and immediately saves every guest's `PlayerProfile`.
- **Preview Pipeline:** Versioned `builds/vN/` HTML5/WASM builds + root `index.html` + `.nojekyll`.
- **Platform Order:** Headless tests + WASM GitHub Pages → PC SDL2 → Linux STB → JioPhone KaiOS → Android → Smartwatch.
- **Log Rotation:** `logs/sessions/session_NNN.md` + `logs/INDEX.md`.
