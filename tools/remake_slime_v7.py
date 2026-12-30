#!/usr/bin/env python3
"""
Remake mob_slime (v7) — Pure hand-plotted 16x16 menacing Zelda dungeon slime.

Strict rules:
- Zero external PNGs. All 12 frames are hand-authored 16x16 indexed matrices.
- Hue-shifted deep indigo outline (#1A1423, index 1), never pure #000000.
- Classic dungeon slime: translucent moss-emerald/cavern-jade dome, floating
  dark interior bubbles, sharp slanted glowing amber-gold predator eyes.
- NO mouth, NO happy smile, NO cute blush.
- Grounded bottom base locked at anchor (8, 14) on idle/land/coil frames.
- Outputs:
    assets_src/tier1_16px/mob_slime.idx       (IDX4, 16x16, 12 frames)
    assets_src/tier1_16px/mob_slime.png       (192x16 RGBA strip)
    assets_src/palettes/master_palettes.json  (updates ONLY bank 60)
    docs/media/slime_remake_8x.png            (8x strip + 4x grouped preview)
"""

import json
import struct
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
IDX_OUT = ROOT / "assets_src" / "tier1_16px" / "mob_slime.idx"
PNG_OUT = ROOT / "assets_src" / "tier1_16px" / "mob_slime.png"
PAL_JSON = ROOT / "assets_src" / "palettes" / "master_palettes.json"
PREVIEW_OUT = ROOT / "docs" / "media" / "slime_remake_8x.png"

# Palette Bank 60: PAL_V6_MOB_SLIME (16 colors, index 0 = transparent)
PALETTE_RGBA = [
    (0x00, 0x00, 0x00, 0x00),  # 0 '.' Transparent
    (0x1A, 0x14, 0x23, 0xFF),  # 1 'O' Deep Indigo Outline (NO pure black)
    (0x11, 0x2B, 0x2B, 0xFF),  # 2 's' Deep Cavern Shadow Teal
    (0x16, 0x42, 0x38, 0xFF),  # 3 'd' Dark Moss-Teal
    (0x1D, 0x63, 0x46, 0xFF),  # 4 'e' Deep Forest Emerald
    (0x28, 0x8A, 0x52, 0xFF),  # 5 'm' Rich Cavern Emerald
    (0x3C, 0xB3, 0x5E, 0xFF),  # 6 'j' Bright Moss-Jade
    (0x6D, 0xD4, 0x6B, 0xFF),  # 7 'h' Luminous Jade Highlight
    (0xBD, 0xF5, 0x89, 0xFF),  # 8 'c' Crisp Specular Crescent
    (0xEB, 0xFC, 0xE0, 0xFF),  # 9 'w' Pure Wet Glint Dot
    (0x4A, 0x25, 0x0C, 0xFF),  # 10 'k' Eye Socket Umber
    (0xC9, 0x5B, 0x0E, 0xFF),  # 11 'a' Smoldering Amber-Orange
    (0xF5, 0xA6, 0x23, 0xFF),  # 12 'g' Predator Amber-Gold
    (0xFF, 0xE4, 0x5E, 0xFF),  # 13 'y' Bright Electric Gold
    (0xFF, 0xFC, 0xE0, 0xFF),  # 14 'f' Amber-White Eye Flare
    (0x0D, 0x20, 0x24, 0xFF),  # 15 'b' Dark Interior Bubble Core
]

CHAR_MAP = {
    ".": 0,
    "O": 1,
    "s": 2,
    "d": 3,
    "e": 4,
    "m": 5,
    "j": 6,
    "h": 7,
    "c": 8,
    "w": 9,
    "k": 10,
    "a": 11,
    "g": 12,
    "y": 13,
    "f": 14,
    "b": 15,
}


def rgb_to_rgb565(r: int, g: int, b: int) -> int:
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


