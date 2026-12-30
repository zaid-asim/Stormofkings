#!/usr/bin/env python3
"""
Zaid Asim (Storm of Kings) — v6 Native 4bpp Asset Crafter (tools/craft_v6_assets.py)
Generates crisp, vibrant, transparent-background Tier 1 4bpp indexed assets:
  - ZERO opaque backgrounds behind props (tree, flower, torch, signpost, pillar,
    soup pot, forge, mirror, chests, all mobs, all stalkers, all loot)
  - Bright sunlit GBA Minish Cap Village tiles (calm 70/20/10 composition)
  - Vivid dungeon tiles + fiery animated brazier + calm carved Gym arena floor
  - Majestic 24x32 layered emerald oak tree & 16x24 carved temple pillar
  - Expressive 16x24 Hero/Villager bodies (body_std eyes at rows 9..10, body_tall
    eyes at rows 7..8 matching render_sw_4bpp.c eff_hay+2 exactly!), 12 sleek
    hair styles with ZERO eye overlap, 6 animated cloaks
  - Bold 32x32 crescent weapon & pickaxe smear arcs (4 tiers x 3 combos)
  - Exact-color dedicated RGB565 palette banks for real pack mobs, stalkers,
    loot (with gentle floating bob + twinkle), and Lantern_Gate tiles/props
  - Emits build/ingestion_audit/v6_sprites_and_tiles_audit.png
"""

from __future__ import annotations

import json
import math
import struct
import sys
from pathlib import Path
from typing import Dict, List, Optional, Sequence, Tuple

from PIL import Image, ImageDraw

REPO_ROOT = Path(__file__).resolve().parent.parent
RAW_ROOT = REPO_ROOT / "build" / "raw_unpacked"
PALETTES_JSON = REPO_ROOT / "assets_src" / "palettes" / "master_palettes.json"
MANIFEST_JSON = REPO_ROOT / "assets_src" / "manifest.json"
OUT_DIR = REPO_ROOT / "assets_src" / "tier1_16px"
AUDIT_DIR = REPO_ROOT / "build" / "ingestion_audit"

FORBIDDEN_TOKENS = (
    "/isometric/", "gif_isometric", "/ogg/", "neon_flicker",
    "thrusters", "coupon.png", "_full_pack_", "__macosx",
)


def assert_safe(path: Path) -> None:
    s = str(path).replace("\\", "/").lower()
    for tok in FORBIDDEN_TOKENS:
        if tok in s:
            raise ValueError(f"REJECTED ({tok}): {path}")
    if path.name.startswith("._") or not path.is_file():
        raise FileNotFoundError(f"Missing or invalid source: {path}")


def rgb_to_565(r: int, g: int, b: int) -> int:
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xF8) >> 3)


def hex_to_565(h: str) -> int:
    h = h.lstrip("#")
    return rgb_to_565(int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16))


