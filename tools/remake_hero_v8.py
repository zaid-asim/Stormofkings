#!/usr/bin/env python3
"""
Remake Hero (v8) — Badass ancient-world adventurer with expressive eyes,
deep storm-navy / royal cobalt coat & scarf, forged bronze pauldron,
and ultra-alive 16-frame idle + 16-frame walk animations.

Strict rules:
- Zero external PNGs. All 96 frames for body_std and 96 frames for body_tall
  are hand-authored explicit 16x24 indexed pixel matrices.
- NO Link green! PAL_HERO_DEFAULT (bank 5) is remade to storm-navy / royal
  cobalt, burnished chestnut leather, forged bronze/steel, warm gold trim,
  and deep hue-shifted indigo outline (#1A1423, never pure #000000).
- Locked foot anchor at (8, 22) across all poses.
- Hair overlay registration (matches src/gfx/render_sw_4bpp.c):
  * body_std: head outline top y=5, eyes y=9..10; idle sub_f 4..5 lift +1 px
    (matches renderer eff_hay += 1 on sub_f 4, 5).
  * body_tall: head shifted UP exactly 2 px (matches renderer eff_hay += 2)
    with taller athletic torso/coat and legs, grounded at y=22.
- Outputs:
    assets_src/tier1_16px/body_std.idx        (IDX4, 16x24, 96 frames)
    assets_src/tier1_16px/body_std.png        (1536x24 RGBA strip)
    assets_src/tier1_16px/body_tall.idx       (IDX4, 16x24, 96 frames)
    assets_src/tier1_16px/body_tall.png       (1536x24 RGBA strip)
    assets_src/palettes/master_palettes.json  (updates ONLY bank 5)
    docs/media/v8_hero_anim_6x.png            (6x annotated preview sheet)
"""

import json
import struct
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
STD_IDX = ROOT / "assets_src" / "tier1_16px" / "body_std.idx"
STD_PNG = ROOT / "assets_src" / "tier1_16px" / "body_std.png"
TALL_IDX = ROOT / "assets_src" / "tier1_16px" / "body_tall.idx"
TALL_PNG = ROOT / "assets_src" / "tier1_16px" / "body_tall.png"
PAL_JSON = ROOT / "assets_src" / "palettes" / "master_palettes.json"
PREVIEW_OUT = ROOT / "docs" / "media" / "v8_hero_anim_6x.png"

W = 16
H = 24
FRAMES_PER_DIR = 32
TOTAL_FRAMES = 96
ANCHOR_X = 8
ANCHOR_Y = 22
PAL_BANK_ID = 5

# PAL_HERO_DEFAULT (Bank 5): Storm-Navy / Royal Cobalt Adventurer
PALETTE_RGBA = [
    (0x00, 0x00, 0x00, 0x00),  # 0 '.' Transparent (0x0000)
    (0x1A, 0x14, 0x23, 0xFF),  # 1 'O' Deep hue-shifted indigo outline
    (0xB5, 0x72, 0x52, 0xFF),  # 2 'k' Skin cool shadow
    (0xDE, 0x9C, 0x76, 0xFF),  # 3 's' Skin warm midtone
    (0xF7, 0xC8, 0xA4, 0xFF),  # 4 'h' Skin warm highlight
    (0x14, 0x22, 0x42, 0xFF),  # 5 'n' Deep storm-navy (coat/scarf shadow)
    (0x1E, 0x3A, 0x6E, 0xFF),  # 6 'd' Royal slate-indigo (coat folds)
    (0x2D, 0x5C, 0xA8, 0xFF),  # 7 'c' Royal cobalt (coat/scarf midtone)
    (0x5B, 0x8F, 0xE0, 0xFF),  # 8 'b' Bright storm-blue (scarf/coat highlight)
    (0x47, 0x28, 0x1B, 0xFF),  # 9 'r' Dark chestnut leather (boots/belt shadow)
    (0x7A, 0x47, 0x2C, 0xFF),  # 10 'l' Burnished chestnut leather (boots/belt)
    (0xB3, 0x72, 0x45, 0xFF),  # 11 't' Warm tan leather highlight
    (0x63, 0x6B, 0x7E, 0xFF),  # 12 'p' Forged steel/bronze shadow (pauldron)
    (0xA8, 0x9E, 0x8A, 0xFF),  # 13 'm' Forged bronze/steel highlight (trim)
    (0xF2, 0xBA, 0x49, 0xFF),  # 14 'g' Warm gold clasp / belt buckle
    (0xFF, 0xFA, 0xF0, 0xFF),  # 15 'w' Crisp white eye catchlight / glint
]

CHAR_MAP = {
    ".": 0,
    "O": 1,
    "k": 2,
    "s": 3,
    "h": 4,
    "n": 5,
    "d": 6,
    "c": 7,
    "b": 8,
    "r": 9,
    "l": 10,
    "t": 11,
    "p": 12,
    "m": 13,
    "g": 14,
    "w": 15,
}