# 12 hand-plotted 16x16 menacing Zelda dungeon slime frames
# Anchor: (8, 14) -> col 8, row 14
FRAMES_ASCII = [
    # f0: Idle Breathe A (neutral menacing dome, grounded row 14)
    [
        "................",
        "................",
        "................",
        "................",
        "......OOOO......",
        "....OOhhhhOO....",
        "...OhcwmjjejO...",
        "..OjcwjjmebmeO..",
        "..OhjjmmeeeesO..",
        ".OjmkgemmegeesO.",
        ".OemkgyemgykesO.",
        ".OdbmeekkeemdsO.",
        ".OdemebeeemddsO.",
        "..OsdsssssssdsO.",
        "...OOOOOOOOOO...",
        "................",
    ],
    # f1: Idle Breathe B (inhale rise, 1px taller dome, bubbles drift up, eyes narrow)
    [
        "................",
        "................",
        "................",
        "......OOOO......",
        "....OOhhhhOO....",
        "...OhcwjjeejO...",
        "..OjcwmjebmmeO..",
        "..OhjmmmeeeeeO..",
        "..OjjmmmeeeesO..",
        ".OjmkgemmegeesO.",
        ".OemkgyemgykesO.",
        ".OdbmebeeemedsO.",
        ".OdemeeeeemddsO.",
        "..OsdsssssssdsO.",
        "...OOOOOOOOOO...",
        "................",
    ],
    # f2: Idle Breathe C (peak taut dome, bright glint shift, upper bubble high, electric eye glint)
    [
        "................",
        "................",
        "................",
        "......OOOO......",
        "....OOhccwOO....",
        "...OhchjjmjeO...",
        "..OhjjebmmmmeO..",
        "..OjmmeeeeeesO..",
        "..OjmmmeeeesdO..",
        ".OjmkyemmmykesO.",
        ".Oemkagemmegkes.",
        ".OdmebeeeeeedsO.",
        ".OdemeeebemddsO.",
        "..OsdsssssssdsO.",
        "...OOOOOOOOOO...",
        "................",
    ],
    # f3: Idle Breathe D (exhale wider crouch settle, lower dome, smoldering eyes)
    [
        "................",
        "................",
        "................",
        "................",
        "................",
        ".....OOOOOO.....",
        "...OOhhhchhOO...",
        "..OhcwjjjmjmeO..",
        ".OjjjmebmmmeesO.",
        ".OjmmmeeeeeesdO.",
        ".OemkaemmmakesO.",
        ".OdmkgemmmgeesO.",
        ".OdbmeeebemddsO.",
        ".OssdssssssddsO.",
        "..OOOOOOOOOOOO..",
        "................",
    ],
    # f4: Hop Anticipation Squash Crouch (wide & flat on row 14)
    [
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        ".....OOOOOO.....",
        "...OOhhhchhOO...",
        "..OhcwjjjjjjeO..",
        ".OjmmebmmeebmsO.",
        ".OemkyemmmkyesO.",
        "OdemkggemmggkdsO",
        "OssddddddddssdsO",
        ".OOOOOOOOOOOOOO.",
        "................",
    ],
    # f5: Spring Hop Takeoff (tall elastic launch, juicy trailing goo droplets)
    [
        "................",
        "................",
        "......OOOO......",
        ".....OhcwhO.....",
        "....OhcwjjmO....",
        "...OjmmjebmeO...",
        "...OjjmeeeesO...",
        "...OmkgemkgeO...",
        "...OmkyekykeO...",
        "...OdmkeekdsO...",
        "...OdemebedsO...",
        "....OdsddssO....",
        "....OssssssO....",
        ".....OOOOOO.....",
        "....e...d...s...",
        "................",
    ],
    # f6: Stretched Airborne Leap (apex lifted high off row 14, fierce downward glare)
    [
        "................",
        ".....OOOOOO.....",
        "...OOhchhjhOO...",
        "..OhcwjjjjmmeO..",
        "..OhjmebmmmesO..",
        "..OjmmeeeeeesO..",
        "..OjmkgemkgesO..",
        "..OemkyekykesO..",
        "...OdmkeekdsO...",
        "...OsdseebdsO...",
        "....OssssssO....",
        ".....OOOOOO.....",
        ".......m........",
        "................",
        "................",
        "................",
    ],
    # f7: Wide Gooey Splat Landing Recovery (slammed wide on row 14 with side lobes)
    [
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "....OOOOOOOO....",
        "..OOhcwhhcwhOO..",
        ".OhjmmjmmjmjmeO.",
        "OjemkgemmmkemdsO",
        "OedmkyemmmgykdsO",
        "OssdbmebmeebsssO",
        ".OOOOOOOOOOOOOO.",
        "................",
    ],
    # f8: Attack Dark Coiled Recoil (pulled back low & dark right, gathering energy)
    [
        "................",
        "................",
        "................",
        "................",
        "................",
        ".......OOOO.....",
        ".....OOhhhhOO...",
        "....OejjmmjmeO..",
        "...OedebmmeeesO.",
        "...OesmmeseessO.",
        "...OsekaeskaksO.",
        "...OsekgeskggsO.",
        "...OsdbssbssssO.",
        "....OssssssssO..",
        ".....OOOOOOOO...",
        "................",
    ],
    # f9: Attack Bright Amber-White Eye Flare Telegraph (taut coil + blazing eye flare!)
    [
        "................",
        "................",
        "................",
        "................",
        ".......OOOO.....",
        ".....OOchhwOO...",
        "....OehjmmjmeO..",
        "...OejmamyamjeO.",
        "...OedafkkfaeeO.",
        "...OeskyaaykdsO.",
        "...OsdemeeemdsO.",
        "...OsdbseebsssO.",
        "...OssssssssssO.",
        "....OssssssssO..",
        ".....OOOOOOOO...",
        "................",
    ],
    # f10: Attack Jagged Pseudopod Lunge Forward (lunging left with sharp jagged spike!)
    [
        "................",
        "................",
        "................",
        "................",
        ".....OOOOOO.....",
        "...OOhchhjjOO...",
        "..OhcwjjmmjmeO..",
        ".OjmjyfkmjfeemO.",
        "OjjafykmkafyeedO",
        "OOemkkemmmkgesO.",
        ".OedmebmmeedsO..",
        "..OdmebsssdsO...",
        "...OssssssdsO...",
        "....OsdssssO.e..",
        ".....OOOOOO.....",
        "................",
    ],
    # f11: Attack Retract Settle (snapping back, elastic trailing tendrils left)
    [
        "................",
        "................",
        "................",
        "................",
        "......OOOOO.....",
        "....OOhchhjOO...",
        "...OhcwjjmmjeO..",
        "..OjjjmebmmmeO..",
        "..OjmkgemmkgesO.",
        ".OemkgyemgykesO.",
        ".OOdmeekkeeedsO.",
        "..OdemebeeemdsO.",
        "...OssssssssdsO.",
        "...OsdssssssdsO.",
        "....OOOOOOOOOO..",
        "................",
    ],
]