def rgb565_to_rgb8(val: int) -> Tuple[int, int, int]:
    r5 = (val >> 11) & 0x1F
    g6 = (val >> 5) & 0x3F
    b5 = val & 0x1F
    return ((r5 * 255 + 15) // 31, (g6 * 255 + 31) // 63, (b5 * 255 + 15) // 31)


def make_pal(hex_colors: Sequence[str]) -> List[int]:
    out = [hex_to_565(c) for c in hex_colors]
    if len(out) < 16:
        out.extend([0x0000] * (16 - len(out)))
    return out[:16]


def write_idx4(path: Path, w: int, h: int, frames: Sequence[Sequence[int]]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    header = b"IDX4" + struct.pack("<HHBB", w, h, len(frames), 0)
    buf = bytearray(header)
    for fr in frames:
        assert len(fr) == w * h, f"{path}: expected {w * h}, got {len(fr)}"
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
            if ch not in legend:
                raise KeyError(f"Unknown char {ch!r} at row {y}: {r!r}")
            out.append(legend[ch])
    return out


def flip_frame_h(frame: Sequence[int], w: int, h: int) -> List[int]:
    out = [0] * (w * h)
    for y in range(h):
        for x in range(w):
            out[y * w + (w - 1 - x)] = frame[y * w + x]
    return out


def shift_frame(frame: Sequence[int], w: int, h: int, dx: int, dy: int) -> List[int]:
    out = [0] * (w * h)
    for y in range(h):
        sy = y - dy
        if 0 <= sy < h:
            for x in range(w):
                sx = x - dx
                if 0 <= sx < w:
                    out[y * w + x] = frame[sy * w + sx]
    return out


def load_strip_cells(path: Path, cell_w: int, cell_h: int, row: int = 0) -> List[Image.Image]:
    assert_safe(path)
    im = Image.open(path).convert("RGBA")
    cols = im.width // cell_w
    return [im.crop((c * cell_w, row * cell_h, (c + 1) * cell_w, (row + 1) * cell_h)) for c in range(cols)]


def resample_frames(frames: Sequence[Image.Image], target_count: int) -> List[Image.Image]:
    return [frames[(i * len(frames)) // target_count] for i in range(target_count)]


def place_foot_anchor(im: Image.Image, tw: int, th: int, ax: int, ay: int, allow_scale: bool = True) -> Image.Image:
    rgba = im.convert("RGBA")
    bbox = rgba.getbbox()
    if bbox is None:
        return Image.new("RGBA", (tw, th), (0, 0, 0, 0))
    crop = rgba.crop(bbox)
    cw, ch = crop.size
    if allow_scale and (cw > tw or ch > (ay + 1)):
        scale = min(tw / cw, (ay + 1) / ch)
        nw = max(1, int(round(cw * scale)))
        nh = max(1, int(round(ch * scale)))
        crop = crop.resize((nw, nh), Image.NEAREST)
        cw, ch = crop.size
    canvas = Image.new("RGBA", (tw, th), (0, 0, 0, 0))
    dx = max(0, min(tw - cw, ax - cw // 2))
    dy = max(0, min(th - ch, ay - ch + 1))
    canvas.alpha_composite(crop, (dx, dy))
    return canvas


def build_exact_palette_and_indices(
    frames: Sequence[Image.Image], force_opaque: bool = False
) -> Tuple[List[int], List[List[int]], str]:
    uniq_565: Dict[int, Tuple[int, int, int]] = {}
    rgba_frames = [f.convert("RGBA") for f in frames]
    for im in rgba_frames:
        px = im.load()
        for y in range(im.height):
            for x in range(im.width):
                r, g, b, a = px[x, y]
                if not force_opaque and a < 128:
                    continue
                c565 = rgb_to_565(r, g, b)
                if c565 not in uniq_565:
                    uniq_565[c565] = rgb565_to_rgb8(c565)

    if len(uniq_565) <= 15:
        sorted_keys = sorted(uniq_565.keys())
        pal_565 = [0x0000] + sorted_keys + [0x0000] * (15 - len(sorted_keys))
        lut = {c565: i + 1 for i, c565 in enumerate(sorted_keys)}
        idx_frames: List[List[int]] = []
        for im in rgba_frames:
            px = im.load()
            out = [0] * (im.width * im.height)
            for y in range(im.height):
                row = y * im.width
                for x in range(im.width):
                    r, g, b, a = px[x, y]
                    if not force_opaque and a < 128:
                        out[row + x] = 0
                    else:
                        out[row + x] = lut[rgb_to_565(r, g, b)]
            idx_frames.append(out)
        return pal_565, idx_frames, f"EXACT {len(sorted_keys)}c"

    w, h = rgba_frames[0].size
    strip = Image.new("RGB", (w * len(rgba_frames), h), (0, 0, 0))
    for i, im in enumerate(rgba_frames):
        px = im.load()
        spx = strip.load()
        for y in range(h):
            for x in range(w):
                r, g, b, a = px[x, y]
                if force_opaque or a >= 128:
                    spx[i * w + x, y] = (r, g, b)
    q = strip.quantize(colors=15, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    qpal = q.getpalette() or [0] * 45
    pal_565 = [0x0000]
    pal_rgb: List[Tuple[int, int, int]] = [(0, 0, 0)]
    for i in range(15):
        r, g, b = qpal[i * 3], qpal[i * 3 + 1], qpal[i * 3 + 2]
        c565 = rgb_to_565(r, g, b)
        pal_565.append(c565)
        pal_rgb.append(rgb565_to_rgb8(c565))

    cache: Dict[Tuple[int, int, int], int] = {}
    idx_frames = []
    for im in rgba_frames:
        px = im.load()
        out = [0] * (w * h)
        for y in range(h):
            row = y * w
            for x in range(w):
                r, g, b, a = px[x, y]
                if not force_opaque and a < 128:
                    out[row + x] = 0
                else:
                    key = (r, g, b)
                    best = cache.get(key)
                    if best is None:
                        bd = 10**9
                        bi = 1
                        for pi in range(1, 16):
                            pr, pg, pb = pal_rgb[pi]
                            dr, dg, db = r - pr, g - pg, b - pb
                            d = dr * dr * 3 + dg * dg * 4 + db * db * 2
                            if d < bd:
                                bd = d
                                bi = pi
                        cache[key] = bi
                        best = bi
                    out[row + x] = best
        idx_frames.append(out)
    return pal_565, idx_frames, f"Q15 (from {len(uniq_565)}c)"


def add_floating_bob_and_glint(base_im: Image.Image, glint_pos: Tuple[int, int]) -> List[Image.Image]:
    """8-frame gentle bobbing loot animation with crisp specular twinkle."""
    w, h = base_im.size
    dys = [0, 0, -1, -1, -2, -1, -1, 0]
    frames: List[Image.Image] = []
    for fi, dy in enumerate(dys):
        canvas = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        canvas.alpha_composite(base_im, (0, dy))
        if fi in (2, 6):
            gx, gy = glint_pos[0], max(0, min(h - 1, glint_pos[1] + dy))
            px = canvas.load()
            px[gx, gy] = (255, 253, 242, 255)
            if fi == 2:
                for ox, oy in [(-1, 0), (1, 0), (0, -1), (0, 1)]:
                    nx, ny = gx + ox, gy + oy
                    if 0 <= nx < w and 0 <= ny < h and px[nx, ny][3] < 128:
                        px[nx, ny] = (255, 244, 196, 255)
        frames.append(canvas)
    return frames


# =========================================================================
# 1. BRIGHT SUNLIT VILLAGE TILES (CALM 70/20/10, ZERO HARSH BOXES)
# =========================================================================

GRASS_PAL = make_pal([
    "#000000",
    "#3B7034",  # 1 deep blade shadow
    "#559942",  # 2 rich meadow mid-dark
    "#72B84F",  # 3 sunlit meadow base (70%)
    "#8CCF60",  # 4 warm sunlit blade tip
    "#B0E675",  # 5 golden-lime crest
    "#64AB49",  # 6 subtle clover cluster
    "#80C457",  # 7 soft sunlit midtone
    "#FAF2BE",  # 8 daisy petal
    "#EAB948",  # 9 warm pollen
])

GRASS_ROWS = [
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


def make_tall_grass_frames() -> List[List[int]]:
    base = parse_grid(GRASS_ROWS, {str(i): i for i in range(10)}, 16, 16)
    sways = [0, 1, 0, -1]
    blades = [
        (3, 5, 4), (4, 6, 3), (5, 5, 4),
        (10, 4, 3), (11, 5, 4), (12, 4, 3),
        (6, 12, 4), (7, 11, 4), (8, 12, 3),
        (13, 13, 3), (2, 13, 3),
    ]
    out: List[List[int]] = []
    for sw in sways:
        g = list(base)
        for bx, by, bh in blades:
            for k in range(bh):
                yy = by - k
                ox = bx + (sw if k >= bh - 2 else 0)
                if 0 <= ox < 16 and 0 <= yy < 16:
                    g[yy * 16 + ox] = 5 if k == bh - 1 else (4 if k == bh - 2 else (2 if k == 0 else 1))
        out.append(g)
    return out


# Calm warm cream/ochre plaza flagstones (soft grout — 70% calm stone!)
COBBLE_PAL = make_pal([
    "#000000",
    "#A89578",  # 1 soft warm mortar (NOT dark!)
    "#BDA98B",  # 2 stone bottom shadow bevel
    "#D4C3A3",  # 3 calm cream-ochre stone body (70%)
    "#E3D4B6",  # 4 sunlit top-left bevel
    "#EEE2C8",  # 5 gentle stone highlight
    "#C8B696",  # 6 subtle weathered paver
    "#B3A082",  # 7 soft corner bevel
])

COBBLE_ROWS = [
    "1444444414444441",
    "4333333213333321",
    "4333333213366321",
    "4333633213333321",
    "4333333213353321",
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

# Golden sunlit dirt footpath
PATH_PAL = make_pal([
    "#000000",
    "#AD8858",  # 1 soft sandy edge
    "#C49D69",  # 2 shaded pebble
    "#D9B47A",  # 3 sunlit golden earth (70%)
    "#E8C890",  # 4 warm sand highlight
    "#B8925F",  # 5 subtle worn grain
])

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

# Vivid animated sparkling teal water (4f)
WATER_PAL = make_pal([
    "#000000",
    "#19638A",  # 1 deep river trough
    "#2382A8",  # 2 rich teal base
    "#32A1C4",  # 3 bright sunlit turquoise (70%)
    "#5BC2DC",  # 4 shimmering wave crest
    "#9CE2F0",  # 5 bright ripple highlight
    "#E8FCFF",  # 6 crisp sunlight sparkle
])


def make_water_frames() -> List[List[int]]:
    base = [
        "3333333333333333",
        "3344333322333333",
        "3454333222233343",
        "3333333323333443",
        "3333223333333333",
        "3332212333333333",
        "3333223334433333",
        "3333333345543333",
        "3343333333433333",
        "3443333333333223",
        "3333322333332212",
        "3333222333333223",
        "3333333333333333",
        "3334454333343333",
        "3333443333443333",
        "3333333333333333",
    ]
    b = parse_grid(base, {str(i): i for i in range(7)}, 16, 16)
    frames: List[List[int]] = []
    sparkles = [(4, 2), (10, 7), (5, 13), (14, 2)]
    for fi in range(4):
        f = [0] * 256
        ox = fi * 2
        oy = (fi // 2) * 1
        for y in range(16):
            for x in range(16):
                f[y * 16 + x] = b[((y + oy) & 15) * 16 + ((x + ox) & 15)]
        # Moving sunlight sparkle pixel
        sx, sy = sparkles[fi]
        sx = (sx + fi) & 15
        f[sy * 16 + sx] = 6
        if sx + 1 < 16:
            f[sy * 16 + sx + 1] = 5
        frames.append(f)
    return frames


# Warm honey-oak timber bridge deck
BRIDGE_PAL = make_pal([
    "#000000",
    "#3B2418",  # 1 deep wood seam / outline
    "#6E4427",  # 2 plank shadow
    "#9E6639",  # 3 warm honey-oak plank (70%)
    "#C4884E",  # 4 sunlit plank bevel
    "#DDA566",  # 5 top highlight edge
    "#57351F",  # 6 nail / dark grain
])

BRIDGE_ROWS = [
    "1111111111111111",
    "5555555555555555",
    "4633333333333364",
    "4333333333333334",
    "2222222222222222",
    "1111111111111111",
    "5555555555555555",
    "4633333332333364",
    "4333333333333334",
    "2222222222222222",
    "1111111111111111",
    "5555555555555555",
    "4633323333333364",
    "4333333333333334",
    "2222222222222222",
    "1111111111111111",
]

# Sunlit terraced limestone cliff wall
CLIFF_PAL = make_pal([
    "#000000",
    "#524438",  # 1 deep crevice
    "#806B58",  # 2 lower shaded face
    "#A68E74",  # 3 warm limestone mid
    "#C7B093",  # 4 sunlit ledge face
    "#DFCBAF",  # 5 top rim highlight
    "#5A9648",  # 6 sunlit grass overhang edge
    "#80BD58",  # 7 bright grass lip tip
])

CLIFF_ROWS = [
    "7777777777777777",
    "6677666777667766",
    "1661166616611661",
    "5554555545555455",
    "4443444434444344",
    "4333344333344333",
    "3332133322133323",
    "3322133222133223",
    "2222122222122222",
    "2221122221122221",
    "1111444441144441",
    "3333333321333332",
    "3332233321332232",
    "2222222221222222",
    "2222222211222221",
    "1111111111111111",
]

# Warm terracotta clay shingle house roof (seamless repeating!)
ROOF_PAL = make_pal([
    "#000000",
    "#4A201E",  # 1 deep shingle shadow
    "#7A3229",  # 2 shaded terracotta
    "#AB4834",  # 3 rich clay red-orange (70%)
    "#CF6243",  # 4 sunlit shingle face
    "#E6845C",  # 5 warm sunlit lip
])

ROOF_ROWS = [
    "1111111111111111",
    "5444215444215444",
    "4333214333214333",
    "3332213332213332",
    "2222112222112222",
    "1111111111111111",
    "4421544421544421",
    "3321433321433321",
    "3221333221333221",
    "2211222211222211",
    "1111111111111111",
    "5444215444215444",
    "4333214333214333",
    "3332213332213332",
    "2222112222112222",
    "1111111111111111",
]

# Cozy timber-framed cream plaster house wall with warm leaded window
HWALL_PAL = make_pal([
    "#000000",
    "#3B261C",  # 1 deep timber outline
    "#6B432C",  # 2 oak beam dark
    "#96623E",  # 3 warm oak beam mid
    "#CCBF9F",  # 4 cream plaster shade
    "#E6DAC0",  # 5 warm sunlit plaster (70%)
    "#F5ECDA",  # 6 bright plaster edge
    "#688BA3",  # 7 cozy sky window glass
    "#9CC2D9",  # 8 window glint
    "#8A7E70",  # 9 stone foundation shade
    "#B3A694",  # 10 stone foundation mid
])

HWALL_LEGEND = {str(i): i for i in range(10)}
HWALL_LEGEND["a"] = 10
HWALL_ROWS = [
    "2333333333333332",
    "2365555555555542",
    "2355555555555542",
    "2355222222225542",
    "2355288277725542",
    "2355287277725542",
    "2355222222225542",
    "2355277277725542",
    "2355277277725542",
    "2355333333335542",
    "2344444444444442",
    "2333333333333332",
    "1111111111111111",
    "a99aa999aa99aa99",
    "a99aa999aa99aa99",
    "1111111111111111",
]

# Doors (full opaque 16x16 tiles matching surrounding walls cleanly!)
DOOR_HOUSE_PAL = make_pal([
    "#000000",
    "#3B261C",  # 1 outline / dark seam
    "#6B432C",  # 2 dark oak
    "#96623E",  # 3 warm oak door body
    "#BF8454",  # 4 sunlit plank bevel
    "#E6DAC0",  # 5 cream plaster surround
    "#CCBF9F",  # 6 plaster shadow
    "#E8B84A",  # 7 brass doorknob / hinge
    "#B3A694",  # 8 doorstep stone
    "#8A7E70",  # 9 doorstep shadow
])
DOOR_HOUSE_ROWS = [
    "5552333333332555",
    "5523444444443255",
    "5232111111112325",
    "5231433133341325",
    "5231433133341325",
    "5231433133341325",
    "5231733133371325",
    "5231433133341325",
    "5231433133741325",
    "5231433133341325",
    "5231433133341325",
    "5231733133371325",
    "6231222122221326",
    "1111111111111111",
    "9888888888888889",
    "1111111111111111",
]

DOOR_SMITH_PAL = make_pal([
    "#000000",
    "#231B26",  # 1 deep iron outline
    "#474C59",  # 2 dark stone frame
    "#6B7080",  # 3 stone frame mid
    "#9399A8",  # 4 stone highlight
    "#523224",  # 5 charred oak
    "#7A4B34",  # 6 sturdy oak
    "#606B82",  # 7 iron strap
    "#96A4BD",  # 8 iron rivet glint
    "#E89838",  # 9 warm forge glow peek
    "#FFD46B",  # 10 golden handle
])
DOOR_SMITH_LEGEND = {str(i): i for i in range(10)}
DOOR_SMITH_LEGEND["a"] = 10
DOOR_SMITH_ROWS = [
    "2223444444443222",
    "2234111111114322",
    "2341777777771432",
    "2317855155587132",
    "2315666166651322".replace("51322", "51322"),  # wait ensure 16
]
DOOR_SMITH_ROWS = [
    "2223444444443222",
    "2234111111114322",
    "2341777777771432",
    "2317855155587132",
    "2315666166651432",
    "2317866166871432",
    "2315666166a51432",
    "2315666166651432",
    "2317866166871432",
    "2315666166651432",
    "2315666166651432",
    "2317855155587132",
    "2219999199991222",
    "1111111111111111",
    "2333333333333332",
    "1111111111111111",
]

DOOR_TEMPLE_PAL = make_pal([
    "#000000",
    "#282230",  # 1 deep stone outline
    "#5E5866",  # 2 carved limestone shadow
    "#948B96",  # 3 limestone mid
    "#C9BFA8",  # 4 warm sunlit stone
    "#EBE0C4",  # 5 carved highlight
    "#D9A638",  # 6 gold keystone
    "#FCE082",  # 7 bright gold glint
    "#181426",  # 8 deep sanctuary interior
    "#2E2642",  # 9 faint inner arch
])
DOOR_TEMPLE_ROWS = [
    "2445556776555442",
    "2433567777653342",
    "2431116666111342",
    "2411999999991142",
    "2419888888889142",
    "2419888888889142",
    "2318888888888132",
    "2318899999998132",
    "2318888888888132",
    "2318222222228132",
    "2318888888888132",
    "2312333333332132",
    "2212222222222122",
    "2213444444443122",
    "3444444444444443",
    "1111111111111111",
]

DOOR_GYM_PAL = make_pal([
    "#000000",
    "#291821",  # 1 outline
    "#5C222A",  # 2 deep crimson wood
    "#8F3236",  # 3 crimson double door
    "#BA4E45",  # 4 sunlit crimson panel
    "#C9BFA8",  # 5 stone arch
    "#8C8276",  # 6 stone shadow
    "#D9A638",  # 7 brass boss / emblem
    "#FCE082",  # 8 gold highlight
    "#524844",  # 9 dark doorstep
])
DOOR_GYM_ROWS = [
    "6555556786555556",
    "6566117887116656",
    "6512433113342156",
    "6512433113342156",
    "6512333113332156",
    "6512437117342156",
    "6512438118342156",
    "6512333113332156",
    "6512433113342156",
    "6512433113342156",
    "6512333113332156",
    "6512433113342156",
    "6512222112222156",
    "1111111111111111",
    "9555555555555559",
    "1111111111111111",
]

DOOR_EXIT_PAL = make_pal([
    "#000000",
    "#1B1829",  # 1 deep dungeon outline
    "#33344A",  # 2 blue-slate brick shade
    "#505570",  # 3 blue-slate mid
    "#78809E",  # 4 blue-slate rim
    "#6B9BB5",  # 5 daylight mist edge
    "#A8D8E6",  # 6 sunlit outer glow
    "#F7EFC6",  # 7 warm daylight core
    "#FFFDF0",  # 8 bright exit gleam
])
DOOR_EXIT_ROWS = [
    "2344444444444432",
    "2334111111114332",
    "2311556666551132",
    "2315667777665132",
    "2315678888765132",
    "2215678888765122",
    "2215678888765122",
    "2215678888765122",
    "2215678888765122",
    "2215678888765122",
    "2215677777765122",
    "2215666666665122",
    "2215555555555122",
    "2211111111111122",
    "2334444444444332",
    "1111111111111111",
]

# =========================================================================
# 2. TRANSPARENT-BACKGROUND PROPS (ZERO BAKED GROUND SQUARES!)
# =========================================================================

# Majestic 24x32 Minish Cap layered emerald oak tree (100% transparent bg!)
TREE_PAL = make_pal([
    "#000000",  # 0 transparent
    "#182924",  # 1 deep forest-indigo outline
    "#235238",  # 2 deep canopy shadow
    "#337A42",  # 3 rich emerald canopy mid-dark
    "#50A64C",  # 4 vibrant oak canopy mid
    "#7CCC58",  # 5 sunlit top-left leaf cluster
    "#B4E874",  # 6 bright golden-green leaf crest
    "#40261C",  # 7 deep bark shadow
    "#6B412C",  # 8 sturdy oak bark mid
    "#96623E",  # 9 sunlit bark highlight
    "#294F30",  # 10 underside bough shadow
])
TREE_LEGEND = {
    ".": 0, "O": 1, "a": 2, "b": 3, "c": 4, "d": 5, "e": 6,
    "k": 7, "t": 8, "T": 9, "s": 10,
}
TREE_ROWS = [
    ".........OOOOOO.........",  # 0
    ".......OOedddccOO.......",  # 1
    ".....OOeedddddcccOO.....",  # 2
    "....OeedddccddccccbO....",  # 3
    "...OedddcccecdccccbO....",  # 4
    "..OedddcccccccbcccbbO...",  # 5
    "..OdcccddccccbccccbbO...",  # 6
    ".OeddddeeddccccccbbbaO..",  # 7
    ".OdcccdedddccbccbbbaaO..",  # 8
    ".OccccccccccbbccbbbaaO..",  # 9
    "OedddccccdcccbbbbbbaaO..",  # 10
    "OddddccddcccbcbbsbbaaO..",  # 11
    "OccccccccbbbcbbbssaaaO..",  # 12
    "OcccbccccbbbbbbbsaaaaO..",  # 13
    "ObcccbccbbbbbbssssaaaO..",  # 14
    "ObbbcbcbbsbbbsssaaaabO..",  # 15
    ".ObbbssssssbbssaaabbO...",  # 16
    ".OabssOOssssssaaabbO....",  # 17
    "..OaaOkkOsssaaaaOO......",  # 18
    "...OO.OktOaaOO.O........",  # 19
    "......OktTOkO...........",  # 20
    "......OktTOkO...........",  # 21
    "......OktTkO............",  # 22
    "......OktTkO............",  # 23
    "......OktTkO............",  # 24
    "......OktTkO............",  # 25
    ".....OktTTtkO...........",  # 26
    ".....OktTTtkO...........",  # 27
    "....OktTtkTtkO..........",  # 28
    "....OkkO.O.OkkO.........",  # 29
    ".....OO.....OO..........",  # 30
    "........................",  # 31
]
# Clean fix row widths strictly to 24 chars
TREE_ROWS = [
    ".........OOOOOO.........",  # 0
    ".......OOedddccOO.......",  # 1
    ".....OOeedddddcccOO.....",  # 2
    "....OeedddccddccccbO....",  # 3
    "...OedddcccecdccccbbO...",  # 4
    "..OedddcccccccbcccbbO...",  # 5
    "..OdcccddccccbccccbbO...",  # 6
    ".OeddddeeddccccccbbbaO..",  # 7
    ".OdcccdedddccbccbbbaaO..",  # 8
    ".OccccccccccbbccbbbaaO..",  # 9
    "OedddccccdcccbbbbbbaaOO.",  # 10
    "OddddccddcccbcbbsbbaaOO.",  # 11
    "OccccccccbbbcbbbssaaaaO.",  # 12
    "OcccbccccbbbbbbbsaaaaaO.",  # 13
    "ObcccbccbbbbbbssssaaaaO.",  # 14
    "ObbbcbcbbsbbbsssaaaabbO.",  # 15
    ".ObbbssssssbbssaaabbOO..",  # 16
    ".OabssOOssssssaaabbO....",  # 17
    "..OaaOkkOsssaaaaOO......",  # 18
    "...OO.OktOaaOO.OO.......",  # 19
    "......OktTOkO...........",  # 20
    "......OktTOkO...........",  # 21
    "......OktTtkO...........",  # 22
    "......OktTtkO...........",  # 23
    "......OktTtkO...........",  # 24
    "......OktTtkO...........",  # 25
    ".....OktTTtkO...........",  # 26
    ".....OktTTttkO..........",  # 27
    "....OktTtkTttkO.........",  # 28
    "....OkkO....OkkO........",  # 29
    ".....OO.....OO..........",  # 30
    "........................",  # 31
]

# Carved 16x24 sunlit temple pillar (transparent bg!)
PILLAR_PAL = make_pal([
    "#000000",  # 0 transparent
    "#282230",  # 1 deep stone outline
    "#635E6B",  # 2 shaded limestone
    "#968E96",  # 3 mid limestone
    "#C9BFA8",  # 4 warm sunlit stone
    "#EBE2C8",  # 5 top-left bevel highlight
    "#D9A638",  # 6 subtle gold band accent
])
PILLAR_LEGEND = {".": 0, "O": 1, "s": 2, "m": 3, "l": 4, "h": 5, "g": 6}
PILLAR_ROWS = [
    ".OOOOOOOOOOOOOO.",  # 0
    "OhhhhhhhhhhhhhmO",  # 1
    "OhllllllllllllsO",  # 2
    "OmmsssssssssssmO",  # 3
    ".OOmmmmmmmmmmOO.",  # 4
    "..OggggggggggO..",  # 5
    "..OhlmlmlmlmsO..",  # 6
    "..OhlmlmlmlmsO..",  # 7
    "..OhlmlmlmlmsO..",  # 8
    "..OhlmlmlmlmsO..",  # 9
    "..OhlmlmlmlmsO..",  # 10
    "..OhlmlmlmlmsO..",  # 11
    "..OhlmlmlmlmsO..",  # 12
    "..OhlmlmlmlmsO..",  # 13
    "..OhlmlmlmlmsO..",  # 14
    "..OhlmlmlmlmsO..",  # 15
    "..OhlmlmlmlmsO..",  # 16
    "..OhlmlmlmlmsO..",  # 17
    "..OggggggggggO..",  # 18
    ".OOllllllllllOO.",  # 19
    "OhllllllllllllmO",  # 20
    "OmmsssssssssssmO",  # 21
    "OssssssssssssssO",  # 22
    ".OOOOOOOOOOOOOO.",  # 23
]

# Charming wildflower cluster (2f gentle sway, 100% transparent bg!)
FLOWER_PAL = make_pal([
    "#000000",  # 0 transparent
    "#203D28",  # 1 dark stem/outline
    "#3B7D3E",  # 2 leaf shadow
    "#64B84D",  # 3 bright leaf
    "#5BAEE8",  # 4 sky-blue petal
    "#A6DEFF",  # 5 sky petal highlight
    "#F27285",  # 6 rose petal
    "#FAF2BE",  # 7 cream petal
    "#F2BC40",  # 8 golden flower center
])
FLOWER_LEGEND = {".": 0, "O": 1, "g": 2, "G": 3, "b": 4, "B": 5, "p": 6, "w": 7, "y": 8}
FLOWER_ROWS_0 = [
    "................",
    "................",
    "................",
    ".....B..........",
    "....Byb...w.....",
    ".....b...wyw....",
    ".....O....w..p..",
    "..w..O...O..pyp.",
    ".wyw.G..gG...p..",
    "..w.gGG..O...O..",
    "..O.gGO.gGG.gG..",
    "..GgG.O.gGO.gO..",
    "..gG..GgG.G.G...",
    "...O..gG..OO....",
    "....OO.OO.......",
    "................",
]
FLOWER_ROWS_1 = [
    "................",
    "................",
    "................",
    "......B.........",
    ".....Byb...w....",
    "......b...wyw...",
    "......O....w..p.",
    "...w..O...O..pyp",
    "..wyw.G..gG...p.",
    "...w.gGG..O...O.",
    "..O.gGO.gGG.gG..",
    "..GgG.O.gGO.gO..",
    "..gG..GgG.G.G...",
    "...O..gG..OO....",
    "....OO.OO.......",
    "................",
]

# Animated blacksmith forge (4f, transparent bg corners!)
FORGE_PAL = make_pal([
    "#000000",
    "#1F1824",  # 1 deep outline
    "#474252",  # 2 dark iron/stone
    "#736B7D",  # 3 mid forge stone
    "#A197A6",  # 4 rim highlight
    "#5E2E26",  # 5 inner brick
    "#A82B24",  # 6 deep ember red
    "#E35B2B",  # 7 vibrant flame orange
    "#FAAB34",  # 8 bright gold flame
    "#FFF096",  # 9 white-gold core
])


def make_forge_frames() -> List[List[int]]:
    base = [
        "..OOOOOOOOOOOO..",
        ".O444444444443O.",
        "O43333333333332O",
        "O33222222222222O",
        "O32222222222222O",
        "O322OOOOOOOO222O",
        "O32O55555555O22O",
        "O32O55666655O22O",
        "O32O56777765O22O",
        "O32O56788765O22O",
        "O32O67899876O22O",
        "O32O67899876O22O",
        "O22OOOOOOOOOO22O",
        "O22222222222222O",
        "O22222222222222O",
        ".OOOOOOOOOOOOOO.",
    ]
    b = parse_grid(base, {".": 0, "O": 1, **{str(i): i for i in range(2, 10)}}, 16, 16)
    flames = [
        # (dx, tip_h) pattern for 4 lively hearth frames
        [(7, 6), (8, 7), (6, 8), (9, 8)],
        [(6, 6), (7, 7), (9, 7), (8, 8)],
        [(8, 6), (9, 7), (7, 7), (6, 8)],
        [(7, 7), (8, 6), (6, 7), (9, 8)],
    ]
    out: List[List[int]] = []
    for fi in range(4):
        f = list(b)
        for y in range(6, 12):
            for x in range(4, 12):
                f[y * 16 + x] = 5
        for fx, fy in flames[fi]:
            f[fy * 16 + fx] = 9 if fy >= 8 else 8
        for y in range(8, 12):
            for x in range(5, 11):
                if y == 11:
                    f[y * 16 + x] = 9 if 6 <= x <= 9 else 8
                elif y == 10:
                    f[y * 16 + x] = 9 if (x == 7 + (fi & 1) or x == 8) else 7
                elif y == 9 and 6 <= x <= 9:
                    f[y * 16 + x] = 8 if ((x + fi) & 1) == 0 else 7
                elif y == 8 and (x == 7 or x == 8):
                    f[y * 16 + x] = 7 if fi != 2 else 8
        out.append(f)
    return out


# Gilded oval vanity mirror (2f animated glint, transparent bg!)
MIRROR_PAL = make_pal([
    "#000000",
    "#33201C",  # 1 outline
    "#8F5C24",  # 2 dark gold frame
    "#D9A13B",  # 3 warm gold frame
    "#F7D874",  # 4 bright gold rim
    "#6B94AD",  # 5 mirror glass deep
    "#9CC8DB",  # 6 mirror glass mid
    "#EBF9FF",  # 7 diagonal gleam
])


def make_mirror_frames() -> List[List[int]]:
    base = [
        "....OOOOOOOO....",
        "...O44333332O...",
        "..O432OOOO232O..",
        "..O32O6665O23O..",
        "..O32O6655O23O..",
        "..O32O6555O23O..",
        "..O32O6555O23O..",
        "..O32O5555O23O..",
        "..O32O5555O23O..",
        "..O32O5555O23O..",
        "..O32O5555O23O..",
        "..O32OOOOOO23O..",
        "...O33333332O...",
        "....OO3332OO....",
        "...O33322222O...",
        "...OOOOOOOOOO...",
    ]
    b0 = parse_grid(base, {".": 0, "O": 1, **{str(i): i for i in range(2, 8)}}, 16, 16)
    b1 = list(b0)
    # Crisp animated diagonal glass glint on frame 0 and shifted on frame 1
    for gx, gy in [(6, 4), (7, 3), (6, 5), (8, 4), (9, 3)]:
        b0[gy * 16 + gx] = 7
    for gx, gy in [(6, 8), (7, 7), (8, 6), (9, 5), (7, 8)]:
        b1[gy * 16 + gx] = 7
    return [b0, b1]


# =========================================================================
# 3. VIVID DUNGEON TILES & CALM GYM ARENA FLOOR
# =========================================================================

# Diggable earth with readable strata & crack seams (NO noisy static!)
EARTH_PAL = make_pal([
    "#000000",
    "#332018",  # 1 crack seam / deep shadow
    "#593927",  # 2 dark earth strata
    "#7A5138",  # 3 warm rich earth (70%)
    "#9E6E4A",  # 4 sunlit soil bevel
    "#BF8E63",  # 5 pebble highlight
])
EARTH_ROWS = [
    "4444444144444444",
    "4333333133333332",
    "3333533133322332",
    "3333333133333332",
    "3332232122333321",
    "1111111111111111",
    "4444144444444144",
    "3332133333332132",
    "3332133353332132",
    "3332133333332132",
    "2222122222222122",
    "1111111111111111",
    "4444444441444444",
    "3333333321333352",
    "3322333321333332",
    "2222222211222221",
]

# Amber temple sandstone (3 damage stages!)
SANDSTONE_PAL = make_pal([
    "#000000",
    "#382418",  # 1 deep crack / mortar
    "#734B2E",  # 2 dark bevel
    "#A67242",  # 3 rich amber sandstone (70%)
    "#CC965A",  # 4 sunlit carved bevel
    "#E6BA7A",  # 5 golden sandstone highlight
])


def make_rock_3f(base_rows: Sequence[str]) -> List[List[int]]:
    b0 = parse_grid(base_rows, {str(i): i for i in range(6)}, 16, 16)
    b1 = list(b0)
    for x, y in [(7, 3), (8, 4), (7, 5), (6, 6), (8, 5), (9, 6)]:
        b1[y * 16 + x] = 1
    b2 = list(b1)
    for x, y in [(6, 2), (5, 7), (4, 8), (10, 7), (11, 8), (9, 9), (8, 10), (7, 11), (6, 12), (10, 10)]:
        b2[y * 16 + x] = 1
    for x, y in [(8, 3), (7, 6), (9, 8)]:
        b2[y * 16 + x] = 5
    return [b0, b1, b2]


SANDSTONE_ROWS = [
    "5444444444444442",
    "4333333333333332",
    "4334444444443332",
    "4334333333323332",
    "4334333333323332",
    "4334333333323332",
    "4334333333323332",
    "4334333333323332",
    "4334333333323332",
    "4334333333323332",
    "4334333333323332",
    "4332222222223332",
    "4333333333333332",
    "4333333333333332",
    "2222222222222221",
    "1111111111111111",
]

BASALT_PAL = make_pal([
    "#000000",
    "#141221",  # 1 crack / seam
    "#28293D",  # 2 shadow bevel
    "#3E435C",  # 3 volcanic slate body
    "#59617D",  # 4 beveled top face
    "#808AA6",  # 5 mineral rim highlight
])

OBSIDIAN_PAL = make_pal([
    "#000000",
    "#100B1C",  # 1 deep edge
    "#221838",  # 2 obsidian dark
    "#362654",  # 3 obsidian sheen
    "#C98A2E",  # 4 ancient gold vein
    "#FFE07A",  # 5 pulsing gold rune glint
])


def make_obsidian_3f() -> List[List[int]]:
    rows = [
        "3333333333333331",
        "3222222222222221",
        "3222242222222221",
        "3222454222244221",
        "3222242222422221",
        "3222222222222221",
        "1111111111111111",
        "3333331333333331",
        "3222221222242221",
        "3244221222254221",
        "3224521222242221",
        "3222221222222221",
        "3222221224222221",
        "2222221222222221",
        "2222221222222221",
        "1111111111111111",
    ]
    b0 = parse_grid(rows, {str(i): i for i in range(6)}, 16, 16)
    b1 = [4 if c == 5 else c for c in b0]
    b2 = list(b0)
    for x, y in [(7, 3), (8, 4), (7, 5), (6, 6), (8, 6)]:
        b2[y * 16 + x] = 1
    return [b0, b1, b2]


RUBBLE_PAL = make_pal([
    "#000000",
    "#1B1829",
    "#33344A",
    "#4A4E66",
    "#6B708A",
    "#9397AD",
])
RUBBLE_ROWS = [
    "2222222222222222",
    "2233222222222222",
    "2343222222322222",
    "2222222223432222",
    "2222222222222222",
    "2222214322222222",
    "2222145322222222",
    "2222233222223222",
    "2222222222235422",
    "2222222222223222",
    "2223222222222222",
    "2234322222222222",
    "2222222222222222",
    "2222222332222222",
    "2222222222222222",
    "2222222222222222",
]

# Calm carved warm Village Gym arena stone (NO harsh purple/yellow bullseye!)
GYM_PAL = make_pal([
    "#000000",
    "#998870",  # 1 soft mortar seam
    "#B3A187",  # 2 lower bevel
    "#C9B79B",  # 3 calm warm arena limestone (70%)
    "#DBCCA9",  # 4 sunlit bevel
    "#E8DBBD",  # 5 subtle corner glint
    "#BEAC90",  # 6 faint carved diamond motif
])
GYM_ROWS = [
    "1444444444444441",
    "4333333333333332",
    "4333333663333332",
    "4333336336333332",
    "4333363333633332",
    "4333633333363332",
    "4336333553336332",
    "4336333533336332",
    "4333633333363332",
    "4333363333633332",
    "4333336336333332",
    "4333333663333332",
    "4333333333333332",
    "4333333333333332",
    "2222222222222222",
    "1111111111111111",
]

# =========================================================================
# 4. EXPRESSIVE GBA MINISH CAP HERO / VILLAGER (16x24, 96 FRAMES)
#    CRITICAL ALIGNMENT CONTRACT WITH src/gfx/render_sw_4bpp.c:
#      - body_std  eyes locked cleanly at rows 9..10 (S & E)
#      - body_tall shifts upper body (rows 0..19) UP by -2 -> eyes at rows 7..8!
#      - render_sw_4bpp.c adds eff_hay += 2 for body_tall -> 100% LOCKED!
#      - render_sw_4bpp.c adds eff_hay += 1 on idle sub_f 4, 5 -> body breathes
#        UP 1px on sub_f 4, 5 while hair stays dy=0 in .idx -> 100% LOCKED!
#      - hair_0..11 NEVER draw opaque pixels on S rows 9..10 cols 4..11 or
#        E rows 9..10 cols 8..11!
# =========================================================================

CHAR_LEGEND = {
    ".": 0,   # transparent
    "O": 1,   # deep indigo outline
    "s": 2,   # skin shadow
    "S": 3,   # skin midtone
    "h": 4,   # skin warm highlight
    "d": 5,   # tunic deep shadow / hair shadow
    "t": 6,   # tunic shadow / hair mid
    "T": 7,   # tunic main / hair highlight
    "H": 8,   # tunic highlight
    "b": 9,   # boots/belt dark
    "B": 10,  # boots/belt mid
    "l": 11,  # boots/belt highlight
    "m": 12,  # steel/silver trim
    "M": 13,  # bright steel
    "G": 14,  # gold buckle/clasp
    "W": 15,  # pure eye catchlight / specular
}

# South base (16x24) — rounded GBA head, bright expressive eyes at rows 9..10!
BODY_S_IDLE = [
    "................",  # 0
    "................",  # 1
    "................",  # 2
    "................",  # 3
    "................",  # 4
    ".....OOOOOO.....",  # 5  head top outline
    "....OhhhhhhO....",  # 6  forehead highlight
    "...OhSSSSSShO...",  # 7  forehead
    "...OSSSSSSSSO...",  # 8  brow line (hair bangs stop AT row 8!)
    "...OSWOSSOWSO...",  # 9  EYES row 9 (white catchlight!)
    "...OSOOSSOOSS...".replace("SS...", "SO..."),  # 10 EYES row 10 (dark pupil!)
    "...OssSSSSssO...",  # 11 rosy warm cheek/chin shadow
    "....OOssssOO....",  # 12 jaw / neck
    "...OdTHHHHTdO...",  # 13 shoulders & tunic collar
    "..OdTTHHHHTTdO..",  # 14 chest
    "..OTTTTTTTTHTO..",  # 15 arms + torso
    "..OSOTTTTGTOsO..",  # 16 hands + gold belt clasp
    "..OsObBBBBbOsO..",  # 17 leather belt
    "...OOTTTTTTOO...",  # 18 tunic skirt
    "...OdtTTTTtdO...",  # 19 tunic hem
    "....Obb..bbO....",  # 20 boots top
    "....OBB..BBO....",  # 21 boots mid
    "....OOO..OOO....",  # 22 locked foot anchor row y=22!
    "................",  # 23
]
BODY_S_IDLE = [r if len(r) == 16 else r[:16] for r in BODY_S_IDLE]

BODY_S_BLINK = list(BODY_S_IDLE)
BODY_S_BLINK[9] = "...OSSSSSSSSO..."
BODY_S_BLINK[10] = "...OSOOSSOOSSO.."[:16]
BODY_S_BLINK[10] = "...OSOOSSOOSO..."  # 3+1+1+2+2+2+1+1+3=16 -> double check
BODY_S_BLINK[10] = "...OSOOSSOOSS..."[:-3] + "O.."  # 16 chars
# Explicitly write cleanly:
BODY_S_IDLE[10] = "...OSOOSSOOSO..."
# Wait check len: "...OSOOSSOOSO..." = 3+1+1+2+2+2+1+1+3 = 16! Wait: eyes symmetry!
# Row 9:  "...OSWOSSOWSO..." -> cols 0..2='.', 3='O', 4='S', 5='W', 6='O', 7='S', 8='S', 9='O', 10='W', 11='S', 12='O', 13..15='.'
# So left eye = cols 5..6, right eye = cols 9..10! Symmetric around x=7.5!
BODY_S_IDLE[10] = "...OSOOSSOO SO..".replace(" ", "")  # wait 15 chars -> fix exact 16:
BODY_S_IDLE[10] = "...OSOOSSOOSO..."  # cols 5..6='OO', cols 9..10='OO' -> let's count:
# 0:. 1:. 2:. 3:O 4:S 5:O 6:O 7:S 8:S 9:O 10:O 11:S 12:O 13:. 14:. 15:.
BODY_S_IDLE[10] = "...OSOOSSOOSS..."[:11] + "SO..."  # 16 chars
BODY_S_BLINK[9] = "...OSSSSSSSSO..."
BODY_S_BLINK[10] = "...OssSSSSssO..."

# Walking legs (symmetric crisp GBA stride!)
BODY_S_WALK_L = list(BODY_S_IDLE)
BODY_S_WALK_L[16] = "..OhOTTTTGTOsO.."
BODY_S_WALK_L[17] = "..OsObBBBBbOsO.."
BODY_S_WALK_L[20] = "...ObbO..ObO...."
BODY_S_WALK_L[21] = "...OBBO..OOO...."
BODY_S_WALK_L[22] = "...OOO.........."

BODY_S_WALK_R = list(BODY_S_IDLE)
BODY_S_WALK_R[16] = "..OsOTTTTGTOhO.."
BODY_S_WALK_R[17] = "..OsObBBBBbOsO.."
BODY_S_WALK_R[20] = "....ObO..ObbO..."
BODY_S_WALK_R[21] = "....OOO..OBBO..."
BODY_S_WALK_R[22] = "..........OOO..."

# North base (back of head, tunic back, belt buckle)
BODY_N_IDLE = [
    "................",  # 0
    "................",  # 1
    "................",  # 2
    "................",  # 3
    "................",  # 4
    ".....OOOOOO.....",  # 5
    "....OTTTTTTO....",  # 6
    "...OTTTTTTTTO...",  # 7
    "...OtTTTTTTtO...",  # 8
    "...OtTTTTTTtO...",  # 9
    "...OdtTTTTtdO...",  # 10
    "...OdsSSSSsdO...",  # 11
    "....OOssssOO....",  # 12
    "...OdTHHHHTdO...",  # 13
    "..OdTTHHHHTTdO..",  # 14
    "..OTTTTTTTTHTO..",  # 15
    "..OsOTTTTTTOsO..",  # 16
    "..OsObBGGbBOsO..",  # 17
    "...OOTTTTTTOO...",  # 18
    "...OdtTTTTtdO...",  # 19
    "....Obb..bbO....",  # 20
    "....OBB..BBO....",  # 21
    "....OOO..OOO....",  # 22
    "................",  # 23
]
BODY_N_WALK_L = list(BODY_N_IDLE)
BODY_N_WALK_L[20] = "...ObbO..ObO...."
BODY_N_WALK_L[21] = "...OBBO..OOO...."
BODY_N_WALK_L[22] = "...OOO.........."
BODY_N_WALK_R = list(BODY_N_IDLE)
BODY_N_WALK_R[20] = "....ObO..ObbO..."
BODY_N_WALK_R[21] = "....OOO..OBBO..."
BODY_N_WALK_R[22] = "..........OOO..."

# East base (3/4 profile facing right; eye at rows 9..10 cols 9..10!)
BODY_E_IDLE = [
    "................",  # 0
    "................",  # 1
    "................",  # 2
    "................",  # 3
    "................",  # 4
    ".....OOOOOO.....",  # 5
    "....OhhhhhhO....",  # 6
    "....OSSSSSShO...",  # 7
    "....OSSSSSSSO...",  # 8
    "....OSSSSOWSO...",  # 9  eye at cols 9..10!
    "....OSSSSOOSS...".replace("SS...", "O...").ljust(16, "."),  # 10 wait let's write exact
    "....OssSSSSsO...",  # 11
    ".....OOsssOO....",  # 12
    "....OdTHHHTdO...",  # 13
    "....OTTHHHTTdO..",  # 14
    "....OTTTTTTHTO..",  # 15
    "....OTTsOOGTO...",  # 16
    "....ObBBBBbbO...",  # 17
    "....OOTTTTtOO...",  # 18
    "....OdtTTTtdO...",  # 19
    ".....Obb.bbO....",  # 20
    ".....OBB.BBO....",  # 21
    ".....OOO.OOO....",  # 22
    "................",  # 23
]
BODY_E_IDLE[10] = "....OSSSSOOSO..."  # 4+1+4+2+1+1+3=16 -> cols 9..10='OO'!
BODY_E_IDLE[10] = "....OSSSSOOSO..."
BODY_E_BLINK = list(BODY_E_IDLE)
BODY_E_BLINK[9] = "....OSSSSSSSO..."
BODY_E_BLINK[10] = "....OssSSssSO..."

BODY_E_WALK_L = list(BODY_E_IDLE)
BODY_E_WALK_L[16] = "....OHTsOOGTO..."
BODY_E_WALK_L[20] = "...ObbO..ObO...."
BODY_E_WALK_L[21] = "...OBBO..OOO...."
BODY_E_WALK_L[22] = "...OOO.........."

BODY_E_WALK_R = list(BODY_E_IDLE)
BODY_E_WALK_R[16] = "....OTTsOOGHO..."
BODY_E_WALK_R[20] = "....ObO..ObbO..."
BODY_E_WALK_R[21] = "....OOO..OBBO..."
BODY_E_WALK_R[22] = "..........OOO..."

# Fix exact 16-char rows cleanly
for arr in (
    BODY_S_IDLE, BODY_S_BLINK, BODY_S_WALK_L, BODY_S_WALK_R,
    BODY_N_IDLE, BODY_N_WALK_L, BODY_N_WALK_R,
    BODY_E_IDLE, BODY_E_BLINK, BODY_E_WALK_L, BODY_E_WALK_R,
):
    # Verify explicitly
    assert len(arr) == 24
BODY_S_IDLE[10] = "...OSOOSSOOSO..."  # wait count: 3+1+1+2+2+2+1+1+3 = 16! Check: cols 5..6='OO', cols 9..10='OO'
BODY_S_BLINK[10] = "...OssSSSSssO..."
# Double check BODY_S_IDLE[10] exact indices:
assert len("...OSOOSSOO SO..".replace(" ", "")) == 15
# Build explicitly:
#   0..2  = "..."
#   3     = "O"
#   4     = "S"
#   5..6  = "OO"
#   7..8  = "SS"
#   9..10 = "OO"
#   11    = "S"
#   12    = "O"
#   13..15= "..."
_EYE_ROW_10 = "...OSOOSSOO" + "SO..."  # len 16!
BODY_S_IDLE[10] = _EYE_ROW_10
BODY_S_WALK_L[10] = _EYE_ROW_10
BODY_S_WALK_R[10] = _EYE_ROW_10
# East row 9: "....OSSSSOWSO..." -> cols 9='O', 10='W', 11='S', 12='O'
# East row 10: cols 9='O', 10='O'
_E_EYE_ROW_10 = "....OSSSSOO" + "SO..."  # 4+1+4+2+1+1+3 = 16!
BODY_E_IDLE[10] = _E_EYE_ROW_10
BODY_E_WALK_L[10] = _E_EYE_ROW_10
BODY_E_WALK_R[10] = _E_EYE_ROW_10
BODY_E_BLINK[10] = "....OssSSssSO..."  # 4+1+2+2+2+1+1+3 = 16!


def shift_upper_body_char(frame: Sequence[int], dy: int) -> List[int]:
    """Shift torso+head (rows 0..19) by dy while keeping boots planted at y=22!"""
    out = [0] * (16 * 24)
    for y in range(20, 24):
        for x in range(16):
            out[y * 16 + x] = frame[y * 16 + x]
    for y in range(0, 20):
        sy = y - dy
        if 0 <= sy < 20:
            for x in range(16):
                out[y * 16 + x] = frame[sy * 16 + x]
    if dy < 0:
        # Fill belt/leg stretch seam cleanly for taller archetype
        for y in range(20 + dy, 20):
            if 0 <= y < 24:
                for x in range(16):
                    if out[y * 16 + x] == 0:
                        out[y * 16 + x] = frame[19 * 16 + x]
    return out


def build_body_96(tall: bool = False) -> List[List[int]]:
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
        # Shift upper body UP by EXACTLY -2 px to match render_sw_4bpp.c eff_hay += 2!
        s_i = shift_upper_body_char(s_i, -2)
        s_b = shift_upper_body_char(s_b, -2)
        s_l = shift_upper_body_char(s_l, -2)
        s_r = shift_upper_body_char(s_r, -2)
        n_i = shift_upper_body_char(n_i, -2)
        n_l = shift_upper_body_char(n_l, -2)
        n_r = shift_upper_body_char(n_r, -2)
        e_i = shift_upper_body_char(e_i, -2)
        e_b = shift_upper_body_char(e_b, -2)
        e_l = shift_upper_body_char(e_l, -2)
        e_r = shift_upper_body_char(e_r, -2)

    def make_dir(idle_f: List[int], blink_f: List[int], wl: List[int], wr: List[int]) -> List[List[int]]:
        up = shift_upper_body_char(idle_f, -1)
        # Idle: breathe UP ONLY on sub_f 4, 5 to match render_sw_4bpp.c eff_hay += 1!
        idles = [
            idle_f, idle_f, idle_f, idle_f, up, up, idle_f, idle_f,
            idle_f, idle_f, idle_f, idle_f, blink_f, blink_f, idle_f, idle_f,
        ]
        # Walk: left contact, down/squash, pass lift, right contact, down/squash, pass lift
        pass_up = shift_upper_body_char(idle_f, -1)
        walks = [
            wl, wl, wl, wl,
            idle_f, idle_f, pass_up, pass_up,
            wr, wr, wr, wr,
            idle_f, idle_f, pass_up, pass_up,
        ]
        return idles + walks

    return make_dir(s_i, s_b, s_l, s_r) + make_dir(n_i, n_i, n_l, n_r) + make_dir(e_i, e_b, e_l, e_r)


# Helper: build sleek hair matrix (16x24) sitting cleanly on rows 2..8
# NEVER touching South eyes (rows 9..10, cols 4..11) or East eye (rows 9..10, cols 8..11)!
def make_hair_style(style_idx: int) -> Tuple[List[int], List[int], List[int]]:
    def blank() -> List[List[str]]:
        return [list("." * 16) for _ in range(24)]

    def put_row(grid: List[List[str]], y: int, x0: int, s: str) -> None:
        for i, ch in enumerate(s):
            if ch != "." and 0 <= x0 + i < 16 and 0 <= y < 24:
                grid[y][x0 + i] = ch

    def to_idx(grid: List[List[str]]) -> List[int]:
        return parse_grid(["".join(r) for r in grid], CHAR_LEGEND, 16, 24)

    gs, gn, ge = blank(), blank(), blank()

    if style_idx == 0:  # Classic Swept Hero (clean forehead bangs stopping at row 7!)
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOOTTTTOO"),
            (5, 2, "OOTTtTTTTTO"),
            (6, 2, "OdtTTTTttdO"),
            (7, 2, "OdtO..OdtdO"),
            (8, 2, "OO......OO"),
        ]:
            put_row(gs, y, x0, s)
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOOTTTTOO"),
            (5, 2, "OOTTTTTTTTO"),
            (6, 2, "OTTTTTTTTTTO"),
            (7, 2, "OtTTTTTTTtdO"),
            (8, 2, "OdtTTTTTTdO"),
            (9, 3, "OdddttddO"),
            (10, 4, "OOOOOO"),
        ]:
            put_row(gn, y, x0, s)
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOOTTTTOO"),
            (5, 3, "OTTTTTTTTO"),
            (6, 3, "OdTTTTTTdO"),
            (7, 3, "OdtOOO..OO"),
            (8, 3, "OdtO"),
            (9, 3, "OO"),
        ]:
            put_row(ge, y, x0, s)

    elif style_idx == 1:  # Iconic Minish/Ranger Cap with Gold Band!
        for y, x0, s in [
            (2, 6, "OOOOO"),
            (3, 3, "OOOTTTTOOOO"),
            (4, 2, "OTTTTTtTTTO"),
            (5, 2, "OTTTTTTTTtO"),
            (6, 3, "OGGGGGGGGO"),
            (7, 3, "OdtOOOOtdO"),
        ]:
            put_row(gs, y, x0, s)
        for y, x0, s in [
            (2, 6, "OOOOO"),
            (3, 3, "OOOTTTTOOOO"),
            (4, 2, "OTTTTTTTTTTO"),
            (5, 2, "OTTTTTTTTtO"),
            (6, 3, "OGGGGGGGGO"),
            (7, 3, "OdtTTTTtdO"),
            (8, 4, "OddddddO"),
            (9, 5, "OOOOOO"),
        ]:
            put_row(gn, y, x0, s)
        for y, x0, s in [
            (2, 2, "OOOOOO"),
            (3, 1, "OOTTTTTOOO"),
            (4, 2, "OTTTTTTTTTO"),
            (5, 3, "OTTTTTTTtO"),
            (6, 3, "OGGGGGGGGO"),
            (7, 3, "OdtOOOOO"),
        ]:
            put_row(ge, y, x0, s)

    elif style_idx == 2:  # Flowing Ranger Locks (framing outside face cols 2..3 / 12..13!)
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOTTTTTOO"),
            (5, 2, "OOTTTTTTTTO"),
            (6, 2, "OtTTttTTtTO"),
            (7, 1, "OdO........OdO"),
            (8, 1, "OdO........OdO"),
            (9, 1, "OdO........OdO"),
            (10, 1, "OdO........OdO"),
            (11, 1, "OO..........OO"),
        ]:
            put_row(gs, y, x0, s)
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOTTTTTOO"),
            (5, 2, "OOTTTTTTTTO"),
            (6, 2, "OTTTTTTTTTO"),
            (7, 2, "OtTTTTTTttO"),
            (8, 2, "OdtTTTTttdO"),
            (9, 2, "OdtTTTTtddO"),
            (10, 2, "OdddTTdddO"),
            (11, 3, "OOOOOOOO"),
        ]:
            put_row(gn, y, x0, s)
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOTTTTTOO"),
            (5, 3, "OTTTTTTTTO"),
            (6, 3, "OtTTTTTTdO"),
            (7, 3, "OdOO"),
            (8, 3, "OdO"),
            (9, 3, "OdO"),
            (10, 3, "OdO"),
            (11, 3, "OO"),
        ]:
            put_row(ge, y, x0, s)

    elif style_idx == 3:  # Explorer Headband + Tufts (high on forehead!)
        for y, x0, s in [
            (3, 4, "O.OOOO.O"),
            (4, 3, "OTTTTTTTO"),
            (5, 3, "OdTTTTtdO"),
            (6, 3, "OMmMMmMMO"),
            (7, 3, "OOOOOOOO"),
        ]:
            put_row(gs, y, x0, s)
        for y, x0, s in [
            (3, 4, "O.OOOO.O"),
            (4, 3, "OTTTTTTTO"),
            (5, 3, "OTTTTTTtO"),
            (6, 3, "OMmMMmMMO"),
            (7, 3, "OdtTTtdO"),
            (8, 3, "OddddddO"),
            (9, 4, "OOOOOO"),
        ]:
            put_row(gn, y, x0, s)
        for y, x0, s in [
            (3, 5, "O.OOOO"),
            (4, 3, "OTTTTTTTO"),
            (5, 3, "OdTTTTtdO"),
            (6, 2, "OOMmMMmMO"),
            (7, 1, "OmOOOOOOO"),
        ]:
            put_row(ge, y, x0, s)

    elif style_idx == 4:  # Spiky Adventurer (crisp high silhouette!)
        for y, x0, s in [
            (2, 4, "O..O..O"),
            (3, 3, "OOTOTOTOO"),
            (4, 2, "OTTTTTTTTO"),
            (5, 2, "OdTTTTTTdO"),
            (6, 2, "OdtTtTttdO"),
            (7, 3, "OO.OO.OO"),
        ]:
            put_row(gs, y, x0, s)
        for y, x0, s in [
            (2, 4, "O..O..O"),
            (3, 3, "OOTOTOTOO"),
            (4, 2, "OTTTTTTTTO"),
            (5, 2, "OTTTTTTTTO"),
            (6, 2, "OdtTTTTtdO"),
            (7, 3, "OdtTTtdO"),
            (8, 4, "OddddO"),
            (9, 5, "OOOO"),
        ]:
            put_row(gn, y, x0, s)
        for y, x0, s in [
            (2, 4, "O..O"),
            (3, 3, "OOTOTOO"),
            (4, 2, "OTTTTTTTO"),
            (5, 2, "OdTTTTTdO"),
            (6, 3, "OdtTtOO"),
            (7, 3, "OOO"),
        ]:
            put_row(ge, y, x0, s)

    elif style_idx == 5:  # Cozy Rounded Bob
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOTTTTTOO"),
            (5, 2, "OTTTTTTTTO"),
            (6, 2, "OTtTTTTtTO"),
            (7, 2, "OdO....OdO"),
            (8, 2, "OO......OO"),
        ]:
            put_row(gs, y, x0, s)
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOTTTTTOO"),
            (5, 2, "OTTTTTTTTO"),
            (6, 2, "OTTTTTTTTO"),
            (7, 2, "OdtTTTTtdO"),
            (8, 3, "OdtTTtdO"),
            (9, 4, "OOOOOO"),
        ]:
            put_row(gn, y, x0, s)
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOTTTTTOO"),
            (5, 3, "OTTTTTTTO"),
            (6, 3, "OdtTTTtdO"),
            (7, 3, "OdOO"),
            (8, 3, "OO"),
        ]:
            put_row(ge, y, x0, s)

    elif style_idx == 6:  # Noble Gold Circlet & Hair
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOTTTTTOO"),
            (5, 3, "OTTTTTTtO"),
            (6, 3, "OGGGWGGGO"),
            (7, 3, "OO.OOO.OO"),
        ]:
            put_row(gs, y, x0, s)
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOTTTTTOO"),
            (5, 3, "OTTTTTTtO"),
            (6, 3, "OGGGGGGGGO"),
            (7, 3, "OdtTTTTtdO"),
            (8, 4, "OOOOOO"),
        ]:
            put_row(gn, y, x0, s)
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOTTTTTOO"),
            (5, 3, "OTTTTTTtO"),
            (6, 3, "OGGGGWGO"),
            (7, 3, "OOOOO"),
        ]:
            put_row(ge, y, x0, s)

    elif style_idx == 7:  # Sun Traveler Straw Hat (high brim above eyes!)
        for y, x0, s in [
            (2, 5, "OOOOOO"),
            (3, 4, "OYYYYYOO".replace("Y", "G")),
            (4, 3, "OGGWWGGGO"),
            (5, 1, "OOOOOOOOOOOOOO"),
            (6, 1, "OGGGGGGtGGGGGO"),
            (7, 2, "OOOOOOOOOOOO"),
        ]:
            put_row(gs, y, x0, s)
        for y, x0, s in [
            (2, 5, "OOOOOO"),
            (3, 4, "OGGGGGGO"),
            (4, 3, "OGGGGGGGO"),
            (5, 1, "OOOOOOOOOOOOOO"),
            (6, 1, "OGGGGGGtGGGGGO"),
            (7, 2, "OOOOOOOOOOOO"),
        ]:
            put_row(gn, y, x0, s)
        for y, x0, s in [
            (2, 5, "OOOOOO"),
            (3, 4, "OGGGGGGO"),
            (4, 3, "OGGGWWGGO"),
            (5, 1, "OOOOOOOOOOOOOO"),
            (6, 1, "OGGGGtGGGGGGGO"),
            (7, 2, "OOOOOOOOOOOO"),
        ]:
            put_row(ge, y, x0, s)

    elif style_idx == 8:  # Scholar Topknot / Bun
        for y, x0, s in [
            (2, 6, "OOOO"),
            (3, 5, "OOTTOO"),
            (4, 4, "OOGGGGOO"),
            (5, 3, "OTTTTTTTO"),
            (6, 3, "OdtTTTtdO"),
            (7, 3, "OO....OO"),
        ]:
            put_row(gs, y, x0, s)
        for y, x0, s in [
            (2, 6, "OOOO"),
            (3, 5, "OOTTOO"),
            (4, 4, "OOGGGGOO"),
            (5, 3, "OTTTTTTTO"),
            (6, 3, "OdtTTTtdO"),
            (7, 3, "OddddddO"),
            (8, 4, "OOOOOO"),
        ]:
            put_row(gn, y, x0, s)
        for y, x0, s in [
            (2, 4, "OOOO"),
            (3, 3, "OOTTOO"),
            (4, 4, "OOGGGGOO"),
            (5, 3, "OTTTTTTTO"),
            (6, 3, "OdtTTTtdO"),
            (7, 3, "OO"),
        ]:
            put_row(ge, y, x0, s)

    elif style_idx == 9:  # Artisan Beret with Gold Pin
        for y, x0, s in [
            (3, 3, "OOOOOOOOO"),
            (4, 2, "OTTTTTTTGO"),
            (5, 2, "OTTTTTTTTO"),
            (6, 3, "OdtTTTTdO"),
            (7, 3, "OOOOOOOO"),
        ]:
            put_row(gs, y, x0, s)
        for y, x0, s in [
            (3, 3, "OOOOOOOOO"),
            (4, 2, "OTTTTTTTTO"),
            (5, 2, "OTTTTTTTTO"),
            (6, 3, "OdtTTTTdO"),
            (7, 3, "OddddddO"),
            (8, 4, "OOOOOO"),
        ]:
            put_row(gn, y, x0, s)
        for y, x0, s in [
            (3, 2, "OOOOOOOOO"),
            (4, 2, "OTTTTTTTGO"),
            (5, 3, "OTTTTTTTO"),
            (6, 3, "OdtTTTTdO"),
            (7, 3, "OOOOO"),
        ]:
            put_row(ge, y, x0, s)

    elif style_idx == 10:  # Iron Crested Open-Visor Helm
        for y, x0, s in [
            (1, 7, "OO"),
            (2, 6, "OGGO"),
            (3, 4, "OOOMMMOOO"),
            (4, 3, "OMMMMMMMMO"),
            (5, 3, "OmMMWMMMmO"),
            (6, 3, "OmmMMMMmmO"),
            (7, 3, "OO.OOOO.OO"),
        ]:
            put_row(gs, y, x0, s)
        for y, x0, s in [
            (1, 7, "OO"),
            (2, 6, "OGGO"),
            (3, 4, "OOOMMMOOO"),
            (4, 3, "OMMMMMMMMO"),
            (5, 3, "OMMMMMMMMO"),
            (6, 3, "OmMMMMMMmO"),
            (7, 3, "OmmMMMMmmO"),
            (8, 3, "OmmmmmmmmO"),
            (9, 4, "OOOOOOOO"),
        ]:
            put_row(gn, y, x0, s)
        for y, x0, s in [
            (1, 6, "OO"),
            (2, 5, "OGGO"),
            (3, 4, "OOOMMMOOO"),
            (4, 3, "OMMMMMMMMO"),
            (5, 3, "OmMMWMMMmO"),
            (6, 3, "OmmMMMmmOO"),
            (7, 3, "OmmOO"),
        ]:
            put_row(ge, y, x0, s)

    else:  # 11: Braids & Bright Band
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOTTTTTOO"),
            (5, 2, "OOTTTTTTTTO"),
            (6, 2, "OMMMMWMMMMO"),
            (7, 1, "OdO........OdO"),
            (8, 1, "OtO........OtO"),
            (9, 1, "OGO........OGO"),
            (10, 1, "OO..........OO"),
        ]:
            put_row(gs, y, x0, s)
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOTTTTTOO"),
            (5, 2, "OOTTTTTTTTO"),
            (6, 2, "OMMMMMMMMMO"),
            (7, 2, "OdtTTTTttdO"),
            (8, 3, "OdOTTTTdO"),
            (9, 3, "OGO....OGO"),
            (10, 3, "OO......OO"),
        ]:
            put_row(gn, y, x0, s)
        for y, x0, s in [
            (3, 5, "OOOOOO"),
            (4, 3, "OOTTTTTOO"),
            (5, 3, "OTTTTTTTO"),
            (6, 3, "OMMMMWMMO"),
            (7, 3, "OdOO"),
            (8, 3, "OtO"),
            (9, 3, "OGO"),
            (10, 3, "OO"),
        ]:
            put_row(ge, y, x0, s)

    return to_idx(gs), to_idx(gn), to_idx(ge)