def parse_grid(rows):
    assert len(rows) == H, f"Expected {H} rows, got {len(rows)}"
    out = []
    for y, r in enumerate(rows):
        assert len(r) == W, f"Row {y} expected width {W}, got {len(r)}: {r!r}"
        out.append([CHAR_MAP[ch] for ch in r])
    return out


def grid_to_bytes(grid):
    return bytes(px for row in grid for px in row)


def clone_grid(grid):
    return [row[:] for row in grid]


def shift_rows(grid, y_start, y_end, dy, fill_row=None):
    """Shift rows [y_start..y_end] vertically by dy (negative=up, positive=down)."""
    res = clone_grid(grid)
    for y in range(y_start, y_end + 1):
        res[y] = [0] * W if fill_row is None else fill_row[:]
    for y in range(y_start, y_end + 1):
        ny = y + dy
        if 0 <= ny < H:
            res[ny] = grid[y][:]
    return res


def overlay_at(base, src, y_start, y_end, dy=0):
    """Copy non-transparent pixels from src[y_start..y_end] onto base shifted by dy."""
    res = clone_grid(base)
    for y in range(y_start, y_end + 1):
        ny = y + dy
        if 0 <= ny < H:
            for x in range(W):
                if src[y][x] != 0:
                    res[ny][x] = src[y][x]
    return res


def set_px(grid, x, y, ch):
    if 0 <= x < W and 0 <= y < H:
        grid[y][x] = CHAR_MAP[ch] if isinstance(ch, str) else ch


# ==============================================================================
# BASE HAND-PLOTTED 16x24 HERO MATRICES (body_std)
# Palette legend:
#   . trans  O outline(#1A1423)
#   k/s/h    skin shadow/mid/hi
#   n/d/c/b  storm-navy / royal cobalt coat & scarf
#   r/l/t    burnished chestnut leather (boots/belt/strap)
#   p/m      forged steel/bronze pauldron & trim
#   g        warm gold clasp/buckle
#   w        crisp white eye catchlight / glint
# ==============================================================================

S_IDLE_BASE = parse_grid([
    "................",  # 0
    "................",  # 1
    "................",  # 2
    "................",  # 3
    "................",  # 4
    ".....OOOOOO.....",  # 5  clean crown for hair_0..11
    "....OhhhhhhO....",  # 6  top-lit forehead
    "...OhsssssshO...",  # 7  temples
    "...OssssssssO...",  # 8  clean brow band
    "...OswOsswOsO...",  # 9  large 2x2 expressive eyes w/ catchlight
    "...OsOOssOOsO...",  # 10 eye iris bottom
    "...OkksssskkO...",  # 11 jawline shadow
    "....OObccbOO....",  # 12 snug scarf collar
    "..OOObcgcbOOmmO.",  # 13 scarf + gold clasp, swept shoulder + bronze pauldron
    ".ObcOdcbbcdOmpO.",  # 14 lit coat edge + pauldron rim
    ".OdcOnlcbcdOppO.",  # 15 diagonal leather strap + cobalt highlight
    ".OsOrrlgglrrOsO.",  # 16 hands + cinched belt + gold buckle
    ".OkOdnccccndOkO.",  # 17 coat waist
    "..OOnccOOccnOO..",  # 18 flared split coat tails
    "..OndcO..OcdnO..",  # 19 tails split over boots
    "...OrlO..OlrO...",  # 20 boot top
    "...OtlO..OltO...",  # 21 warm tan toe highlight
    "...OOOO..OOOO...",  # 22 grounded sole outline (anchor 8,22)
    "................",  # 23
])

# --- NORTH (Facing Away) BASE IDLE ---
N_IDLE_BASE = parse_grid([
    "................",  # 0
    "................",  # 1
    "................",  # 2
    "................",  # 3
    "................",  # 4
    ".....OOOOOO.....",  # 5  head crown
    "....OccccccO....",  # 6  back of head cap base (covered by hair_0..11)
    "...OccddddccO...",  # 7
    "...OcdddddcdO...",  # 8
    "...OdnnnnnndO...",  # 9
    "...OdnnnnnndO...",  # 10
    "...OOksssskOO...",  # 11 nape of neck
    "....OObccbOO....",  # 12 back scarf collar
    ".OmmOObccbOOO...",  # 13 bronze pauldron on viewer LEFT (flipped from South)
    ".OpmOdcbbcdOcbO.",  # 14 flowing back scarf drape
    ".OppOdcbbcnOcdO.",  # 15 trailing scarf tail resting on back
    ".OsOrrllgllrOsO.",  # 16 belt + back clasp + hands
    ".OkOdncbbcdnOkO.",  # 17 scarf tip draped to waist
    "..OOnccOOccnOO..",  # 18 flared split coat tails
    "..OndcO..OcdnO..",  # 19
    "...OrlO..OlrO...",  # 20
    "...OtlO..OltO...",  # 21
    "...OOOO..OOOO...",  # 22
    "................",  # 23
])

