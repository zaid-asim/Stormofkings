#!/usr/bin/env python3
"""
Zaid Asim (Storm of Kings) — Hand-Plotted GBA Pixel Art Rescue Pass (v5)
Crafts crisp classic GBA Legend of Zelda (The Minish Cap) pixel matrices for:
- Bright sunlit Village terrain (calm 70/20/10 meadow grass, tall grass, warm sandstone plaza cobble)
- Expressive 16x24 Hero/Villager base bodies (body_std, body_tall) with 96 true animated frames
  (South/North/East x [16 idle breath/blink + 16 true stride walk], West mirrors East in blitter)
- Locked (8, 22) foot anchor, zero pure black #000000 outlines, exact semantic palette indices:
  0=transp, 1=deep indigo outline, 2..4=skin, 5..8=swappable tunic, 9..11=swappable boots/belt,
  12..13=steel/trim, 14=gold buckle, 15=eye catchlight/specular.
"""

from __future__ import annotations

import json
import struct
from pathlib import Path
from typing import Dict, List, Sequence, Tuple

from PIL import Image, ImageDraw

REPO_ROOT = Path(__file__).resolve().parent.parent
PALETTES_JSON = REPO_ROOT / "assets_src" / "palettes" / "master_palettes.json"
MANIFEST_JSON = REPO_ROOT / "assets_src" / "manifest.json"
OUT_DIR = REPO_ROOT / "assets_src" / "tier1_16px"
AUDIT_DIR = REPO_ROOT / "build" / "visual_audit"


def rgb_to_565(r: int, g: int, b: int) -> int:
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xF8) >> 3)