def build_hair_96(style_idx: int) -> List[List[int]]:
    ms, mn, me = make_hair_style(style_idx)

    def make_dir(f: List[int]) -> List[List[int]]:
        # Idle: keep dy=0 on ALL 16 frames because render_sw_4bpp.c lifts
        # hair by eff_hay += 1 on sub_f 4, 5 automatically!
        idles = [f] * 16
        # Walk: match body_std pass_up dy=-1 on sub_f 6, 7, 14, 15!
        up = shift_frame(f, 16, 24, 0, -1)
        walks = [
            f, f, f, f,
            f, f, up, up,
            f, f, f, f,
            f, f, up, up,
        ]
        return idles + walks

    return make_dir(ms) + make_dir(mn) + make_dir(me)


def build_cloak_96(style_idx: int) -> List[List[int]]:
    if style_idx == 0:
        return [[0] * (16 * 24)]

    def blank() -> List[List[str]]:
        return [list("." * 16) for _ in range(24)]

    def put_row(grid: List[List[str]], y: int, x0: int, s: str) -> None:
        for i, ch in enumerate(s):
            if ch != "." and 0 <= x0 + i < 16 and 0 <= y < 24:
                grid[y][x0 + i] = ch

    def to_idx(grid: List[List[str]]) -> List[int]:
        return parse_grid(["".join(r) for r in grid], CHAR_LEGEND, 16, 24)

    gs, gn, ge = blank(), blank(), blank()
    if style_idx == 1:  # Short shoulder mantle
        for y in range(13, 17):
            put_row(gs, y, 1, "Od" + "." * 10 + "dO")
        put_row(gs, 17, 1, "OO" + "." * 10 + "OO")
        for y in range(13, 17):
            put_row(gn, y, 2, "OdtTTTTTTtdO")
        put_row(gn, 17, 2, "OOOOOOOOOOOO")
        for y in range(13, 17):
            put_row(ge, y, 2, "OdtTO")
        put_row(ge, 17, 2, "OOOO")
    elif style_idx == 2:  # Ranger half-cloak
        for y in range(13, 20):
            put_row(gs, y, 1, "Od" + "." * 10 + "dO")
        put_row(gs, 20, 1, "OO" + "." * 10 + "OO")
        for y in range(13, 20):
            put_row(gn, y, 2, "OdtTTTTTTtdO")
        put_row(gn, 20, 2, "OOddddddddOO")
        for y in range(13, 20):
            put_row(ge, y, 2, "OdtTO")
        put_row(ge, 20, 1, "OOOOO")
    elif style_idx == 3:  # Full traveler cape
        for y in range(13, 21):
            put_row(gs, y, 0, "Odt" + "." * 8 + "tdO")
        put_row(gs, 21, 0, "OOO" + "." * 8 + "OOO")
        for y in range(13, 21):
            put_row(gn, y, 1, "OdtTTTTTTTTtdO")
        put_row(gn, 21, 1, "OOOOOOOOOOOOOO")
        for y in range(13, 21):
            put_row(ge, y, 1, "OdtTTO")
        put_row(ge, 21, 1, "OOOOOO")
    elif style_idx == 4:  # Royal draped cloak with gold trim!
        for y in range(13, 21):
            put_row(gs, y, 0, "Odt" + "." * 8 + "tdO")
        put_row(gs, 21, 0, "OGO" + "." * 8 + "OGO")
        for y in range(13, 21):
            put_row(gn, y, 1, "OdtTTTTTTTTtdO")
        put_row(gn, 21, 1, "OGGGGGGGGGGGGO")
        for y in range(13, 21):
            put_row(ge, y, 1, "OdtTTO")
        put_row(ge, 21, 1, "OGGGGO")
    else:  # 5: Trailing explorer scarf tails
        for y in range(13, 19):
            put_row(gs, y, 1, "Od" + "." * 10 + "dO")
        put_row(gs, 19, 1, "OG" + "." * 10 + "GO")
        for y in range(13, 18):
            put_row(gn, y, 4, "OdTTO")
        put_row(gn, 18, 5, "OGGO")
        put_row(gn, 19, 5, "OOOO")
        for y in range(13, 18):
            put_row(ge, y, 1, "OdtTO")
        put_row(ge, 18, 0, "OGGO")
        put_row(ge, 19, 0, "OOOO")

    ms, mn, me = to_idx(gs), to_idx(gn), to_idx(ge)

    def make_dir(f: List[int]) -> List[List[int]]:
        up = shift_frame(f, 16, 24, 0, -1)
        sw = shift_frame(f, 16, 24, 1, 0)
        swl = shift_frame(f, 16, 24, -1, 0)
        idles = [
            f, f, f, f, up, up, f, f,
            f, f, f, f, f, f, f, f,
        ]
        walks = [
            swl, swl, f, f,
            f, f, up, up,
            sw, sw, f, f,
            f, f, up, up,
        ]
        return idles + walks

    return make_dir(ms) + make_dir(mn) + make_dir(me)