# --- EAST (Facing Right Profile) BASE IDLE ---
E_IDLE_BASE = parse_grid([
    "................",  # 0
    "................",  # 1
    "................",  # 2
    "................",  # 3
    "................",  # 4
    ".....OOOOOO.....",  # 5  head crown
    "....OhhhhhhO....",  # 6  lit top head
    "....OsssssshO...",  # 7  profile brow
    "....OsssssssO...",  # 8  brow
    "....OsssswOsO...",  # 9  large expressive 2x2 eye w/ catchlight facing East
    "....OssssOOsO...",  # 10 eye iris bottom + nose edge
    "....OkkssssO....",  # 11 clean jawline
    "...OOObccbbO....",  # 12 scarf collar tucked under chin
    "..ObcOcbcgcbO...",  # 13 scarf tail waving left + gold clasp right
    "..OdcOpmbccO....",  # 14 forged bronze pauldron + cobalt chest
    "...OOOppldcO....",  # 15 strap & arm
    "....OrrlglO.....",  # 16 side belt + gold buckle
    "....OdnsscnO....",  # 17 side hand + coat
    "...OndcbccnO....",  # 18 coat flare
    "...OndcOcdnO....",  # 19 coat bottom
    "....OrlO.OlrO...",  # 20 boots
    "....OtlO.OltO...",  # 21
    "....OOOO.OOOO...",  # 22 grounded sole
    "................",  # 23
])


# ==============================================================================
# IDLE ANIMATION BUILDER (16 alive frames per direction!)
# Features:
#   - sub_f 4, 5: Peak inhale lifts head & upper torso +1 px (synced to renderer!)
#   - sub_f 2, 3: Inhale chest expand + shoulder readiness
#   - sub_f 6, 7: Exhale begin + scarf lag (+1 px) + gold buckle glint!
#   - sub_f 10:   Half-lid eye blink (S & E)
#   - sub_f 11:   Closed eye blink (S & E)
#   - sub_f 13,14:Gentle settle & scarf sway
# ==============================================================================