def parse_frames():
    assert len(FRAMES_ASCII) == 12, f"Expected 12 frames, got {len(FRAMES_ASCII)}"
    parsed = []
    for fi, rows in enumerate(FRAMES_ASCII):
        assert len(rows) == 16, f"Frame {fi} has {len(rows)} rows (expected 16)"
        buf = bytearray(256)
        for y, row in enumerate(rows):
            assert len(row) == 16, f"Frame {fi} row {y} has len {len(row)} (expected 16): {row!r}"
            for x, ch in enumerate(row):
                assert ch in CHAR_MAP, f"Frame {fi} ({x},{y}) unknown char {ch!r}"
                buf[y * 16 + x] = CHAR_MAP[ch]
        parsed.append(bytes(buf))
    return parsed


def verify_frames(frames):
    # Ensure zero pure black in non-transparent palette entries
    for i in range(1, 16):
        r, g, b, a = PALETTE_RGBA[i]
        assert (r, g, b) != (0, 0, 0), f"Palette index {i} is pure black!"
        assert a == 255

    # Ensure 12/12 unique frames
    unique_count = len(set(frames))
    assert unique_count == 12, f"Only {unique_count}/12 unique frames!"

    # Consecutive pixel-diff counts
    diffs = []
    for i in range(12):
        a = frames[i]
        b = frames[(i + 1) % 12]
        diff_px = sum(1 for x, y in zip(a, b) if x != y)
        assert diff_px > 0, f"Frames f{i} and f{(i+1)%12} are identical!"
        diffs.append((i, (i + 1) % 12, diff_px))
    return diffs


def write_idx4(frames):
    IDX_OUT.parent.mkdir(parents=True, exist_ok=True)
    header = b"IDX4" + struct.pack("<HHBB", 16, 16, 12, 0)
    payload = b"".join(frames)
    assert len(payload) == 12 * 256
    IDX_OUT.write_bytes(header + payload)