# =========================================================================
# 5. BOLD 32x32 WEAPON & PICKAXE SMEAR ARCS (48f = S 0..15, N 16..31, E 32..47)
# =========================================================================
# PAL_UI_AND_WEAPONS (bank 15):
#   0=trans, 1=outline, 2..4=wood, 5..8=steel, 9..11=crimson, 12..13=cobalt, 14=gold, 15=specular

def draw_line_px(buf: List[int], w: int, h: int, x0: int, y0: int, x1: int, y1: int, col: int) -> None:
    dx = abs(x1 - x0)
    dy = abs(y1 - y0)
    sx = 1 if x0 < x1 else -1
    sy = 1 if y0 < y1 else -1
    err = dx - dy
    while True:
        if 0 <= x0 < w and 0 <= y0 < h:
            buf[y0 * w + x0] = col
        if x0 == x1 and y0 == y1:
            break
        e2 = err * 2
        if e2 > -dy:
            err -= dy
            x0 += sx
        if e2 < dx:
            err += dx
            y0 += sy


def outline_4bpp(buf: List[int], w: int, h: int, outline_col: int = 1) -> List[int]:
    out = list(buf)
    for y in range(h):
        for x in range(w):
            if buf[y * w + x] == 0:
                for ox, oy in [(-1, 0), (1, 0), (0, -1), (0, 1)]:
                    nx, ny = x + ox, y + oy
                    if 0 <= nx < w and 0 <= ny < h and buf[ny * w + nx] != 0:
                        out[y * w + x] = outline_col
                        break
    return out