def make_idle_frame(base, direction, f):
    g = clone_grid(base)

    # 1. Breathing vertical lift on upper body (head + collar + torso)
    # CRITICAL: sub_f 4 and 5 lift head by +1 px to match render_sw_4bpp.c eff_hay += 1!
    if f in (4, 5):
        # Keep boots/hem anchored (rows 19..22 stay planted!)
        upper = shift_rows(base, 4, 18, -1)
        for y in range(4, 18):
            g[y] = upper[y][:]
        # Keep waist/belt connection clean at row 18
        if direction == "S":
            g[18] = [CHAR_MAP[c] for c in "..OOnccOOccnOO.."]
            g[17] = [CHAR_MAP[c] for c in "..OdnccccndO.O.."] if False else upper[17][:]
        elif direction == "N":
            g[18] = [CHAR_MAP[c] for c in "..OOnccOOccnOO.."]
        else:
            g[18] = [CHAR_MAP[c] for c in "...OndcbccnO...."]

    # 2. Chest expansion & warm light shift during inhale (sub_f 2,3,4,5,6)
    if f in (2, 3, 4, 5, 6):
        dy = -1 if f in (4, 5) else 0
        if direction == "S":
            set_px(g, 7, 14 + dy, "b")
            set_px(g, 8, 14 + dy, "b")
            set_px(g, 7, 15 + dy, "b")
            if f in (3, 4, 5):
                # Subtle pauldron specular catch (strictly inside outline!)
                set_px(g, 12, 13 + dy, "m")
                set_px(g, 13, 13 + dy, "w")
                set_px(g, 12, 14 + dy, "m")
        elif direction == "N":
            set_px(g, 6, 14 + dy, "b")
            set_px(g, 7, 14 + dy, "b")
            set_px(g, 8, 14 + dy, "b")
        else:
            set_px(g, 9, 14 + dy, "b")
            set_px(g, 10, 14 + dy, "b")
            if f in (3, 4, 5):
                set_px(g, 7, 14 + dy, "m")

    # 3. Secondary motion: scarf / coat-tail lag (1-2 frames behind torso!)
    if direction == "E":
        # Trailing scarf tip on viewer left (x=2,3, y=13..14)
        if f in (5, 6, 7):
            # Lags UP by 1 px after peak inhale!
            set_px(g, 2, 12, "b")
            set_px(g, 3, 12, "c")
            set_px(g, 1, 13, "O")
            set_px(g, 2, 13, "O")
            set_px(g, 2, 14, ".")
        elif f in (12, 13, 14):
            # Drifts DOWN gently on exhale
            set_px(g, 2, 13, ".")
            set_px(g, 1, 14, "O")
            set_px(g, 2, 14, "b")
            set_px(g, 3, 14, "c")
            set_px(g, 2, 15, "O")
    elif direction == "N":
        # Flowing back scarf tail drifts subtly side to side
        if f in (6, 7, 8):
            set_px(g, 7, 16, "b")
            set_px(g, 8, 16, "c")
            set_px(g, 8, 17, "b")
        elif f in (13, 14):
            set_px(g, 6, 16, "b")
            set_px(g, 7, 16, "c")
            set_px(g, 6, 17, "b")
    elif direction == "S":
        # Subtle breeze ripple in coat tails on exhale
        if f in (6, 7, 8):
            set_px(g, 4, 19, "b")
            set_px(g, 11, 19, "c")
        elif f in (13, 14):
            set_px(g, 4, 19, "d")
            set_px(g, 11, 19, "b")

    # 4. Gold belt-buckle glint (crisp specular sparkle on sub_f 6, 7!)
    if f in (6, 7):
        if direction == "S":
            set_px(g, 7 if f == 6 else 8, 16, "w")
            if f == 7:
                set_px(g, 7, 13, "w")
        elif direction == "E":
            set_px(g, 8, 16, "w")
            if f == 7:
                set_px(g, 10, 13, "w")
        elif direction == "N":
            set_px(g, 8, 16, "w")

    # 5. Subtle exhale weight settle (sub_f 13, 14)
    if f in (13, 14):
        if direction == "S":
            set_px(g, 5, 17, "n")
            set_px(g, 10, 17, "n")
        elif direction == "E":
            set_px(g, 6, 17, "n")

    # 6. Expressive eye blink (sub_f 10 = half-lid, 11 = closed!)
    if f == 10:
        if direction == "S":
            set_px(g, 5, 9, "s")
            set_px(g, 6, 9, "k")
            set_px(g, 9, 9, "s")
            set_px(g, 10, 9, "k")
        elif direction == "E":
            set_px(g, 9, 9, "s")
            set_px(g, 10, 9, "k")
    elif f == 11:
        if direction == "S":
            set_px(g, 5, 9, "s")
            set_px(g, 6, 9, "s")
            set_px(g, 9, 9, "s")
            set_px(g, 10, 9, "s")
            set_px(g, 5, 10, "O")
            set_px(g, 6, 10, "O")
            set_px(g, 9, 10, "O")
            set_px(g, 10, 10, "O")
        elif direction == "E":
            set_px(g, 9, 9, "s")
            set_px(g, 10, 9, "s")
            set_px(g, 9, 10, "O")
            set_px(g, 10, 10, "O")

    return g


# ==============================================================================
# WALK ANIMATION BUILDER (16 silky frames = 8 distinct poses x 2 ticks)
# ==============================================================================