def write_strip_png(frames):
    PNG_OUT.parent.mkdir(parents=True, exist_ok=True)
    img = Image.new("RGBA", (16 * 12, 16), (0, 0, 0, 0))
    px = img.load()
    for fi, buf in enumerate(frames):
        ox = fi * 16
        for y in range(16):
            for x in range(16):
                idx = buf[y * 16 + x]
                px[ox + x, y] = PALETTE_RGBA[idx]
    img.save(PNG_OUT)


def update_palette_bank_60():
    data = json.loads(PAL_JSON.read_text(encoding="utf-8"))
    banks = data["banks"]
    assert len(banks) == 70, f"Expected 70 banks, got {len(banks)}"
    assert banks[60]["id"] == 60
    assert "SLIME" in banks[60]["name"].upper()

    # Snapshot all other banks for verification
    before_others = json.dumps([b for i, b in enumerate(banks) if i != 60], sort_keys=True)

    rgb565_hex = [f"0x{rgb_to_rgb565(r, g, b):04X}" for r, g, b, _ in PALETTE_RGBA]
    # Keep index 0 strictly 0x0000
    rgb565_hex[0] = "0x0000"
    banks[60]["rgb565"] = rgb565_hex

    after_others = json.dumps([b for i, b in enumerate(banks) if i != 60], sort_keys=True)
    assert before_others == after_others, "Non-60 palette banks were modified!"

    PAL_JSON.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
    return rgb565_hex