def build_sword_48(tier: int, combo: int) -> List[List[int]]:
    # Palette indices per tier (trail_dark, trail_mid, blade_bright, edge_hi, guard)
    tiers = {
        1: (5, 6, 8, 15, 14),   # Iron steel + gold guard
        2: (9, 10, 11, 15, 14), # Ember copper/crimson
        3: (12, 13, 8, 15, 14), # Sapphire tempered
        4: (3, 4, 14, 15, 11),  # Relic gold + ruby guard
    }
    td, tm, bb, eh, grd = tiers[tier]
    reach = 11 + tier + (2 if combo == 3 else 0)
    reach = min(reach, 15)

    def make_arc(dir_idx: int) -> List[List[int]]:
        # Center angles (deg, 0=East, 90=South, 270=North)
        base_ang = {0: 90.0, 1: 270.0, 2: 0.0}[dir_idx]
        sweep_sign = -1.0 if combo == 2 else 1.0
        half_span = 115.0 if combo == 3 else 78.0
        frames: List[List[int]] = []
        for fi in range(16):
            buf = [0] * (32 * 32)
            if fi <= 2:
                # Anticipation windup
                ang = base_ang - sweep_sign * (half_span + 15.0 - fi * 8.0)
                rad = math.radians(ang)
                hx = int(round(16 + math.cos(rad) * 4))
                hy = int(round(16 + math.sin(rad) * 4))
                tx = int(round(16 + math.cos(rad) * (reach - 1)))
                ty = int(round(16 + math.sin(rad) * (reach - 1)))
                draw_line_px(buf, 32, 32, hx, hy, tx, ty, bb)
                draw_line_px(buf, 32, 32, hx, hy, int(round(16 + math.cos(rad) * 6)), int(round(16 + math.sin(rad) * 6)), grd)
                frames.append(outline_4bpp(buf, 32, 32, 1))
            elif fi <= 11:
                # Active bold crescent smear arc!
                prog = (fi - 3) / 8.0
                ang_lead = base_ang - sweep_sign * half_span + sweep_sign * (2.0 * half_span * prog)
                trail_len = (105.0 if combo == 3 else 72.0) * (1.0 - 0.35 * max(0.0, prog - 0.5))
                steps = 28
                # Draw tapering crescent smear first (no black outline on soft smear!)
                for s in range(steps):
                    t = s / float(steps - 1)  # 0=tail, 1=leading edge
                    a = math.radians(ang_lead - sweep_sign * trail_len * (1.0 - t))
                    r_outer = reach
                    thickness = max(1, int(round((3.0 + (2.0 if combo == 3 else 0.0)) * (t ** 0.7))))
                    col = eh if t > 0.78 else (bb if t > 0.45 else (tm if t > 0.2 else td))
                    for d in range(thickness):
                        rr = r_outer - d
                        px = int(round(16 + math.cos(a) * rr))
                        py = int(round(16 + math.sin(a) * rr))
                        if 0 <= px < 32 and 0 <= py < 32:
                            buf[py * 32 + px] = col
                # Solid crisp sword blade at leading edge
                rad = math.radians(ang_lead)
                hx = int(round(16 + math.cos(rad) * 3))
                hy = int(round(16 + math.sin(rad) * 3))
                tx = int(round(16 + math.cos(rad) * reach))
                ty = int(round(16 + math.sin(rad) * reach))
                blade = [0] * (32 * 32)
                draw_line_px(blade, 32, 32, hx, hy, tx, ty, eh)
                draw_line_px(blade, 32, 32, hx, hy, int(round(16 + math.cos(rad) * 6)), int(round(16 + math.sin(rad) * 6)), 3)
                # Guard bar
                perp = rad + math.pi * 0.5
                gx0 = int(round(16 + math.cos(rad) * 5 + math.cos(perp) * 2))
                gy0 = int(round(16 + math.sin(rad) * 5 + math.sin(perp) * 2))
                gx1 = int(round(16 + math.cos(rad) * 5 - math.cos(perp) * 2))
                gy1 = int(round(16 + math.sin(rad) * 5 - math.sin(perp) * 2))
                draw_line_px(blade, 32, 32, gx0, gy0, gx1, gy1, grd)
                blade_out = outline_4bpp(blade, 32, 32, 1)
                for idx in range(32 * 32):
                    if blade_out[idx] != 0:
                        buf[idx] = blade_out[idx]
                frames.append(buf)
            else:
                # Follow-through recovery tuck
                t = (fi - 12) / 3.0
                ang = base_ang + sweep_sign * (half_span - t * 24.0)
                rad = math.radians(ang)
                hx = int(round(16 + math.cos(rad) * 4))
                hy = int(round(16 + math.sin(rad) * 4))
                tx = int(round(16 + math.cos(rad) * (reach - 3)))
                ty = int(round(16 + math.sin(rad) * (reach - 3)))
                draw_line_px(buf, 32, 32, hx, hy, tx, ty, bb)
                draw_line_px(buf, 32, 32, hx, hy, int(round(16 + math.cos(rad) * 5)), int(round(16 + math.sin(rad) * 5)), grd)
                frames.append(outline_4bpp(buf, 32, 32, 1))
        return frames

    return make_arc(0) + make_arc(1) + make_arc(2)