def make_walk_frame(base, direction, wf):
    pose = wf // 2  # 0..7
    g = clone_grid(base)

    # Vertical bounce per stride pose:
    # contact=0, down=+1 (lower), passing=0, up=-1 (higher)
    bob_table = [0, 1, 0, -1, 0, 1, 0, -1]
    dy = bob_table[pose]

    if dy != 0:
        upper = shift_rows(base, 4, 18, dy)
        for y in range(4, 19):
            g[y] = upper[y][:]

    # Clear lower legs area (rows 19..22) and hand-plot crisp dynamic strides
    for y in range(19, 23):
        g[y] = [0] * W

    if direction == "S":
        if pose == 0:  # Left contact
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OrlO..OlrO..."]
            g[21] = [CHAR_MAP[c] for c in "...OtlO..OrO...."]
            g[22] = [CHAR_MAP[c] for c in "...OOOO..OOO...."]
            set_px(g, 2, 16, "k")
            set_px(g, 13, 16, "s")
            set_px(g, 13, 17, "h")
        elif pose == 1:  # Down squash (symmetric!)
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "..OlrO....OlrO.."]
            g[21] = [CHAR_MAP[c] for c in "..OtlO....OtlO.."]
            g[22] = [CHAR_MAP[c] for c in "..OOOO....OOOO.."]
        elif pose == 2:  # Passing Left
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OrlO..OlrO..."]
            g[21] = [CHAR_MAP[c] for c in "...OtlO...OO...."]
            g[22] = [CHAR_MAP[c] for c in "...OOOO........."]
        elif pose == 3:  # Up / Lift Left
            g[18] = [CHAR_MAP[c] for c in "..OOnccOOccnOO.."]
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OrlO..OtlO..."]
            g[21] = [CHAR_MAP[c] for c in "...OtlO..OOOO..."]
            g[22] = [CHAR_MAP[c] for c in "...OOOO........."]
            set_px(g, 2, 15, "s")
            set_px(g, 13, 15, "k")
        elif pose == 4:  # Right contact (mirror of pose 0)
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OrlO..OlrO..."]
            g[21] = [CHAR_MAP[c] for c in "....OrO..OltO..."]
            g[22] = [CHAR_MAP[c] for c in "....OOO..OOOO..."]
            set_px(g, 2, 16, "s")
            set_px(g, 2, 17, "h")
            set_px(g, 13, 16, "k")
        elif pose == 5:  # Down squash R (symmetric!)
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "..OlrO....OlrO.."]
            g[21] = [CHAR_MAP[c] for c in "..OtlO....OtlO.."]
            g[22] = [CHAR_MAP[c] for c in "..OOOO....OOOO.."]
        elif pose == 6:  # Passing Right
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OrlO..OlrO..."]
            g[21] = [CHAR_MAP[c] for c in "....OO...OltO..."]
            g[22] = [CHAR_MAP[c] for c in ".........OOOO..."]
        else:  # pose 7: Up / Lift Right
            g[18] = [CHAR_MAP[c] for c in "..OOnccOOccnOO.."]
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OtlO..OlrO..."]
            g[21] = [CHAR_MAP[c] for c in "...OOOO..OltO..."]
            g[22] = [CHAR_MAP[c] for c in ".........OOOO..."]
            set_px(g, 2, 15, "k")
            set_px(g, 13, 15, "s")

        if pose in (1, 5):
            set_px(g, 3, 19, "b")
            set_px(g, 12, 19, "b")
        elif pose in (3, 7):
            set_px(g, 4, 19, "c")
            set_px(g, 11, 19, "c")

    elif direction == "N":
        if pose == 0:
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OrlO..OlrO..."]
            g[21] = [CHAR_MAP[c] for c in "...OlrO..OrrO..."]
            g[22] = [CHAR_MAP[c] for c in "...OOOO..OOOO..."]
            set_px(g, 8, 16, "b")
            set_px(g, 8, 17, "b")
        elif pose == 1:  # Down squash (clean waist!)
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "..OlrO....OlrO.."]
            g[21] = [CHAR_MAP[c] for c in "..OrrO....OrrO.."]
            g[22] = [CHAR_MAP[c] for c in "..OOOO....OOOO.."]
            set_px(g, 9, 17, "b")
            set_px(g, 9, 18, "c")
        elif pose == 2:
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OrlO..OlrO..."]
            g[21] = [CHAR_MAP[c] for c in "...OlrO...OO...."]
            g[22] = [CHAR_MAP[c] for c in "...OOOO........."]
        elif pose == 3:
            g[18] = [CHAR_MAP[c] for c in "..OOnccOOccnOO.."]
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OrlO..OrrO..."]
            g[21] = [CHAR_MAP[c] for c in "...OlrO..OOOO..."]
            g[22] = [CHAR_MAP[c] for c in "...OOOO........."]
            set_px(g, 7, 15, "b")
        elif pose == 4:
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OrlO..OlrO..."]
            g[21] = [CHAR_MAP[c] for c in "...OrrO..OrlO..."]
            g[22] = [CHAR_MAP[c] for c in "...OOOO..OOOO..."]
            set_px(g, 6, 16, "b")
            set_px(g, 6, 17, "b")
        elif pose == 5:  # Down squash R (clean waist!)
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "..OlrO....OlrO.."]
            g[21] = [CHAR_MAP[c] for c in "..OrrO....OrrO.."]
            g[22] = [CHAR_MAP[c] for c in "..OOOO....OOOO.."]
            set_px(g, 6, 17, "b")
            set_px(g, 6, 18, "c")
        elif pose == 6:
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OrlO..OlrO..."]
            g[21] = [CHAR_MAP[c] for c in "....OO...OlrO..."]
            g[22] = [CHAR_MAP[c] for c in ".........OOOO..."]
        else:
            g[18] = [CHAR_MAP[c] for c in "..OOnccOOccnOO.."]
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OrrO..OlrO..."]
            g[21] = [CHAR_MAP[c] for c in "...OOOO..OlrO..."]
            g[22] = [CHAR_MAP[c] for c in ".........OOOO..."]
            set_px(g, 7, 15, "b")

    else:  # EAST profile: super expressive side stride + cleanly connected billowing scarf!
        if pose == 0:  # Wide stride contact
            g[19] = [CHAR_MAP[c] for c in "..OndcO.OcdnO..."]
            g[20] = [CHAR_MAP[c] for c in "..OrlO...OlrO..."]
            g[21] = [CHAR_MAP[c] for c in ".OlrO.....OtlO.."]
            g[22] = [CHAR_MAP[c] for c in ".OOOO.....OOOO.."]
            set_px(g, 11, 16, "s")
            set_px(g, 12, 16, "h")
            set_px(g, 1, 13, "b")
            set_px(g, 2, 13, "c")
            set_px(g, 0, 13, "O")
        elif pose == 1:  # Down squash
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OlrO..OlrO..."]
            g[21] = [CHAR_MAP[c] for c in "...OtlO..OtlO..."]
            g[22] = [CHAR_MAP[c] for c in "...OOOO..OOOO..."]
            # Connected trailing scarf whipping UP (+1 relative to body!)
            set_px(g, 1, 13, "b")
            set_px(g, 2, 13, "b")
            set_px(g, 3, 13, "c")
            set_px(g, 0, 13, "O")
        elif pose == 2:  # Passing
            g[19] = [CHAR_MAP[c] for c in "...OndcOcdnO...."]
            g[20] = [CHAR_MAP[c] for c in "....OrlOlrO....."]
            g[21] = [CHAR_MAP[c] for c in "....OtlOOtO....."]
            g[22] = [CHAR_MAP[c] for c in "....OOOOOO......"]
            set_px(g, 1, 13, "b")
            set_px(g, 0, 13, "O")
        elif pose == 3:  # Up / Lift push-off
            g[18] = [CHAR_MAP[c] for c in "..OndcbccnO....."]
            g[19] = [CHAR_MAP[c] for c in "..OndcO.OcdnO..."]
            g[20] = [CHAR_MAP[c] for c in "...OlrO..OtlO..."]
            g[21] = [CHAR_MAP[c] for c in "...OtlO..OOOO..."]
            g[22] = [CHAR_MAP[c] for c in "...OOOO........."]
            # Trailing scarf billowing down-back attached cleanly
            set_px(g, 1, 13, "b")
            set_px(g, 2, 13, "c")
            set_px(g, 0, 13, "O")
        elif pose == 4:  # Opposite contact
            g[19] = [CHAR_MAP[c] for c in "..OndcO.OcdnO..."]
            g[20] = [CHAR_MAP[c] for c in "..OlrO...OrlO..."]
            g[21] = [CHAR_MAP[c] for c in ".OrrO.....OtlO.."]
            g[22] = [CHAR_MAP[c] for c in ".OOOO.....OOOO.."]
            set_px(g, 5, 16, "k")
            set_px(g, 1, 13, "b")
            set_px(g, 2, 13, "b")
            set_px(g, 0, 13, "O")
        elif pose == 5:  # Down squash
            g[19] = [CHAR_MAP[c] for c in "..OndcO..OcdnO.."]
            g[20] = [CHAR_MAP[c] for c in "...OlrO..OlrO..."]
            g[21] = [CHAR_MAP[c] for c in "...OtlO..OtlO..."]
            g[22] = [CHAR_MAP[c] for c in "...OOOO..OOOO..."]
            set_px(g, 1, 13, "b")
            set_px(g, 2, 13, "b")
            set_px(g, 3, 13, "c")
            set_px(g, 0, 13, "O")
        elif pose == 6:  # Passing
            g[19] = [CHAR_MAP[c] for c in "...OndcOcdnO...."]
            g[20] = [CHAR_MAP[c] for c in "....OrlOlrO....."]
            g[21] = [CHAR_MAP[c] for c in "....OtlOOtO....."]
            g[22] = [CHAR_MAP[c] for c in "....OOOOOO......"]
            set_px(g, 1, 13, "c")
            set_px(g, 0, 13, "O")
        else:  # Up / Lift push-off
            g[18] = [CHAR_MAP[c] for c in "..OndcbccnO....."]
            g[19] = [CHAR_MAP[c] for c in "..OndcO.OcdnO..."]
            g[20] = [CHAR_MAP[c] for c in "...OlrO..OtlO..."]
            g[21] = [CHAR_MAP[c] for c in "...OtlO..OOOO..."]
            g[22] = [CHAR_MAP[c] for c in "...OOOO........."]
            set_px(g, 1, 13, "b")
            set_px(g, 2, 13, "c")
            set_px(g, 0, 13, "O")

    return g