def render_checker(draw, x0, y0, w, h, cell=16):
    # Subtle dark dungeon stone checkerboard
    c1 = (30, 32, 38, 255)
    c2 = (39, 42, 50, 255)
    for y in range(0, h, cell):
        for x in range(0, w, cell):
            col = c1 if ((x // cell) + (y // cell)) % 2 == 0 else c2
            draw.rectangle([x0 + x, y0 + y, x0 + min(x + cell, w) - 1, y0 + min(y + cell, h) - 1], fill=col)


def draw_frame_scaled(canvas, frame_buf, x0, y0, scale):
    px = canvas.load()
    for y in range(16):
        for x in range(16):
            idx = frame_buf[y * 16 + x]
            if idx == 0:
                continue
            col = PALETTE_RGBA[idx]
            for sy in range(scale):
                for sx in range(scale):
                    px[x0 + x * scale + sx, y0 + y * scale + sy] = col


def draw_anchor_crosshair(draw, x0, y0, scale, ax=8, ay=14):
    # 1-px red anchor crosshair centered on logical pixel (ax, ay)
    cx = x0 + ax * scale + scale // 2
    cy = y0 + ay * scale + scale // 2
    arm = max(4, scale // 2 + 2)
    red = (255, 52, 52, 255)
    draw.line([(cx - arm, cy), (cx + arm, cy)], fill=red, width=1)
    draw.line([(cx, cy - arm), (cx, cy + arm)], fill=red, width=1)


def generate_preview(frames):
    PREVIEW_OUT.parent.mkdir(parents=True, exist_ok=True)
    font = ImageFont.load_default()

    # Layout:
    # Row 1: 12 frames side-by-side at 8x zoom (128x128 each), gap 8, margin 20
    scale1 = 8
    tile1 = 16 * scale1  # 128
    gap1 = 8
    margin = 20
    header_h = 34
    label_h = 22

    # Row 2: 3 groups (IDLE, HOP, LUNGE) at 4x zoom (64x64 each)
    scale2 = 4
    tile2 = 16 * scale2  # 64
    gap2 = 4
    group_gap = 40

    total_w = margin * 2 + 12 * tile1 + 11 * gap1
    row1_y = header_h + 20
    row2_y = row1_y + tile1 + label_h + 44
    total_h = row2_y + tile2 + label_h + 24

    canvas = Image.new("RGBA", (total_w, total_h), (18, 19, 24, 255))
    draw = ImageDraw.Draw(canvas)

    draw.text(
        (margin, 10),
        "PROJECT RELIC - mob_slime v7 (Pure Hand-Plotted 16x16, 12 Unique Frames, Anchor 8,14, Bank 60 PAL_V6_MOB_SLIME)",
        fill=(220, 232, 210, 255),
        font=font,
    )

    # Group headers for row 1
    groups = [
        ("IDLE BREATHE (f0-f3)", 0, 4, (109, 212, 107, 255)),
        ("HOP ARC (f4-f7)", 4, 8, (189, 245, 137, 255)),
        ("LUNGE ATTACK (f8-f11)", 8, 12, (255, 228, 94, 255)),
    ]
    for title, s, e, col in groups:
        gx0 = margin + s * (tile1 + gap1)
        gx1 = margin + e * tile1 + (e - 1) * gap1 - 1
        draw.line([(gx0, row1_y - 6), (gx1, row1_y - 6)], fill=col, width=2)
        draw.text((gx0, row1_y - 20), title, fill=col, font=font)

    # Draw row 1 (8x)
    for fi, buf in enumerate(frames):
        fx = margin + fi * (tile1 + gap1)
        render_checker(draw, fx, row1_y, tile1, tile1, cell=16)
        draw_frame_scaled(canvas, buf, fx, row1_y, scale1)
        draw_anchor_crosshair(draw, fx, row1_y, scale1, 8, 14)
        draw.rectangle([fx, row1_y, fx + tile1 - 1, row1_y + tile1 - 1], outline=(62, 66, 78, 255), width=1)
        draw.text((fx + tile1 // 2 - 8, row1_y + tile1 + 5), f"f{fi}", fill=(205, 212, 220, 255), font=font)

    # Draw row 2 (4x grouped showcase)
    draw.text(
        (margin, row2_y - 26),
        "4x ZOOM SHOWCASE - ANIMATION STRIPS (IDLE / HOP / LUNGE)",
        fill=(185, 195, 210, 255),
        font=font,
    )
    gx = margin
    for title, s, e, col in groups:
        gw = 4 * tile2 + 3 * gap2
        render_checker(draw, gx, row2_y, gw, tile2, cell=8)
        for k, fi in enumerate(range(s, e)):
            fx = gx + k * (tile2 + gap2)
            draw_frame_scaled(canvas, frames[fi], fx, row2_y, scale2)
            draw_anchor_crosshair(draw, fx, row2_y, scale2, 8, 14)
        draw.rectangle([gx, row2_y, gx + gw - 1, row2_y + tile2 - 1], outline=col, width=1)
        draw.text((gx, row2_y + tile2 + 5), title, fill=col, font=font)
        gx += gw + group_gap

    # Also render palette swatch strip bottom-right of row 2
    swatch_x = gx
    swatch_y = row2_y + 4
    draw.text((swatch_x, row2_y - 26), "BANK 60 PALETTE (0..15)", fill=(185, 195, 210, 255), font=font)
    sw = 26
    for i, (r, g, b, a) in enumerate(PALETTE_RGBA):
        col_idx = i % 8
        row_idx = i // 8
        sx = swatch_x + col_idx * (sw + 4)
        sy = swatch_y + row_idx * (sw + 6)
        if a == 0:
            render_checker(draw, sx, sy, sw, sw, cell=6)
        else:
            draw.rectangle([sx, sy, sx + sw - 1, sy + sw - 1], fill=(r, g, b, 255))
        draw.rectangle([sx, sy, sx + sw - 1, sy + sw - 1], outline=(90, 96, 110, 255), width=1)
        draw.text((sx + 2, sy + 2), f"{i}", fill=(255, 255, 255, 220) if (r + g + b) < 380 else (20, 20, 25, 255), font=font)

    canvas.save(PREVIEW_OUT)


def main():
    frames = parse_frames()
    diffs = verify_frames(frames)
    write_idx4(frames)
    write_strip_png(frames)
    rgb565_hex = update_palette_bank_60()
    generate_preview(frames)

    print("SUCCESS: mob_slime v7 generated")
    print(f"  IDX4: {IDX_OUT} ({IDX_OUT.stat().st_size} bytes)")
    print(f"  PNG:  {PNG_OUT}")
    print(f"  PREV: {PREVIEW_OUT}")
    print(f"  BANK 60 RGB565: {rgb565_hex}")
    print("  Unique frames: 12/12")
    print("  Consecutive pixel-diffs (out of 256 px):")
    for a, b, d in diffs:
        print(f"    f{a} -> f{b}: {d} px changed")


if __name__ == "__main__":
    main()