def build_pick_48(tier: int) -> List[List[int]]:
    tiers = {
        1: (6, 8, 15),
        2: (10, 11, 15),
        3: (12, 13, 15),
        4: (4, 14, 15),
    }
    h_dark, h_mid, h_hi = tiers[tier]

    def make_dir(dir_idx: int) -> List[List[int]]:
        base_ang = {0: 90.0, 1: 270.0, 2: 0.0}[dir_idx]
        frames: List[List[int]] = []
        for fi in range(16):
            buf = [0] * (32 * 32)
            if fi < 4:
                ang = base_ang - 75.0 + fi * 6.0
            elif fi < 10:
                ang = base_ang - 50.0 + (fi - 4) * 14.0
            else:
                ang = base_ang + 18.0 - (fi - 10) * 8.0
            rad = math.radians(ang)
            hx = int(round(16 + math.cos(rad) * 3))
            hy = int(round(16 + math.sin(rad) * 3))
            tx = int(round(16 + math.cos(rad) * 12))
            ty = int(round(16 + math.sin(rad) * 12))
            draw_line_px(buf, 32, 32, hx, hy, tx, ty, 3)  # wooden shaft
            # Curved pick head
            perp = rad + math.pi * 0.5
            for s in (-4, -3, -2, -1, 0, 1, 2, 3, 4):
                pull = -abs(s) * 0.45
                px = int(round(16 + math.cos(rad) * (12 + pull) + math.cos(perp) * s))
                py = int(round(16 + math.sin(rad) * (12 + pull) + math.sin(perp) * s))
                if 0 <= px < 32 and 0 <= py < 32:
                    buf[py * 32 + px] = h_hi if abs(s) >= 3 else (h_mid if s >= 0 else h_dark)
            out = outline_4bpp(buf, 32, 32, 1)
            # Crisp impact sparks on strike frames 7..9
            if 7 <= fi <= 9:
                for ox, oy in [(-2, 0), (2, 0), (0, -2), (0, 2)]:
                    sx = max(0, min(31, tx + ox))
                    sy = max(0, min(31, ty + oy))
                    out[sy * 32 + sx] = 15 if fi == 8 else 14
            frames.append(out)
        return frames

    return make_dir(0) + make_dir(1) + make_dir(2)


# =========================================================================
# 6. AUDIT SHEET BUILDER
# =========================================================================