# ==============================================================================
# BODY_TALL CONVERTER
# Matches src/gfx/render_sw_4bpp.c line 1482: eff_hay += 2!
# Shifts head & upper torso UP by exactly 2 px, lengthens coat skirt by 1 px
# and legs by 1 px so the tall archetype looks sleek, heroic, and agile!
# ==============================================================================

def make_tall_frame(std_frame):
    t = [[0] * W for _ in range(H)]
    # Rows 5..16 (head, scarf, shoulders, belt) shift UP 2 px -> rows 3..14
    for y in range(5, 17):
        t[y - 2] = std_frame[y][:]
    # Rows 17..18 (coat waist) -> stretched into 15, 16, 17
    t[15] = std_frame[17][:]
    t[16] = std_frame[17][:]
    t[17] = std_frame[18][:]
    # Rows 19..22 (coat flare & boots) -> stretched subtly with row 19 repeated at 18
    t[18] = std_frame[19][:]
    t[19] = std_frame[19][:]
    t[20] = std_frame[20][:]
    t[21] = std_frame[21][:]
    t[22] = std_frame[22][:]
    return t


# ==============================================================================
# SERIALIZATION & PREVIEW
# ==============================================================================

def write_idx4(path, frames):
    assert len(frames) == TOTAL_FRAMES
    header = b"IDX4" + struct.pack("<HHBB", W, H, TOTAL_FRAMES, 0)
    payload = b"".join(grid_to_bytes(f) for f in frames)
    path.write_bytes(header + payload)