def rgb565_to_rgb8(val: int) -> Tuple[int, int, int]:
    r5 = (val >> 11) & 0x1F
    g6 = (val >> 5) & 0x3F
    b5 = val & 0x1F
    return ((r5 * 255 + 15) // 31, (g6 * 255 + 31) // 63, (b5 * 255 + 15) // 31)


def write_idx4(path: Path, w: int, h: int, frames: Sequence[Sequence[int]]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    header = b"IDX4" + struct.pack("<HHBB", w, h, len(frames), 0)
    buf = bytearray(header)
    for fr in frames:
        assert len(fr) == w * h, f"{path}: expected {w*h}, got {len(fr)}"
        buf.extend(int(c) & 0x0F for c in fr)
    path.write_bytes(buf)


def idx_to_rgba(frame: Sequence[int], w: int, h: int, pal_565: Sequence[int]) -> Image.Image:
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    px = im.load()
    rgbs = [rgb565_to_rgb8(c) for c in pal_565]
    for y in range(h):
        row = y * w
        for x in range(w):
            idx = frame[row + x]
            if idx != 0:
                r, g, b = rgbs[idx]
                px[x, y] = (r, g, b, 255)
    return im


def write_strip_png(path: Path, rgba_frames: Sequence[Image.Image]) -> None:
    w, h = rgba_frames[0].size
    strip = Image.new("RGBA", (w * len(rgba_frames), h), (0, 0, 0, 0))
    for i, fr in enumerate(rgba_frames):
        strip.alpha_composite(fr, (i * w, 0))
    strip.save(path)


def parse_grid(rows: Sequence[str], legend: Dict[str, int], w: int, h: int) -> List[int]:
    assert len(rows) == h, f"Expected {h} rows, got {len(rows)}"
    out: List[int] = []
    for y, r in enumerate(rows):
        assert len(r) == w, f"Row {y} len {len(r)} != {w}: {r!r}"
        for ch in r:
            out.append(legend[ch])
    return out


# =========================================================================
# 1. BRIGHT SUNLIT GBA VILLAGE TERRAIN (70/20/10 CALM COMPOSITIONS)
# =========================================================================

GRASS_PAL = [
    0x0000,
    rgb_to_565(64, 118, 52),    # 1 deep tuft shadow
    rgb_to_565(92, 158, 66),    # 2 rich meadow green
    rgb_to_565(112, 178, 76),   # 3 calm sunlit base (70%)
    rgb_to_565(136, 198, 88),   # 4 warm sunlit blade tip
    rgb_to_565(156, 212, 102),  # 5 highlight tip
    rgb_to_565(82, 142, 60),    # 6 soft shaded grass cluster
    rgb_to_565(124, 188, 82),   # 7 gentle midtone variation
    rgb_to_565(242, 238, 172),  # 8 tiny daisy petal
    rgb_to_565(232, 184, 72),   # 9 warm pollen
] + [0x0000] * 6

# Calm sunlit 16x16 Minish Cap meadow grass (zero dark outlines, zero triangles!)
GRASS_BASE_ROWS = [
    "3333333773333333",
    "3334333333336333",
    "3323333333333333",
    "3333333733333343",
    "3333333333333233",
    "3633333333733333",
    "3333343333333333",
    "3333233333333333",
    "3333333333336333",
    "3373333333333333",
    "3333333334333333",
    "3333333332333373",
    "3333633333333333",
    "3433333333333333",
    "3233333733333333",
    "3333333333333333",
]

def make_tall_grass_frame(sway: int) -> List[int]:
    g = list(parse_grid(GRASS_BASE_ROWS, {str(i): i for i in range(10)}, 16, 16))
    blades = [
        (3, 5, 4), (4, 6, 3), (5, 5, 4),
        (10, 4, 3), (11, 5, 4), (12, 4, 3),
        (6, 12, 4), (7, 11, 4), (8, 12, 3),
        (13, 13, 3), (2, 13, 3),
    ]
    for bx, by, h in blades:
        for k in range(h):
            yy = by - k
            ox = bx + (sway if k >= h - 2 else 0)
            if 0 <= ox < 16 and 0 <= yy < 16:
                g[yy * 16 + ox] = 5 if k == h - 1 else (4 if k == h - 2 else (2 if k == 0 else 1))
    return g

# Calm warm sunlit sandstone Village Plaza cobblestones (70/20/10, zero noisy grey!)
COBBLE_PAL = [
    0x0000,
    rgb_to_565(138, 124, 104),  # 1 soft warm mortar grout
    rgb_to_565(178, 162, 136),  # 2 shaded stone edge
    rgb_to_565(204, 188, 160),  # 3 calm warm limestone body (70%)
    rgb_to_565(222, 208, 180),  # 4 sunlit stone top-left bevel
    rgb_to_565(234, 222, 194),  # 5 warm highlight edge
    rgb_to_565(192, 176, 148),  # 6 subtle weathered paver
    rgb_to_565(156, 142, 120),  # 7 deep seam corner
] + [0x0000] * 8

COBBLE_ROWS = [
    "1444444414444441",
    "4333333213333321",
    "4333333213366321",
    "4333633213333321",
    "4333333213333321",
    "4333333213333321",
    "2222222712222271",
    "1111111111111111",
    "4444144444441444",
    "3332133333321333",
    "3332133533321363",
    "3632133333321333",
    "3332133363321333",
    "3332133333321333",
    "2227122222271222",
    "1111111111111111",
]

# Warm sunlit golden dirt village path
PATH_PAL = [
    0x0000,
    rgb_to_565(158, 126, 86),   # 1 soft earth edge
    rgb_to_565(186, 152, 104),  # 2 warm shaded sand
    rgb_to_565(208, 176, 122),  # 3 calm sunlit dirt base (70%)
    rgb_to_565(224, 194, 138),  # 4 warm sandy highlight
    rgb_to_565(174, 140, 96),   # 5 tiny pebble shadow
] + [0x0000] * 10

PATH_ROWS = [
    "3333333333334333",
    "3334333333333333",
    "3333332333333333",
    "3333333333333233",
    "3323333333433333",
    "3333333333333333",
    "3333333333333333",
    "3333343333333333",
    "3333333333323333",
    "3333333333333333",
    "3433333333333333",
    "3333333533333333",
    "3333333333433333",
    "3333233333333333",
    "3333333333333333",
    "3333333333333323",
]


# =========================================================================
# 2. EXPRESSIVE GBA MINISH-CAP HERO / VILLAGER BODY (16x24, 96 FRAMES)
# =========================================================================
CHAR_LEGEND = {
    ".": 0,   # transparent
    "O": 1,   # deep indigo outline
    "s": 2,   # skin shadow
    "S": 3,   # skin midtone
    "h": 4,   # skin warm highlight
    "d": 5,   # tunic deep shadow
    "t": 6,   # tunic shadow
    "T": 7,   # tunic main
    "H": 8,   # tunic bright highlight
    "b": 9,   # boots/belt dark
    "B": 10,  # boots/belt mid
    "l": 11,  # boots/belt highlight
    "m": 12,  # steel/trim
    "M": 13,  # bright steel
    "G": 14,  # gold buckle/clasp
    "W": 15,  # crisp eye catchlight / specular
}

# South facing base pose (16x24) — rounded head, expressive eyes, belted tunic skirt, curved boots!
BODY_S_BASE = [
    "................",
    "................",
    "................",
    ".....OOOOOO.....",
    "....OhhhhhhO....",
    "...OhSSSSSShO...",
    "...OSSSSSSSSO...",
    "...OSOWSSOWSO...",
    "...OSOOSSOOSS...",  # replaced below cleanly
]

# Clean exact 16x24 matrices (every row strictly 16 chars)
BODY_S_IDLE = [
    "................",  # 0
    "................",  # 1
    "................",  # 2
    ".....OOOOOO.....",  # 3
    "....OhhhhhhO....",  # 4
    "...OhSSSSSShO...",  # 5
    "...OSSSSSSSSO...",  # 6
    "...OSWOSSOWSO...",  # 7  expressive eyes with white catchlight
    "...OSOOSSOOXO...",  # 8  placeholder X->S fixed below
    "...OssSSSSssO...",  # 9  warm chin shadow
    "....OOssssOO....",  # 10
    "...OdTHHHHTdO...",  # 11 sculpted shoulders & collar
    "..OdTTHHHHTTDO..",  # 12 -> D replaced with d
    "..OTTTTTTTTHTO..",  # 13
    "..OSOTTTTGTOsO..",  # 14 arms + gold belt clasp
    "..OsObBBBBbOsO..",  # 15 leather belt
    "...OOTTTTTTOO...",  # 16 flared tunic skirt
    "...OdtTTTTtdO...",  # 17 skirt hem shadow
    "...OOdOOOOdOO...",  # 18
    "....Obb..bbO....",  # 19 boots top
    "....OBB..BBO....",  # 20 boots mid
    "....OBl..lBO....",  # 21 boots sheen
    "....OOO..OOO....",  # 22 locked foot anchor row y=22!
    "................",  # 23
]
BODY_S_IDLE = [r.replace("X", "S").replace("D", "d") for r in BODY_S_IDLE]

BODY_S_BLINK = list(BODY_S_IDLE)
BODY_S_BLINK[7] = "...OSSSSSSSSO..."
BODY_S_BLINK[8] = "...OSOOSSOOSO..."  # 3+1+1+2+2+2+1+1+3=16 -> fixed below
BODY_S_BLINK[8] = "...OSOOSSOOSSO.."[:16]

BODY_S_WALK_L = list(BODY_S_IDLE)
BODY_S_WALK_L[14] = "..OhOTTTTGTOsO.."  # left arm forward
BODY_S_WALK_L[15] = "..OsObBBBBbO.O.."
BODY_S_WALK_L[19] = "...ObbO..ObO...."  # left leg stepping down
BODY_S_WALK_L[20] = "...OBBO..OBlO..."
BODY_S_WALK_L[21] = "...OBlO...OOO..."
BODY_S_WALK_L[22] = "...OOO.........."

BODY_S_WALK_R = list(BODY_S_IDLE)
BODY_S_WALK_R[14] = "..OsOTTTTGTOhO.."  # right arm forward
BODY_S_WALK_R[15] = "..O.ObBBBBbOsO.."
BODY_S_WALK_R[19] = "....ObO..ObbO..."  # right leg stepping down
BODY_S_WALK_R[20] = "...OBlO..OBBO..."
BODY_S_WALK_R[21] = "...OOO...OBlO..."
BODY_S_WALK_R[22] = "..........OOO..."

# North facing (back of head, cape collar, backpack/belt detail)
BODY_N_IDLE = [
    "................",
    "................",
    "................",
    ".....OOOOOO.....",
    "....OTTTTTTO....",
    "...OTTTTTTTTO...",
    "...OtTTTTTTtO...",
    "...OtTTTTTTtO...",
    "...OdtTTTTtdO...",
    "...OdsSSSSsdO...",
    "....OOssssOO....",
    "...OdTHHHHTdO...",
    "..OdTTHHHHTTTO..",
    "..OTTTTTTTTHTO..",
    "..OsOTTTTTTOsO..",
    "..OsObBGGbBOsO..",
    "...OOTTTTTTOO...",
    "...OdtTTTTtdO...",
    "...OOdOOOOdOO...",
    "....Obb..bbO....",
    "....OBB..BBO....",
    "....OBl..lBO....",
    "....OOO..OOO....",
    "................",
]

BODY_N_WALK_L = list(BODY_N_IDLE)
BODY_N_WALK_L[19] = "...ObbO..ObO...."
BODY_N_WALK_L[20] = "...OBBO..OBlO..."
BODY_N_WALK_L[21] = "...OBlO...OOO..."
BODY_N_WALK_L[22] = "...OOO.........."

BODY_N_WALK_R = list(BODY_N_IDLE)
BODY_N_WALK_R[19] = "....ObO..ObbO..."
BODY_N_WALK_R[20] = "...OBlO..OBBO..."
BODY_N_WALK_R[21] = "...OOO...OBlO..."
BODY_N_WALK_R[22] = "..........OOO..."

# East facing (clean 3/4 profile, West mirrors East automatically!)
BODY_E_IDLE = [
    "................",
    "................",
    "................",
    ".....OOOOOO.....",
    "....OhhhhhhO....",
    "....OSSSSSShO...",
    "....OSSSSSSSO...",
    "....OSSSSOWSO...",
    "....OSSSSOOSSO..".replace("SO..", "O..."),
    "....OssSSSSsO...",
    ".....OOsssOO....",
    "....OdTHHHTdO...",
    "....OTTHHHTTTO..",
    "....OTTTTTTHTO..",
    "....OTTsOOGTO...",
    "....ObBBBBbbO...",
    "....OOTTTTtOO...",
    "....OdtTTTtdO...",
    ".....OOdOOdO....",
    ".....Obb.bbO....",
    ".....OBB.BBO....",
    ".....OBl.lBO....",
    ".....OOO.OOO....",
    "................",
]
# Ensure exact 16 chars per row
BODY_E_IDLE = [(r + "." * 16)[:16] for r in BODY_E_IDLE]

BODY_E_BLINK = list(BODY_E_IDLE)
BODY_E_BLINK[7] = "....OSSSSSSSO..."
BODY_E_BLINK[8] = "....OSSSSOsOO..."

BODY_E_WALK_L = list(BODY_E_IDLE)
BODY_E_WALK_L[14] = "....OHTsOOGTO..."
BODY_E_WALK_L[19] = "...ObbO..ObO...."
BODY_E_WALK_L[20] = "..OBBO...OBlO..."
BODY_E_WALK_L[21] = "..OBlO...OOO...."
BODY_E_WALK_L[22] = "..OOO..........."

BODY_E_WALK_R = list(BODY_E_IDLE)
BODY_E_WALK_R[14] = "....OTTsOOGHO..."
BODY_E_WALK_R[19] = "....ObO..ObbO..."
BODY_E_WALK_R[20] = "...OBlO...OBBO.."
BODY_E_WALK_R[21] = "...OOO....OBlO.."
BODY_E_WALK_R[22] = "..........OOO..."


def shift_upper_body(frame: Sequence[int], dy: int) -> List[int]:
    """Subtle chest-breath/stride bounce keeping feet planted at y=22!"""
    out = [0] * (16 * 24)
    # Copy planted legs & feet (rows 19..23) verbatim
    for y in range(19, 24):
        for x in range(16):
            out[y * 16 + x] = frame[y * 16 + x]
    # Shift torso + head (rows 0..18) by dy
    for y in range(0, 19):
        sy = y - dy
        if 0 <= sy < 19:
            for x in range(16):
                out[y * 16 + x] = frame[sy * 16 + x]
    # Fill tiny 1px belt seam if shifted up
    if dy < 0:
        for x in range(16):
            if out[18 * 16 + x] == 0 and out[17 * 16 + x] != 0:
                out[18 * 16 + x] = out[17 * 16 + x]
    return out


def build_96_char_frames(tall: bool = False) -> List[List[int]]:
    s_i = parse_grid(BODY_S_IDLE, CHAR_LEGEND, 16, 24)
    s_b = parse_grid(BODY_S_BLINK, CHAR_LEGEND, 16, 24)
    s_l = parse_grid(BODY_S_WALK_L, CHAR_LEGEND, 16, 24)
    s_r = parse_grid(BODY_S_WALK_R, CHAR_LEGEND, 16, 24)

    n_i = parse_grid(BODY_N_IDLE, CHAR_LEGEND, 16, 24)
    n_l = parse_grid(BODY_N_WALK_L, CHAR_LEGEND, 16, 24)
    n_r = parse_grid(BODY_N_WALK_R, CHAR_LEGEND, 16, 24)

    e_i = parse_grid(BODY_E_IDLE, CHAR_LEGEND, 16, 24)
    e_b = parse_grid(BODY_E_BLINK, CHAR_LEGEND, 16, 24)
    e_l = parse_grid(BODY_E_WALK_L, CHAR_LEGEND, 16, 24)
    e_r = parse_grid(BODY_E_WALK_R, CHAR_LEGEND, 16, 24)

    if tall:
        s_i = shift_upper_body(s_i, -1)
        s_b = shift_upper_body(s_b, -1)
        s_l = shift_upper_body(s_l, -1)
        s_r = shift_upper_body(s_r, -1)
        n_i = shift_upper_body(n_i, -1)
        n_l = shift_upper_body(n_l, -1)
        n_r = shift_upper_body(n_r, -1)
        e_i = shift_upper_body(e_i, -1)
        e_b = shift_upper_body(e_b, -1)
        e_l = shift_upper_body(e_l, -1)
        e_r = shift_upper_body(e_r, -1)

    def make_dir(idle_f: List[int], blink_f: List[int], wl: List[int], wr: List[int]) -> List[List[int]]:
        idle_up = shift_upper_body(idle_f, -1)
        # 16 idle frames (gentle breathe + natural blink)
        idles = [
            idle_f, idle_f, idle_f, idle_up, idle_up, idle_up, idle_up, idle_f,
            idle_f, idle_f, idle_f, idle_up, blink_f, blink_f, idle_f, idle_f,
        ]
        # 16 walk frames (full crisp left-contact / down-squash / passing / up-lift / right-contact cycle!)
        wl_dn = shift_upper_body(wl, 1)
        wr_dn = shift_upper_body(wr, 1)
        pass_up = shift_upper_body(idle_f, -1)
        walks = [
            wl, wl, wl_dn, wl_dn,
            idle_f, idle_f, pass_up, pass_up,
            wr, wr, wr_dn, wr_dn,
            idle_f, idle_f, pass_up, pass_up,
        ]
        return idles + walks  # 32 frames per direction

    return make_dir(s_i, s_b, s_l, s_r) + make_dir(n_i, n_i, n_l, n_r) + make_dir(e_i, e_b, e_l, e_r)


def main() -> int:
    pal_data = json.loads(PALETTES_JSON.read_text(encoding="utf-8"))
    manifest = json.loads(MANIFEST_JSON.read_text(encoding="utf-8"))
    by_name = {a["name"]: a for a in manifest["assets"]}

    def set_bank(bank_id: int, pal_565: Sequence[int], label: str) -> None:
        while len(pal_data["banks"]) <= bank_id:
            pal_data["banks"].append({"id": len(pal_data["banks"]), "name": "PAL_UNUSED", "rgb565": ["0x0000"] * 16})
        pal_data["banks"][bank_id] = {
            "id": bank_id,
            "name": label,
            "rgb565": [f"0x{c:04X}" for c in pal_565],
        }

    # 1. Sunlit Village Grass
    g_spec = by_name["tile_grass"]
    g_frame = parse_grid(GRASS_BASE_ROWS, {str(i): i for i in range(10)}, 16, 16)
    set_bank(g_spec["default_palette"], GRASS_PAL, "PAL_V5_VILLAGE_GRASS")
    write_idx4(REPO_ROOT / g_spec["idx_file"], 16, 16, [g_frame])
    write_strip_png(REPO_ROOT / g_spec["png_file"], [idx_to_rgba(g_frame, 16, 16, GRASS_PAL)])

    # 2. Sunlit Tall Grass (4 swaying frames)
    gt_spec = by_name["tile_grass_tall"]
    gt_frames = [make_tall_grass_frame(0), make_tall_grass_frame(1), make_tall_grass_frame(0), make_tall_grass_frame(-1)]
    set_bank(gt_spec["default_palette"], GRASS_PAL, "PAL_V5_VILLAGE_GRASS_TALL")
    write_idx4(REPO_ROOT / gt_spec["idx_file"], 16, 16, gt_frames)
    write_strip_png(REPO_ROOT / gt_spec["png_file"], [idx_to_rgba(fr, 16, 16, GRASS_PAL) for fr in gt_frames])

    # 3. Calm Warm Village Plaza Cobblestone
    c_spec = by_name["tile_cobblestone"]
    c_frame = parse_grid(COBBLE_ROWS, {str(i): i for i in range(8)}, 16, 16)
    set_bank(c_spec["default_palette"], COBBLE_PAL, "PAL_V5_VILLAGE_COBBLE")
    write_idx4(REPO_ROOT / c_spec["idx_file"], 16, 16, [c_frame])
    write_strip_png(REPO_ROOT / c_spec["png_file"], [idx_to_rgba(c_frame, 16, 16, COBBLE_PAL)])

    # 4. Warm Golden Dirt Path
    p_spec = by_name["tile_path"]
    p_frame = parse_grid(PATH_ROWS, {str(i): i for i in range(6)}, 16, 16)
    set_bank(p_spec["default_palette"], PATH_PAL, "PAL_V5_VILLAGE_PATH")
    write_idx4(REPO_ROOT / p_spec["idx_file"], 16, 16, [p_frame])
    write_strip_png(REPO_ROOT / p_spec["png_file"], [idx_to_rgba(p_frame, 16, 16, PATH_PAL)])

    # 5. Expressive GBA Hero / Villager Base Bodies (96 frames each)
    hero_pal = [int(v, 16) for v in pal_data["banks"][by_name["body_std"]["default_palette"]]["rgb565"]]
    for bname, is_tall in [("body_std", False), ("body_tall", True)]:
        bspec = by_name[bname]
        frames = build_96_char_frames(tall=is_tall)
        write_idx4(REPO_ROOT / bspec["idx_file"], 16, 24, frames)
        write_strip_png(REPO_ROOT / bspec["png_file"], [idx_to_rgba(fr, 16, 24, hero_pal) for fr in frames])

    PALETTES_JSON.write_text(json.dumps(pal_data, indent=2) + "\n", encoding="utf-8")

    # Emit zoomed hero animation strip audit PNG with red anchor crosshair!
    AUDIT_DIR.mkdir(parents=True, exist_ok=True)
    bstd = build_96_char_frames(tall=False)
    sample_indices = [0, 3, 12, 16, 18, 20, 24, 26, 32, 48, 56, 64, 80, 88]
    cw, ch = 16 * 5, 24 * 5
    sheet = Image.new("RGBA", (len(sample_indices) * cw + 20, ch + 48), (32, 34, 42, 255))
    draw = ImageDraw.Draw(sheet)
    draw.text((10, 8), "ZAID ASIM v5 — REDRAWN HERO (16x24, 5x ZOOM, ANCHOR (8,22) CROSSHAIR)", fill=(255, 224, 130, 255))
    for i, fi in enumerate(sample_indices):
        im = idx_to_rgba(bstd[fi], 16, 24, hero_pal).resize((cw, ch), Image.NEAREST)
        x0 = 10 + i * cw
        y0 = 32
        draw.rectangle([x0, y0, x0 + cw - 2, y0 + ch], outline=(76, 80, 96, 255))
        sheet.alpha_composite(im, (x0, y0))
        # Red crosshair at anchor (8, 22)
        ax, ay = x0 + 8 * 5, y0 + 22 * 5
        draw.line([(ax - 6, ay), (ax + 6, ay)], fill=(255, 60, 60, 220))
        draw.line([(ax, ay - 6), (ax, ay + 6)], fill=(255, 60, 60, 220))
        draw.text((x0 + 4, y0 + ch + 2), f"f{fi}", fill=(200, 220, 200, 255))
    sheet.save(AUDIT_DIR / "audit_hero_anim_5x.png")
    print("[OK] Redrew grass, tall grass, warm village cobble, path, and 96-frame GBA hero bodies!")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