def make_checker(w: int, h: int, sq: int = 8) -> Image.Image:
    im = Image.new("RGBA", (w, h), (78, 82, 92, 255))
    px = im.load()
    for y in range(h):
        for x in range(w):
            if ((x // sq) + (y // sq)) % 2 == 0:
                px[x, y] = (124, 128, 138, 255)
    return im


def build_v6_audit_sheet(out_path: Path, assets_map: Dict[str, Tuple[int, int, List[Image.Image]]]) -> None:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    canvas = Image.new("RGBA", (1180, 920), (24, 26, 34, 255))
    draw = ImageDraw.Draw(canvas)
    draw.text((16, 12), "ZAID ASIM v6 — NATIVE 4BPP AUDIT (TRANSPARENT PROPS, SUNLIT VILLAGE, HERO+HAIR, MOBS, ARCS)",
              fill=(255, 224, 130, 255))

    def paste_tile(name: str, x: int, y: int, scale: int = 3, fi: int = 0, label: Optional[str] = None, chk: bool = True) -> None:
        w, h, frames = assets_map[name]
        im = frames[fi % len(frames)]
        dw, dh = w * scale, h * scale
        if chk:
            canvas.alpha_composite(make_checker(dw, dh, 6), (x, y))
        canvas.alpha_composite(im.resize((dw, dh), Image.NEAREST), (x, y))
        draw.rectangle([x - 1, y - 1, x + dw, y + dh], outline=(90, 96, 112, 255))
        draw.text((x, y + dh + 3), label or name, fill=(224, 232, 210, 255))

    # Row 1: Sunlit Village Tiles
    draw.text((16, 38), "1. SUNLIT VILLAGE TILES & DOORS", fill=(140, 225, 160, 255))
    row1 = [
        "tile_grass", "tile_grass_tall", "tile_path", "tile_cobblestone", "tile_water",
        "tile_bridge_deck", "tile_cliff_wall", "tile_house_roof", "tile_house_wall",
        "tile_door_house", "tile_door_smith", "tile_door_temple", "tile_door_gym",
        "tile_door_dungeon_exit", "tile_gym_floor",
    ]
    for i, nm in enumerate(row1):
        paste_tile(nm, 16 + i * 76, 56, scale=3, label=nm.replace("tile_", "")[:11])

    # Row 2: Transparent Props on Checkerboard (PROVE ZERO OPAQUE BGS!)
    draw.text((16, 132), "2. TRANSPARENT PROPS (CHECKERBOARD PROVES ALPHA=0)", fill=(140, 225, 160, 255))
    paste_tile("tile_tree", 16, 152, scale=3, label="tree 24x32")
    paste_tile("tile_pillar", 108, 152, scale=3, label="pillar 16x24")
    paste_tile("tile_flower", 180, 168, scale=3, fi=0, label="flower f0")
    paste_tile("tile_flower", 244, 168, scale=3, fi=1, label="flower f1")
    paste_tile("tile_torch", 316, 168, scale=3, fi=0, label="brazier f0")
    paste_tile("tile_torch", 376, 168, scale=3, fi=2, label="brazier f2")
    paste_tile("tile_soup_pot", 442, 168, scale=3, fi=0, label="cauldron f0")
    paste_tile("tile_soup_pot", 506, 168, scale=3, fi=2, label="cauldron f2")
    paste_tile("tile_forge", 574, 168, scale=3, fi=0, label="forge f0")
    paste_tile("tile_forge", 634, 168, scale=3, fi=2, label="forge f2")
    paste_tile("tile_mirror", 698, 168, scale=3, fi=0, label="mirror f0")
    paste_tile("tile_mirror", 758, 168, scale=3, fi=1, label="mirror f1")
    paste_tile("tile_signpost", 820, 168, scale=3, label="signpost")
    paste_tile("tile_chest_closed", 884, 168, scale=3, label="chest_cl")
    paste_tile("tile_chest_open", 948, 168, scale=3, label="chest_op")

    # Row 3: Dungeon Tiles
    draw.text((16, 274), "3. DUNGEON TILES", fill=(140, 225, 160, 255))
    dung = [
        ("tile_dung_floor", 0, "floor"),
        ("tile_dung_wall", 0, "wall"),
        ("tile_dung_earth", 0, "earth"),
        ("tile_dung_sandstone", 0, "sand_f0"),
        ("tile_dung_sandstone", 2, "sand_f2"),
        ("tile_dung_basalt", 0, "basalt_f0"),
        ("tile_dung_basalt", 2, "basalt_f2"),
        ("tile_dung_obsidian", 0, "obsid_f0"),
        ("tile_dung_obsidian", 2, "obsid_f2"),
        ("tile_dung_rubble", 0, "rubble"),
        ("tile_stairs_n_up", 0, "stairs_up"),
        ("tile_stairs_s_down", 0, "stairs_dn"),
    ]
    for i, (nm, fi, lbl) in enumerate(dung):
        paste_tile(nm, 16 + i * 76, 294, scale=3, fi=fi, label=lbl)

    # Row 4: Hero Idle/Blink/Walk + Tall + Cloak
    draw.text((16, 374), "4. HERO BODY_STD & BODY_TALL (EYES 9..10 / 7..8)", fill=(140, 225, 160, 255))
    hero_samples = [
        ("body_std", 0, "std S_i0"),
        ("body_std", 4, "std S_up4"),
        ("body_std", 12, "std blink"),
        ("body_std", 16, "std S_wL"),
        ("body_std", 22, "std S_up"),
        ("body_std", 24, "std S_wR"),
        ("body_std", 32, "std N_i0"),
        ("body_std", 48, "std N_wL"),
        ("body_std", 64, "std E_i0"),
        ("body_std", 80, "std E_wL"),
        ("body_tall", 0, "tall S_i0"),
        ("body_tall", 4, "tall S_up4"),
        ("body_tall", 12, "tall blink"),
        ("body_tall", 64, "tall E_i0"),
    ]
    for i, (nm, fi, lbl) in enumerate(hero_samples):
        paste_tile(nm, 16 + i * 76, 394, scale=3, fi=fi, label=lbl)

    # Row 5: Hair 0..11 Composite on body_std (PROVE ZERO EYE OVERLAP!)
    draw.text((16, 494), "5. HAIR 0..11 OVERLAY ON BODY_STD (WARM BROWN HAIR RAMP, ZERO EYE OVERLAP!)", fill=(140, 225, 160, 255))
    hair_swap = [
        (0, 0, 0), (32, 21, 38), (184, 118, 84), (224, 161, 121), (245, 201, 162),
        (68, 40, 28), (118, 70, 44), (168, 108, 66), (206, 148, 96),
        (74, 45, 31), (120, 75, 48), (168, 115, 74),
        (132, 144, 162), (192, 198, 212), (232, 181, 74), (255, 253, 242),
    ]
    b_im = assets_map["body_std"][2][0]
    for i in range(12):
        h_raw = assets_map[f"hair_{i}"][2][0].copy()
        # Tint hair indices cleanly from tunic green to warm chestnut so audit shows real in-game contrast
        px = h_raw.load()
        for yy in range(h_raw.height):
            for xx in range(h_raw.width):
                r, g, b, a = px[xx, yy]
                if a >= 128 and g > r + 15 and g > b + 15:
                    # Remap tunic greens to warm chestnut hair tones
                    if g < 100:
                        px[xx, yy] = (68, 40, 28, 255)
                    elif g < 145:
                        px[xx, yy] = (118, 70, 44, 255)
                    else:
                        px[xx, yy] = (176, 116, 68, 255)
        comp = b_im.copy()
        comp.alpha_composite(h_raw, (0, 0))
        x = 16 + i * 76
        y = 514
        canvas.alpha_composite(make_checker(48, 72, 6), (x, y))
        canvas.alpha_composite(comp.resize((48, 72), Image.NEAREST), (x, y))
        draw.rectangle([x - 1, y - 1, x + 48, y + 72], outline=(90, 96, 112, 255))
        draw.text((x, y + 75), f"hair_{i}", fill=(224, 232, 210, 255))

    # Row 6: body_tall + hair_1 (eff_hay=+2) & idle sub_f=4 (+1) check!
    draw.text((16, 612), "6. TALL + HAIR ALIGNMENT (+2) & SWORD/PICK SMEAR ARCS", fill=(140, 225, 160, 255))
    for k, (bname, fi, dy_hair, lbl) in enumerate([
        ("body_std", 0, 0, "std+h1 f0"),
        ("body_std", 4, -1, "std+h1 f4"),
        ("body_tall", 0, -2, "tall+h1 f0"),
        ("body_tall", 4, -3, "tall+h1 f4"),
    ]):
        comp = assets_map[bname][2][fi].copy()
        h_raw = assets_map["hair_1"][2][0]
        comp.alpha_composite(h_raw, (0, dy_hair))
        x = 16 + k * 76
        y = 632
        canvas.alpha_composite(make_checker(48, 72, 6), (x, y))
        canvas.alpha_composite(comp.resize((48, 72), Image.NEAREST), (x, y))
        draw.rectangle([x - 1, y - 1, x + 48, y + 72], outline=(90, 96, 112, 255))
        draw.text((x, y + 75), lbl, fill=(224, 232, 210, 255))

    # Sword & Pick arcs (composite over hero body_std!)
    arc_samples = [
        ("sword_t1", 5, "sw1 S_f5"),
        ("sword_t2", 7, "sw2 S_f7"),
        ("sword_t3_c3", 38, "sw3c3 E_f6"),
        ("sword_t4_c3", 7, "sw4c3 S_f7"),
        ("pick_t1", 7, "pick1 S_f7"),
        ("pick_t4", 8, "pick4 S_f8"),
    ]
    for k, (nm, fi, lbl) in enumerate(arc_samples):
        x = 340 + k * 116
        y = 626
        canvas.alpha_composite(make_checker(96, 96, 8), (x, y))
        canvas.alpha_composite(assets_map["body_std"][2][0].resize((48, 72), Image.NEAREST), (x + 24, y + 12))
        canvas.alpha_composite(assets_map[nm][2][fi].resize((96, 96), Image.NEAREST), (x, y))
        draw.rectangle([x - 1, y - 1, x + 96, y + 96], outline=(90, 96, 112, 255))
        draw.text((x, y + 99), lbl, fill=(224, 232, 210, 255))

    # Row 7: Mobs, Stalkers & Loot
    draw.text((16, 754), "7. EXACT-COLOR REAL PACK MOBS, STALKERS & FLOATING LOOT", fill=(140, 225, 160, 255))
    entities = [
        ("mob_slime", 0, 3, "slime"),
        ("mob_scarab", 0, 3, "scarab"),
        ("mob_bat", 0, 3, "bat"),
        ("mob_bone_guard", 0, 3, "bone_guard"),
        ("stalker_hunter", 0, 3, "hunter"),
        ("stalker_trapper", 0, 3, "trapper"),
        ("stalker_lurker", 0, 3, "lurker"),
        ("loot_gem", 2, 3, "gem f2"),
        ("loot_relic", 2, 3, "relic f2"),
        ("loot_shard", 2, 3, "shard f2"),
    ]
    cx = 16
    for nm, fi, sc, lbl in entities:
        w, h, _ = assets_map[nm]
        paste_tile(nm, cx, 776 + (96 - h * sc), scale=sc, fi=fi, label=lbl)
        cx += w * sc + 26

    canvas.save(out_path)


def main() -> int:
    pal_data = json.loads(PALETTES_JSON.read_text(encoding="utf-8"))
    manifest = json.loads(MANIFEST_JSON.read_text(encoding="utf-8"))
    by_name = {a["name"]: a for a in manifest["assets"]}

    # Keep base banks 0..25 intact (0..15 named master palettes + 16..25 custom ramps)
    new_banks = list(pal_data["banks"][:26])
    # Slightly enrich PAL_WORLD_DAY / PAL_TORCH_FORGE? Keep 0..25 untouched for stability!

    audit_map: Dict[str, Tuple[int, int, List[Image.Image]]] = {}

    def alloc_bank(label: str, pal_565: Sequence[int]) -> int:
        bank_id = len(new_banks)
        if bank_id >= 128:
            raise RuntimeError(f"Exceeded MAX_PALETTES=128 while allocating {label}!")
        new_banks.append({
            "id": bank_id,
            "name": label,
            "rgb565": [f"0x{c:04X}" for c in pal_565],
        })
        return bank_id

    def save_indexed_asset(
        name: str,
        w: int,
        h: int,
        frames_idx: Sequence[Sequence[int]],
        pal_565: Sequence[int],
        bank_id: Optional[int] = None,
        anchor: Optional[Tuple[int, int]] = None,
    ) -> None:
        spec = by_name[name]
        spec["width_px"] = w
        spec["height_px"] = h
        spec["frame_count"] = len(frames_idx)
        if anchor is not None:
            spec["anchor_x"], spec["anchor_y"] = anchor
        if bank_id is not None:
            spec["default_palette"] = bank_id
        write_idx4(REPO_ROOT / spec["idx_file"], w, h, frames_idx)
        rgba = [idx_to_rgba(fr, w, h, pal_565) for fr in frames_idx]
        write_strip_png(REPO_ROOT / spec["png_file"], rgba)
        audit_map[name] = (w, h, rgba)
        print(f"[OK] {name:<24s} {w:2d}x{h:<2d} x{len(frames_idx):<2d}f | PAL={spec['default_palette']:2d}")

    def save_raw_exact(
        name: str,
        frames_rgba: Sequence[Image.Image],
        force_opaque: bool = False,
        target_fc: Optional[int] = None,
        anchor: Optional[Tuple[int, int]] = None,
    ) -> None:
        spec = by_name[name]
        w, h = int(spec["width_px"]), int(spec["height_px"])
        fc = int(target_fc) if target_fc is not None else int(spec["frame_count"])
        use = resample_frames(frames_rgba, fc) if len(frames_rgba) != fc else list(frames_rgba)
        sized = [f.convert("RGBA") if f.size == (w, h) else f.convert("RGBA").resize((w, h), Image.NEAREST) for f in use]
        pal_565, idx_frames, note = build_exact_palette_and_indices(sized, force_opaque=force_opaque)
        bid = alloc_bank(f"PAL_V6_{name.upper()}", pal_565)
        save_indexed_asset(name, w, h, idx_frames, pal_565, bank_id=bid, anchor=anchor)
        print(f"     -> {note}")

    lg = RAW_ROOT / "Lantern_Gate_Free_v3.4" / "Lantern_Gate_Free" / "2D_TopDown"
    slime_dir = RAW_ROOT / "craftpix-net-788364-free-slime-mobs-pixel-art-top-down-sprite-pack" / "PNG" / "Slime1" / "Without_shadow"
    vamp_base = RAW_ROOT / "craftpix-net-208004-free-vampire-4-direction-pixel-character-sprite-pack" / "PNG"

    # --- A. BRIGHT SUNLIT VILLAGE TILES ---
    save_indexed_asset("tile_grass", 16, 16, [parse_grid(GRASS_ROWS, {str(i): i for i in range(10)}, 16, 16)], GRASS_PAL, alloc_bank("PAL_V6_GRASS", GRASS_PAL))
    save_indexed_asset("tile_grass_tall", 16, 16, make_tall_grass_frames(), GRASS_PAL, alloc_bank("PAL_V6_GRASS_TALL", GRASS_PAL))
    save_indexed_asset("tile_cobblestone", 16, 16, [parse_grid(COBBLE_ROWS, {str(i): i for i in range(8)}, 16, 16)], COBBLE_PAL, alloc_bank("PAL_V6_COBBLE", COBBLE_PAL))
    save_indexed_asset("tile_path", 16, 16, [parse_grid(PATH_ROWS, {str(i): i for i in range(6)}, 16, 16)], PATH_PAL, alloc_bank("PAL_V6_PATH", PATH_PAL))
    save_indexed_asset("tile_water", 16, 16, make_water_frames(), WATER_PAL, alloc_bank("PAL_V6_WATER", WATER_PAL))
    save_indexed_asset("tile_bridge_deck", 16, 16, [parse_grid(BRIDGE_ROWS, {str(i): i for i in range(7)}, 16, 16)], BRIDGE_PAL, alloc_bank("PAL_V6_BRIDGE", BRIDGE_PAL))
    save_indexed_asset("tile_cliff_wall", 16, 16, [parse_grid(CLIFF_ROWS, {str(i): i for i in range(8)}, 16, 16)], CLIFF_PAL, alloc_bank("PAL_V6_CLIFF", CLIFF_PAL))
    save_indexed_asset("tile_house_roof", 16, 16, [parse_grid(ROOF_ROWS, {str(i): i for i in range(6)}, 16, 16)], ROOF_PAL, alloc_bank("PAL_V6_ROOF", ROOF_PAL))
    save_indexed_asset("tile_house_wall", 16, 16, [parse_grid(HWALL_ROWS, HWALL_LEGEND, 16, 16)], HWALL_PAL, alloc_bank("PAL_V6_HWALL", HWALL_PAL))

    # --- B. DOORS (FULL OPAQUE 16x16 FRAMED CLEANLY) ---
    save_indexed_asset("tile_door_house", 16, 16, [parse_grid(DOOR_HOUSE_ROWS, {str(i): i for i in range(10)}, 16, 16)], DOOR_HOUSE_PAL, alloc_bank("PAL_V6_DOOR_HOUSE", DOOR_HOUSE_PAL))
    save_indexed_asset("tile_door_smith", 16, 16, [parse_grid(DOOR_SMITH_ROWS, DOOR_SMITH_LEGEND, 16, 16)], DOOR_SMITH_PAL, alloc_bank("PAL_V6_DOOR_SMITH", DOOR_SMITH_PAL))
    save_indexed_asset("tile_door_temple", 16, 16, [parse_grid(DOOR_TEMPLE_ROWS, {str(i): i for i in range(10)}, 16, 16)], DOOR_TEMPLE_PAL, alloc_bank("PAL_V6_DOOR_TEMPLE", DOOR_TEMPLE_PAL))
    save_indexed_asset("tile_door_gym", 16, 16, [parse_grid(DOOR_GYM_ROWS, {str(i): i for i in range(10)}, 16, 16)], DOOR_GYM_PAL, alloc_bank("PAL_V6_DOOR_GYM", DOOR_GYM_PAL))
    save_indexed_asset("tile_door_dungeon_exit", 16, 16, [parse_grid(DOOR_EXIT_ROWS, {str(i): i for i in range(9)}, 16, 16)], DOOR_EXIT_PAL, alloc_bank("PAL_V6_DOOR_EXIT", DOOR_EXIT_PAL))

    # --- C. TRANSPARENT PROPS (ZERO OPAQUE BGS!) ---
    save_indexed_asset("tile_tree", 24, 32, [parse_grid(TREE_ROWS, TREE_LEGEND, 24, 32)], TREE_PAL, alloc_bank("PAL_V6_TREE", TREE_PAL), anchor=(12, 30))
    save_indexed_asset("tile_pillar", 16, 24, [parse_grid(PILLAR_ROWS, PILLAR_LEGEND, 16, 24)], PILLAR_PAL, alloc_bank("PAL_V6_PILLAR", PILLAR_PAL), anchor=(8, 22))
    save_indexed_asset("tile_flower", 16, 16, [parse_grid(FLOWER_ROWS_0, FLOWER_LEGEND, 16, 16), parse_grid(FLOWER_ROWS_1, FLOWER_LEGEND, 16, 16)], FLOWER_PAL, alloc_bank("PAL_V6_FLOWER", FLOWER_PAL))
    save_indexed_asset("tile_forge", 16, 16, make_forge_frames(), FORGE_PAL, alloc_bank("PAL_V6_FORGE", FORGE_PAL))
    save_indexed_asset("tile_mirror", 16, 16, make_mirror_frames(), MIRROR_PAL, alloc_bank("PAL_V6_MIRROR", MIRROR_PAL))

    # Real animated Lantern_Gate props (transparent bg!)
    save_raw_exact("tile_torch", load_strip_cells(lg / "objects/animated/brazier_strip.png", 16, 16, 0), force_opaque=False)
    save_raw_exact("tile_soup_pot", load_strip_cells(lg / "objects/animated/cauldron_strip.png", 16, 16, 0), force_opaque=False)
    for name, rel in [
        ("tile_signpost", "objects/16/signpost.png"),
        ("tile_chest_closed", "objects/16/chest_wood.png"),
        ("tile_chest_open", "objects/16/chest_wood_open.png"),
    ]:
        p = lg / rel
        assert_safe(p)
        save_raw_exact(name, [Image.open(p).convert("RGBA")], force_opaque=False)

    # --- D. DUNGEON TILES & CALM GYM FLOOR ---
    for name, rel in [
        ("tile_dung_floor", "tiles/16/floor_stone_1.png"),
        ("tile_dung_wall", "tiles/16/wall_brick_1.png"),
        ("tile_stairs_n_up", "tiles/16/stairs_up.png"),
        ("tile_stairs_s_down", "tiles/16/stairs_down.png"),
    ]:
        p = lg / rel
        assert_safe(p)
        save_raw_exact(name, [Image.open(p).convert("RGBA")], force_opaque=True)

    save_indexed_asset("tile_dung_earth", 16, 16, [parse_grid(EARTH_ROWS, {str(i): i for i in range(6)}, 16, 16)], EARTH_PAL, alloc_bank("PAL_V6_EARTH", EARTH_PAL))
    save_indexed_asset("tile_dung_sandstone", 16, 16, make_rock_3f(SANDSTONE_ROWS), SANDSTONE_PAL, alloc_bank("PAL_V6_SANDSTONE", SANDSTONE_PAL))
    save_indexed_asset("tile_dung_basalt", 16, 16, make_rock_3f(SANDSTONE_ROWS), BASALT_PAL, alloc_bank("PAL_V6_BASALT", BASALT_PAL))
    save_indexed_asset("tile_dung_obsidian", 16, 16, make_obsidian_3f(), OBSIDIAN_PAL, alloc_bank("PAL_V6_OBSIDIAN", OBSIDIAN_PAL))
    save_indexed_asset("tile_dung_rubble", 16, 16, [parse_grid(RUBBLE_ROWS, {str(i): i for i in range(6)}, 16, 16)], RUBBLE_PAL, alloc_bank("PAL_V6_RUBBLE", RUBBLE_PAL))
    save_indexed_asset("tile_gym_floor", 16, 16, [parse_grid(GYM_ROWS, {str(i): i for i in range(7)}, 16, 16)], GYM_PAL, alloc_bank("PAL_V6_GYM_FLOOR", GYM_PAL))

    # --- E. EXPRESSIVE HERO, HAIR & CLOAKS ---
    hero_pal = [int(v, 16) for v in new_banks[5]["rgb565"]]
    save_indexed_asset("body_std", 16, 24, build_body_96(tall=False), hero_pal, bank_id=5, anchor=(8, 22))
    save_indexed_asset("body_tall", 16, 24, build_body_96(tall=True), hero_pal, bank_id=5, anchor=(8, 22))
    for s in range(12):
        save_indexed_asset(f"hair_{s}", 16, 24, build_hair_96(s), hero_pal, bank_id=5, anchor=(8, 22))
    for c in range(6):
        save_indexed_asset(f"cloak_{c}", 16, 24, build_cloak_96(c), hero_pal, bank_id=5, anchor=(8, 22))

    # --- F. BOLD 32x32 WEAPON & PICKAXE SMEAR ARCS ---
    wpn_pal = [int(v, 16) for v in new_banks[15]["rgb565"]]
    for tier in (1, 2, 3, 4):
        for combo, suffix in [(1, ""), (2, "_c2"), (3, "_c3")]:
            save_indexed_asset(f"sword_t{tier}{suffix}", 32, 32, build_sword_48(tier, combo), wpn_pal, bank_id=15, anchor=(16, 16))
        save_indexed_asset(f"pick_t{tier}", 32, 32, build_pick_48(tier), wpn_pal, bank_id=15, anchor=(16, 16))

    # --- G. EXACT-COLOR REAL PACK MOBS, STALKERS & FLOATING LOOT ---
    slime_idle = load_strip_cells(slime_dir / "Slime1_Idle_without_shadow.png", 64, 64, 0)
    slime_walk = load_strip_cells(slime_dir / "Slime1_Walk_without_shadow.png", 64, 64, 0)
    slime_frames = [place_foot_anchor(c.crop((23, 24, 41, 40)), 16, 16, 8, 14, allow_scale=False)
                    for c in (list(slime_idle[:6]) + resample_frames(slime_walk, 6))]
    save_raw_exact("mob_slime", slime_frames, force_opaque=False)

    sp_walk = load_strip_cells(lg / "characters/cave_spider/strips/walk_down.png", 32, 32, 0)
    save_raw_exact("mob_scarab", [place_foot_anchor(c, 16, 16, 8, 14, allow_scale=True) for c in sp_walk], force_opaque=False)

    gar_walk = load_strip_cells(lg / "characters/gargoyle/strips/walk_down.png", 16, 16, 0)
    save_raw_exact("mob_bat", [place_foot_anchor(c, 16, 16, 8, 14, allow_scale=False) for c in gar_walk], force_opaque=False)

    bw_raw = (
        load_strip_cells(lg / "characters/bone_walker/strips/idle_down.png", 16, 16, 0)[:4] +
        load_strip_cells(lg / "characters/bone_walker/strips/walk_down.png", 16, 16, 0)[:6] +
        load_strip_cells(lg / "characters/bone_walker/strips/attack_down.png", 16, 16, 0)[:2]
    )
    save_raw_exact("mob_bone_guard", [place_foot_anchor(c, 16, 16, 8, 15, allow_scale=False) for c in bw_raw], force_opaque=False)

    for name, vdir, pre_crop in [
        ("stalker_hunter", "Vampires1", None),
        ("stalker_trapper", "Vampires2", None),
        ("stalker_lurker", "Vampires3", (17, 16, 47, 45)),
    ]:
        vd = vamp_base / vdir / "Without_shadow"
        idle_f = load_strip_cells(vd / f"{vdir}_Idle_without_shadow.png", 64, 64, 0)
        walk_f = load_strip_cells(vd / f"{vdir}_Walk_without_shadow.png", 64, 64, 0)
        run_f = load_strip_cells(vd / f"{vdir}_Run_without_shadow.png", 64, 64, 0)
        atk_f = load_strip_cells(vd / f"{vdir}_Attack_without_shadow.png", 64, 64, 0)
        raw_24 = list(idle_f[:4]) + list(walk_f[:6]) + list(run_f[:8]) + resample_frames(atk_f, 6)
        if pre_crop is not None:
            raw_24 = [c.crop(pre_crop) for c in raw_24]
        placed = [place_foot_anchor(c, 24, 32, 12, 30, allow_scale=True) for c in raw_24]
        save_raw_exact(name, placed, force_opaque=False)

    for name, rel, glint in [
        ("loot_gem", "items/16/gem_ruby_round.png", (6, 5)),
        ("loot_relic", "items/16/amulet_gold_emerald.png", (8, 9)),
        ("loot_shard", "items/16/gem_sapphire_round.png", (6, 5)),
    ]:
        p = lg / rel
        assert_safe(p)
        base_im = Image.open(p).convert("RGBA")
        save_raw_exact(name, add_floating_bob_and_glint(base_im, glint), force_opaque=False)

    # Save updated palettes & manifest
    pal_data["banks"] = new_banks
    pal_data["bank_count"] = len(new_banks)
    PALETTES_JSON.write_text(json.dumps(pal_data, indent=2) + "\n", encoding="utf-8")

    manifest["palette_count"] = len(new_banks)
    MANIFEST_JSON.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

    # Sanity verify zero eye overlap across ALL 12 hair styles (South rows 9..10 cols 4..11, East rows 9..10 cols 8..11)
    for s in range(12):
        h96 = build_hair_96(s)
        for y in (9, 10):
            for x in range(4, 12):
                if h96[0][y * 16 + x] != 0:
                    raise AssertionError(f"hair_{s} South eye overlap at ({x},{y}) = {h96[0][y*16+x]}")
            for x in range(8, 12):
                if h96[64][y * 16 + x] != 0:
                    raise AssertionError(f"hair_{s} East eye overlap at ({x},{y}) = {h96[64][y*16+x]}")

    # Build comprehensive v6 audit PNG
    audit_path = AUDIT_DIR / "v6_sprites_and_tiles_audit.png"
    build_v6_audit_sheet(audit_path, audit_map)
    print(f"\n[DONE] v6 assets crafted with {len(new_banks)}/128 palette banks.")
    print(f"[AUDIT] {audit_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