def write_strip_png(path, frames):
    img = Image.new("RGBA", (W * len(frames), H), (0, 0, 0, 0))
    px = img.load()
    for fi, grid in enumerate(frames):
        ox = fi * W
        for y in range(H):
            for x in range(W):
                px[ox + x, y] = PALETTE_RGBA[grid[y][x]]
    img.save(path)


def rgba_to_rgb565_str(r, g, b):
    val = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
    return f"0x{val:04X}"


def update_master_palettes():
    data = json.loads(PAL_JSON.read_text(encoding="utf-8"))
    found = False
    for bank in data["banks"]:
        if bank["id"] == PAL_BANK_ID:
            bank["hex"] = [f"#{r:02X}{g:02X}{b:02X}" for (r, g, b, _) in PALETTE_RGBA]
            bank["rgb565"] = [
                "0x0000" if i == 0 else rgba_to_rgb565_str(r, g, b)
                for i, (r, g, b, _) in enumerate(PALETTE_RGBA)
            ]
            found = True
            break
    assert found, f"Bank id {PAL_BANK_ID} not found in {PAL_JSON}"
    PAL_JSON.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")


def render_preview(std_frames, tall_frames):
    scale = 6
    cw, ch = W * scale, H * scale
    pad_x, pad_y = 14, 38
    cols = 10
    rows = 4

    title_h = 56
    swatch_h = 58
    sheet_w = pad_x + cols * (cw + pad_x)
    sheet_h = title_h + swatch_h + rows * (ch + pad_y) + 20

    img = Image.new("RGBA", (sheet_w, sheet_h), (26, 24, 34, 255))
    draw = ImageDraw.Draw(img)

    try:
        font_lg = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 18)
        font_sm = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 11)
    except Exception:
        font_lg = ImageFont.load_default()
        font_sm = ImageFont.load_default()

    draw.text(
        (16, 12),
        "HERO v8 — STORM-NAVY / ROYAL COBALT ADVENTURER (6x, Anchor 8,22 in RED)",
        fill=(242, 186, 73, 255),
        font=font_lg,
    )
    draw.text(
        (16, 36),
        "16-frame Idle (Breath + Scarf Lag + Blink + Gold Glint)  |  16-frame Walk (8-Pose Stride)  |  No Link Green",
        fill=(200, 208, 224, 255),
        font=font_sm,
    )

    # Palette swatches
    sx = 16
    sy = title_h + 4
    sw = 28
    for i, (r, g, b, a) in enumerate(PALETTE_RGBA):
        if i == 0:
            draw.rectangle([sx, sy, sx + sw, sy + 20], fill=(60, 56, 72, 255), outline=(120, 120, 140, 255))
            draw.line([sx, sy, sx + sw, sy + 20], fill=(160, 80, 80, 255))
        else:
            draw.rectangle([sx, sy, sx + sw, sy + 20], fill=(r, g, b, 255), outline=(10, 10, 14, 255))
        draw.text((sx + 8, sy + 22), f"{i:X}", fill=(190, 196, 210, 255), font=font_sm)
        sx += sw + 6

    row_specs = [
        ("S Idle / Blink / Glint", [
            (std_frames, 0, "S i0 Rest"),
            (std_frames, 2, "S i2 Inhale"),
            (std_frames, 4, "S i4 Peak+1"),
            (std_frames, 6, "S i6 Glint"),
            (std_frames, 7, "S i7 Glint2"),
            (std_frames, 10, "S i10 Half"),
            (std_frames, 11, "S i11 Blink"),
            (std_frames, 12, "S i12 Open"),
            (std_frames, 14, "S i14 Exhale"),
            (tall_frames, 0, "TALL S i0"),
        ]),
        ("S Walk (8-Pose Stride)", [
            (std_frames, 16, "w0 L-Cont"),
            (std_frames, 18, "w1 Down"),
            (std_frames, 20, "w2 Pass-L"),
            (std_frames, 22, "w3 Up-L"),
            (std_frames, 24, "w4 R-Cont"),
            (std_frames, 26, "w5 Down"),
            (std_frames, 28, "w6 Pass-R"),
            (std_frames, 30, "w7 Up-R"),
            (tall_frames, 16, "TALL w0"),
            (tall_frames, 24, "TALL w4"),
        ]),
        ("N Idle & Walk", [
            (std_frames, 32, "N i0 Rest"),
            (std_frames, 36, "N i4 Peak+1"),
            (std_frames, 38, "N i6 Scarf"),
            (std_frames, 46, "N i14 Exh"),
            (std_frames, 48, "N w0 L-Cont"),
            (std_frames, 50, "N w1 Down"),
            (std_frames, 54, "N w3 Up-L"),
            (std_frames, 56, "N w4 R-Cont"),
            (std_frames, 62, "N w7 Up-R"),
            (tall_frames, 32, "TALL N i0"),
        ]),
        ("E Profile Idle, Blink & Stride", [
            (std_frames, 64, "E i0 Rest"),
            (std_frames, 68, "E i4 Peak+1"),
            (std_frames, 70, "E i6 Lag+G"),
            (std_frames, 74, "E i10 Half"),
            (std_frames, 75, "E i11 Blink"),
            (std_frames, 80, "E w0 Stride"),
            (std_frames, 82, "E w1 Down"),
            (std_frames, 86, "E w3 Lift"),
            (std_frames, 88, "E w4 Stride"),
            (tall_frames, 64, "TALL E i0"),
        ]),
    ]

    for ri, (row_title, items) in enumerate(row_specs):
        ry = title_h + swatch_h + ri * (ch + pad_y)
        draw.text((16, ry - 15), row_title, fill=(140, 185, 245, 255), font=font_sm)
        for ci, (fset, fi, label) in enumerate(items):
            rx = pad_x + ci * (cw + pad_x)
            # Subtle warm checkerboard / dungeon tile backdrop
            draw.rectangle([rx, ry, rx + cw - 1, ry + ch - 1], fill=(54, 52, 66, 255), outline=(88, 86, 108, 255))
            # Draw pixels
            grid = fset[fi]
            for y in range(H):
                for x in range(W):
                    idx = grid[y][x]
                    if idx != 0:
                        px0 = rx + x * scale
                        py0 = ry + y * scale
                        draw.rectangle([px0, py0, px0 + scale - 1, py0 + scale - 1], fill=PALETTE_RGBA[idx])
            # Anchor (8, 22) crosshair in red
            ax = rx + ANCHOR_X * scale + scale // 2
            ay = ry + ANCHOR_Y * scale + scale // 2
            draw.line([ax - 6, ay, ax + 6, ay], fill=(255, 70, 70, 220), width=1)
            draw.line([ax, ay - 6, ax, ay + 6], fill=(255, 70, 70, 220), width=1)
            draw.text((rx + 2, ry + ch + 2), label, fill=(210, 214, 225, 255), font=font_sm)

    img.save(PREVIEW_OUT)


