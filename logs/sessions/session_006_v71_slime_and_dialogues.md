# Session 006 — `builds/v7/` v7.1 Rebuild: Menacing 12-Frame Native Dungeon Slime, 282 Zelda Dialogues & `v8` Architecture Blueprint

Previous sessions: [`session_005_v6_release.md`](session_005_v6_release.md), [`session_004_v5_visual_rescue.md`](session_004_v5_visual_rescue.md)

## Summary of Changes
1. **Menacing 12-Frame Native Dungeon Slime (`tools/remake_slime_v7.py`, `assets_src/tier1_16px/mob_slime.{idx,png}`, Bank 60 `PAL_V6_MOB_SLIME`, `docs/media/slime_remake_8x.png`):**
   - Completely replaced the PNG-transcoded cute smiling `Slime1` with pure hand-plotted `16×16` explicit indexed pixel matrices (zero external PNGs, zero happy face, zero mouth!).
   - Deep moss-emerald / cavern-jade translucent dome, `#1A1423` indigo outline, top-left specular crescent, dark interior bubbles, razor-sharp slitted amber-gold predator eyes.
   - `12/12` unique frames (idle breathe `f0..f3`, hop arc `f4..f7`, lunge attack `f8..f11`), locked `(8, 14)` foot anchor.
   - Visually inspected `docs/media/slime_remake_8x.png` (`8×` nearest-neighbor zoom).
2. **282 Rich Classic Zelda Villager Dialogues (`src/core/npc_data.c`, `tests/test_runner.c`):**
   - Expanded all 32 villagers (`6` services × `10` + `14` townsfolk × `9` + `12` ambient × `8` = **282 unique printable-ASCII lines**, `20,137 B` strings, `0 B` mutable RAM / `0 B` BSS).
   - Zero party/recruit references, classic Zelda names (`Martha`, `Aldric`, `Rowan`, `Corin`, `Elara`, etc.).
   - Updated `test_dialogue_cycling` buffer/loop cap in `tests/test_runner.c` from `4 → 16`.
3. **`v8` Architecture Blueprint (Read-Only Research Verified):**
   - `MAX_ACTIVE_ROOMS`: `4U → 6U` (`ROOM_ID_HOME = 4`, `ROOM_ID_COMMUNITY = 5`) adds only `+1,488 B` (`+1.45 KB`), leaving `~43,808 B` (`42.78 KB`) free inside `SessionArena`.
   - `AFLAG_HIDDEN` fits free bit `6` of `Actor.actor_flags` (`0` extra bytes in `Actor`).
   - Stray `TILE_MIRROR` tiles to remove in `village.json`: `(25,42)`, `(39,42)`, `(19,52)`, `(27,52)`, `(39,52)` (keep `(10,25)` at Lina's Tailor).
   - Recommended doors: `ROOM_ID_HOME` → `(23,19)`, `ROOM_ID_COMMUNITY` → `(49,40)`.
4. **Repack, Full Verification & `builds/v7/` WASM Rebuild (Includes `90e446e` Auto-Regen & Names):**
   - `builds/v7/assets_tier1.rpak`: **`122,012 B` (`119.15 KB`)**, `88` assets, `2,807` frame refs → `1,089` unique blobs (`1,718` deduped, `14.9%` RLE4 ratio).
   - `make audit`: **PASS** (zero forbidden symbols).
   - `make test` & `make san` (ASan/UBSan): **ALL UNIT TESTS PASSED**.
   - `make previews BUILD_VER=v7` & `make wasm BUILD_VER=v7`: **PASS (`512 KB` total)**.

## Verbatim User Prompts (Session 006)
- **Turn 7:**
````text
So, check out everything what happened. Analyze everything.
````
- **Turn 8:**
````text
Also for slime and other things, don't just use PNG. I have noticed that we are using PNGs etc. I want you to clearly see that PNGs and then recreate them in the engine so it costs very less and we don't pack images in it. Also the slime should not have that happy face. Completely remake the slime the dungeons in the dungeons. Remake the slime with full animations and focus on visual and animations.
````
- **Turn 9:**
````text
Also continue with the plan seven completely. Use sub agents for doing this and also keep in mind everything.
````