def validate_frames(name, frames):
    assert len(frames) == TOTAL_FRAMES
    for fi, g in enumerate(frames):
        assert len(g) == H
        for y in range(H):
            assert len(g[y]) == W
            for x in range(W):
                v = g[y][x]
                assert 0 <= v <= 15, f"{name}[{fi}] out of range at ({x},{y}): {v}"
        # Verify grounded row 22 has outline pixels for stability
        grounded = sum(1 for x in range(W) if g[ANCHOR_Y][x] != 0)
        assert grounded >= 4, f"{name}[{fi}] foot row {ANCHOR_Y} has only {grounded} pixels!"


def main():
    std_frames = []
    for dname, base in [("S", S_IDLE_BASE), ("N", N_IDLE_BASE), ("E", E_IDLE_BASE)]:
        for f in range(16):
            std_frames.append(make_idle_frame(base, dname, f))
        for wf in range(16):
            std_frames.append(make_walk_frame(base, dname, wf))

    tall_frames = [make_tall_frame(f) for f in std_frames]

    validate_frames("body_std", std_frames)
    validate_frames("body_tall", tall_frames)

    write_idx4(STD_IDX, std_frames)
    write_strip_png(STD_PNG, std_frames)
    write_idx4(TALL_IDX, tall_frames)
    write_strip_png(TALL_PNG, tall_frames)
    update_master_palettes()
    render_preview(std_frames, tall_frames)

    print(f"OK: {STD_IDX.name} ({STD_IDX.stat().st_size} bytes, {TOTAL_FRAMES} frames)")
    print(f"OK: {TALL_IDX.name} ({TALL_IDX.stat().st_size} bytes, {TOTAL_FRAMES} frames)")
    print(f"OK: Updated PAL_HERO_DEFAULT (bank {PAL_BANK_ID}) in {PAL_JSON.name}")
    print(f"OK: Preview saved to {PREVIEW_OUT}")


if __name__ == "__main__":
    main()
