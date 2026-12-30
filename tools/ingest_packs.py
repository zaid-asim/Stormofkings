#!/usr/bin/env python3
"""
Zaid Asim (Storm of Kings) — Deterministic Asset Ingestion & OKLab Transcoder
Pure Python 3 + Pillow (zero numpy dependency).

Mandates (docs/07_ASSET_AND_AUDIO_INGESTION.md):
- Zero raw PNGs shipped at runtime: emits native C99 IDX4 (1 byte/px, 0..15)
  ready for tools/rpak_packer.c (4bpp, low nibble = even X, high nibble = odd X).
- Strict perspective filter: ONLY 2D_TopDown/ and orthogonal 16x16 sheets.
  Unconditionally rejects any Isometric/, neon_flicker/, thrusters/, COUPON.
- Unified perceptual OKLab palette remapping against master_palettes.json (RGB565).
- Hard binary alpha (alpha < 128 -> Index 0 transparent).
- Auto-anchor foot alignment for characters/mobs/Stalkers.
- Emits side-by-side 8x audit PNG: build/ingestion_audit/original_vs_c99_4bpp_8x.png
"""

from __future__ import annotations

import argparse
import json
import math
import os
import struct
import sys
from pathlib import Path
from typing import Callable, Dict, List, Optional, Sequence, Tuple

from PIL import Image, ImageDraw, ImageFont

REPO_ROOT = Path(__file__).resolve().parent.parent
RAW_ROOT = REPO_ROOT / "build" / "raw_unpacked"
PALETTES_JSON = REPO_ROOT / "assets_src" / "palettes" / "master_palettes.json"
MANIFEST_JSON = REPO_ROOT / "assets_src" / "manifest.json"
OUT_DIR = REPO_ROOT / "assets_src" / "tier1_16px"
AUDIT_DIR = REPO_ROOT / "build" / "ingestion_audit"

FORBIDDEN_TOKENS = (
    "/isometric/",
    "gif_isometric",
    "neon_flicker",
    "thrusters",
    "coupon.png",
    "_full_pack_",
    "__macosx",
)


def assert_safe_source(path: Path) -> None:
    s = str(path).replace("\\", "/").lower()
    for tok in FORBIDDEN_TOKENS:
        if tok in s:
            raise ValueError(f"REJECTED by perspective/anti-slop filter ({tok}): {path}")
    if path.name.startswith("._"):
        raise ValueError(f"REJECTED macOS metadata file: {path}")
    if not path.is_file():
        raise FileNotFoundError(f"Missing source asset: {path}")


def rgb565_to_rgb8(val: int) -> Tuple[int, int, int]:
    r5 = (val >> 11) & 0x1F
    g6 = (val >> 5) & 0x3F
    b5 = val & 0x1F
    r = (r5 * 255 + 15) // 31
    g = (g6 * 255 + 31) // 63
    b = (b5 * 255 + 15) // 31
    return (r, g, b)


def rgb8_to_rgb565(r: int, g: int, b: int) -> int:
    r5 = (r * 31 + 127) // 255
    g6 = (g * 63 + 127) // 255
    b5 = (b * 31 + 127) // 255
    return (r5 << 11) | (g6 << 5) | b5


def rgb565_to_hex(val: int) -> str:
    r, g, b = rgb565_to_rgb8(val)
    return f"#{r:02X}{g:02X}{b:02X}"


MASTER_BANK_COUNT = 26  # Banks 0..25 are sacred (day/dusk/night + customization ramps)
MAX_PALETTE_BANKS = 128


def _srgb_to_linear(c: int) -> float:
    x = c / 255.0
    if x <= 0.04045:
        return x / 12.92
    return ((x + 0.055) / 1.055) ** 2.4


_LIN_LUT: List[float] = [_srgb_to_linear(i) for i in range(256)]


def rgb_to_oklab(r: int, g: int, b: int) -> Tuple[float, float, float]:
    lr = _LIN_LUT[r]
    lg = _LIN_LUT[g]
    lb = _LIN_LUT[b]

    l = 0.4122214708 * lr + 0.5363325363 * lg + 0.0514459929 * lb
    m = 0.2119034982 * lr + 0.6806995451 * lg + 0.1073969566 * lb
    s = 0.0883024619 * lr + 0.2817188376 * lg + 0.6299787005 * lb

    l_ = l ** (1.0 / 3.0) if l > 0.0 else 0.0
    m_ = m ** (1.0 / 3.0) if m > 0.0 else 0.0
    s_ = s ** (1.0 / 3.0) if s > 0.0 else 0.0

    L = 0.2104542553 * l_ + 0.7936177850 * m_ - 0.0040720468 * s_
    a = 1.9779984951 * l_ - 2.4285922050 * m_ + 0.4505937099 * s_
    bb = 0.0259040371 * l_ + 0.7827717662 * m_ - 0.8086757660 * s_
    return (L, a, bb)


def _oklab_dist_sq(p: Tuple[float, float, float], q: Tuple[float, float, float]) -> float:
    dL = p[0] - q[0]
    da = p[1] - q[1]
    db = p[2] - q[2]
    return dL * dL + (da * da + db * db) * 2.4


def extract_exact_or_kmeans_palette(
    images: Sequence[Image.Image],
    max_colors: int = 15,
    force_opaque: bool = False,
) -> Tuple[List[int], Dict[str, object]]:
    """
    Build a dedicated 16-color RGB565 palette bank (Index 0 = transparent 0x0000).
    - If opaque pixels contain <= max_colors unique RGB565 colors, preserve EVERY
      EXACT ORIGINAL COLOR 1:1 (zero distortion!).
    - Otherwise, run deterministic OKLab k-means (medoid-snapped) exclusively on
      this asset's pixels, pinning its darkest outline pixel and brightest highlight
      pixel so silhouettes and glints never wash out.
    """
    if max_colors < 1 or max_colors > 15:
        raise ValueError(f"max_colors must be 1..15, got {max_colors}")

    unique_rgb8: set[Tuple[int, int, int]] = set()
    freq565: Dict[int, int] = {}
    for im in images:
        rgba = im.convert("RGBA")
        w, h = rgba.size
        px = rgba.load()
        for y in range(h):
            for x in range(w):
                r, g, b, a = px[x, y]
                if force_opaque or a >= 128:
                    unique_rgb8.add((r, g, b))
                    c565 = rgb8_to_rgb565(r, g, b)
                    freq565[c565] = freq565.get(c565, 0) + 1

    if not freq565:
        return [0] * 16, {
            "mode": "empty",
            "unique_rgb8": 0,
            "unique_rgb565": 0,
            "used_slots": 0,
        }

    # Deterministic order: sort by RGB565 value before computing OKLab
    items: List[Tuple[int, int, Tuple[float, float, float]]] = []
    for c565 in sorted(freq565.keys()):
        rgb = rgb565_to_rgb8(c565)
        items.append((c565, freq565[c565], rgb_to_oklab(*rgb)))

    if len(items) <= max_colors:
        ordered = sorted(items, key=lambda it: (it[2][0], it[0]))
        bank = [0] + [it[0] for it in ordered]
        while len(bank) < 16:
            bank.append(0)
        return bank, {
            "mode": "exact",
            "unique_rgb8": len(unique_rgb8),
            "unique_rgb565": len(items),
            "used_slots": len(ordered),
        }

    # Pin darkest (lowest L, tie-break highest freq) and brightest (highest L, tie-break highest freq)
    darkest_idx = min(range(len(items)), key=lambda i: (items[i][2][0], -items[i][1], items[i][0]))
    brightest_idx = max(range(len(items)), key=lambda i: (items[i][2][0], items[i][1], -items[i][0]))

    chosen: List[int] = [darkest_idx]
    if brightest_idx != darkest_idx:
        chosen.append(brightest_idx)

    # Deterministic farthest-point seeding weighted slightly by log(freq + 1)
    while len(chosen) < max_colors:
        best_i = -1
        best_score = -1.0
        for i, (_, cnt, lab) in enumerate(items):
            if i in chosen:
                continue
            min_d = min(_oklab_dist_sq(lab, items[c][2]) for c in chosen)
            score = min_d * (1.0 + 0.15 * math.log1p(cnt))
            if score > best_score:
                best_score = score
                best_i = i
        if best_i < 0:
            break
        chosen.append(best_i)

    centroids: List[Tuple[float, float, float]] = [items[i][2] for i in chosen]
    pinned = 2 if brightest_idx != darkest_idx else 1

    # Deterministic frequency-weighted OKLab k-means (16 iterations)
    for _ in range(16):
        clusters: List[List[int]] = [[] for _ in range(len(centroids))]
        for i, (_, _, lab) in enumerate(items):
            best_k = 0
            best_d = _oklab_dist_sq(lab, centroids[0])
            for k in range(1, len(centroids)):
                d = _oklab_dist_sq(lab, centroids[k])
                if d < best_d:
                    best_d = d
                    best_k = k
            clusters[best_k].append(i)

        changed = False
        new_centroids = list(centroids)
        for k in range(pinned, len(centroids)):
            members = clusters[k]
            if not members:
                continue
            tw = sum(items[i][1] for i in members)
            mL = sum(items[i][2][0] * items[i][1] for i in members) / tw
            ma = sum(items[i][2][1] * items[i][1] for i in members) / tw
            mb = sum(items[i][2][2] * items[i][1] for i in members) / tw
            cand = (mL, ma, mb)
            if _oklab_dist_sq(cand, centroids[k]) > 1e-10:
                changed = True
            new_centroids[k] = cand
        centroids = new_centroids
        if not changed:
            break

    # Final assignment & snap each non-pinned centroid to its nearest actual RGB565 medoid
    selected_c565: List[int] = [items[darkest_idx][0]]
    seen_c565 = {items[darkest_idx][0]}
    if brightest_idx != darkest_idx:
        selected_c565.append(items[brightest_idx][0])
        seen_c565.add(items[brightest_idx][0])

    for k in range(pinned, len(centroids)):
        best_i = min(
            (i for i in range(len(items)) if items[i][0] not in seen_c565),
            key=lambda i: (_oklab_dist_sq(items[i][2], centroids[k]), -items[i][1], items[i][0]),
            default=-1,
        )
        if best_i >= 0:
            c = items[best_i][0]
            selected_c565.append(c)
            seen_c565.add(c)

    # Sort selected exact RGB565 colors by OKLab lightness ascending
    selected_c565.sort(key=lambda c: (rgb_to_oklab(*rgb565_to_rgb8(c))[0], c))
    bank = [0] + selected_c565
    while len(bank) < 16:
        bank.append(0)
    return bank, {
        "mode": "oklab_kmeans",
        "unique_rgb8": len(unique_rgb8),
        "unique_rgb565": len(items),
        "used_slots": len(selected_c565),
    }


class OKLabPaletteMapper:
    """Fast pure-Python OKLab nearest-color matcher with per-bank memoization."""

    def __init__(self, palettes_json_path: Path) -> None:
        raw = json.loads(palettes_json_path.read_text(encoding="utf-8"))
        self.raw_json = raw
        self.banks_rgb: List[List[Tuple[int, int, int]]] = []
        self.banks_oklab: List[List[Tuple[float, float, float]]] = []
        for bank in raw["banks"]:
            rgbs = [rgb565_to_rgb8(int(v, 16)) for v in bank["rgb565"]]
            self.banks_rgb.append(rgbs)
            self.banks_oklab.append([rgb_to_oklab(*c) for c in rgbs])
        self._cache: Dict[Tuple[int, bool, Optional[Tuple[int, ...]], int, int, int], int] = {}

    def set_bank(self, bank_id: int, rgb565_list: Sequence[int]) -> None:
        if len(rgb565_list) != 16:
            raise ValueError(f"Palette bank must have 16 entries, got {len(rgb565_list)}")
        rgbs = [rgb565_to_rgb8(v) for v in rgb565_list]
        labs = [rgb_to_oklab(*c) for c in rgbs]
        while len(self.banks_rgb) <= bank_id:
            self.banks_rgb.append([(0, 0, 0)] * 16)
            self.banks_oklab.append([(0.0, 0.0, 0.0)] * 16)
        self.banks_rgb[bank_id] = rgbs
        self.banks_oklab[bank_id] = labs
        self._cache.clear()

    def map_pixel(
        self,
        r: int,
        g: int,
        b: int,
        a: int,
        bank_id: int,
        avoid_outline: bool = False,
        allowed_indices: Optional[Sequence[int]] = None,
    ) -> int:
        if a < 128:
            return 0
        allowed_key = tuple(allowed_indices) if allowed_indices is not None else None
        key = (bank_id, avoid_outline, allowed_key, r, g, b)
        hit = self._cache.get(key)
        if hit is not None:
            return hit

        L, oa, ob = rgb_to_oklab(r, g, b)
        pals = self.banks_oklab[bank_id]
        candidates = allowed_indices if allowed_indices is not None else range(2 if avoid_outline else 1, 16)
        best_i = candidates[0] if isinstance(candidates, (list, tuple)) else next(iter(candidates))
        best_d = 1e9
        for i in candidates:
            pL, pa, pb = pals[i]
            dL = L - pL
            da = oa - pa
            db = ob - pb
            # Chroma emphasis keeps neutral greys/skin from snapping to orange/green accents
            d = dL * dL + (da * da + db * db) * 2.4
            if d < best_d:
                best_d = d
                best_i = i
        self._cache[key] = best_i
        return best_i

    def quantize_image(
        self,
        im: Image.Image,
        bank_id: int,
        avoid_outline: bool = False,
        force_opaque: bool = False,
        allowed_indices: Optional[Sequence[int]] = None,
    ) -> List[int]:
        rgba = im.convert("RGBA")
        w, h = rgba.size
        px = rgba.load()
        out = [0] * (w * h)
        for y in range(h):
            row = y * w
            for x in range(w):
                r, g, b, a = px[x, y]
                if force_opaque:
                    a = 255
                out[row + x] = self.map_pixel(
                    r, g, b, a, bank_id,
                    avoid_outline=avoid_outline,
                    allowed_indices=allowed_indices,
                )
        return out

    def indices_to_rgba(self, indices: Sequence[int], w: int, h: int, bank_id: int) -> Image.Image:
        rgbs = self.banks_rgb[bank_id]
        img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        px = img.load()
        for y in range(h):
            row = y * w
            for x in range(w):
                idx = indices[row + x]
                if idx == 0:
                    px[x, y] = (0, 0, 0, 0)
                else:
                    r, g, b = rgbs[idx]
                    px[x, y] = (r, g, b, 255)
        return img


def write_idx4(path: Path, w: int, h: int, frames: Sequence[Sequence[int]]) -> None:
    fc = len(frames)
    header = b"IDX4" + struct.pack("<HHBB", w, h, fc, 0)
    buf = bytearray(header)
    for f in frames:
        if len(f) != w * h:
            raise ValueError(f"Frame size mismatch for {path}: got {len(f)}, expected {w*h}")
        buf.extend(int(c) & 0x0F for c in f)
    path.write_bytes(buf)


def write_strip_png(path: Path, frame_imgs: Sequence[Image.Image]) -> None:
    if not frame_imgs:
        return
    w, h = frame_imgs[0].size
    strip = Image.new("RGBA", (w * len(frame_imgs), h), (0, 0, 0, 0))
    for i, fi in enumerate(frame_imgs):
        strip.paste(fi, (i * w, 0))
    strip.save(path, "PNG")


def opaque_bbox(im: Image.Image) -> Optional[Tuple[int, int, int, int]]:
    rgba = im.convert("RGBA")
    w, h = rgba.size
    px = rgba.load()
    min_x, min_y = w, h
    max_x, max_y = -1, -1
    for y in range(h):
        for x in range(w):
            if px[x, y][3] >= 128:
                if x < min_x:
                    min_x = x
                if y < min_y:
                    min_y = y
                if x > max_x:
                    max_x = x
                if y > max_y:
                    max_y = y
    if max_x < 0:
        return None
    return (min_x, min_y, max_x + 1, max_y + 1)


def place_with_foot_anchor(
    src_cell: Image.Image,
    target_w: int,
    target_h: int,
    anchor_x: int,
    anchor_y: int,
    allow_scale: bool = True,
) -> Image.Image:
    """
    Auto-anchor foot alignment:
    Crops tight to alpha>=128 bbox, optionally scales with NEAREST ONLY if wider/taller
    than target canvas, then places lowest opaque row on anchor_y and horizontal center on anchor_x.
    """
    bb = opaque_bbox(src_cell)
    if bb is None:
        return Image.new("RGBA", (target_w, target_h), (0, 0, 0, 0))
    crop = src_cell.convert("RGBA").crop(bb)
    cw, ch = crop.size

    # Reserve 1px top padding where possible
    max_w = target_w
    max_h = max(1, anchor_y + 1)
    if allow_scale and (cw > max_w or ch > max_h):
        scale = min(max_w / float(cw), max_h / float(ch))
        nw = max(1, int(round(cw * scale)))
        nh = max(1, int(round(ch * scale)))
        crop = crop.resize((nw, nh), Image.NEAREST)
        cw, ch = crop.size

    canvas = Image.new("RGBA", (target_w, target_h), (0, 0, 0, 0))
    dx = anchor_x - (cw // 2)
    dy = (anchor_y + 1) - ch
    # Clamp gently into target bounds
    dx = max(0, min(target_w - cw, dx)) if cw <= target_w else (target_w - cw) // 2
    dy = max(0, min(target_h - ch, dy)) if ch <= target_h else (target_h - ch)
    canvas.paste(crop, (dx, dy), crop)
    return canvas


def load_strip_cells(path: Path, cell_w: int, cell_h: int, row: int = 0) -> List[Image.Image]:
    assert_safe_source(path)
    im = Image.open(path).convert("RGBA")
    cols = im.size[0] // cell_w
    out = []
    for c in range(cols):
        out.append(im.crop((c * cell_w, row * cell_h, (c + 1) * cell_w, (row + 1) * cell_h)))
    return out


def resample_frames(frames: Sequence[Image.Image], count: int) -> List[Image.Image]:
    if len(frames) == count:
        return list(frames)
    out = []
    n = len(frames)
    for i in range(count):
        idx = (i * n) // count
        out.append(frames[min(idx, n - 1)])
    return out


def add_gem_glint_bob_frames(
    base_idx: List[int],
    w: int,
    h: int,
    frame_count: int = 8,
    glint_idx: int = 15,
    glint_min_idx: int = 9,
) -> List[List[int]]:
    """Generate gentle 1px vertical bob + diagonal specular twinkle sweep."""
    frames: List[List[int]] = []
    bob_seq = [0, 0, -1, -1, -1, 0, 0, 0]
    for fi in range(frame_count):
        dy = bob_seq[fi % len(bob_seq)]
        f = [0] * (w * h)
        for y in range(h):
            sy = y - dy
            if sy < 0 or sy >= h:
                continue
            for x in range(w):
                c = base_idx[sy * w + x]
                if c != 0:
                    f[y * w + x] = c
        # Subtle glint sparkle inside opaque area on frames 1..3
        if fi in (1, 2, 3):
            diag = 5 + fi * 3
            for y in range(h):
                for x in range(w):
                    if f[y * w + x] != 0 and abs((x + y) - diag) == 0 and x < w - 2 and y > 1:
                        # Only brighten already-bright pixels
                        if f[y * w + x] >= glint_min_idx:
                            f[y * w + x] = glint_idx
        frames.append(f)
    return frames


def add_crack_damage_frames(base_idx: List[int], w: int, h: int) -> List[List[int]]:
    """3-stage diggable rock frames: intact, lightly cracked, heavily cracked."""
    f0 = list(base_idx)
    f1 = list(base_idx)
    f2 = list(base_idx)
    cracks_1 = [(4, 3), (5, 4), (6, 5), (7, 5), (8, 6), (8, 7), (9, 8)]
    cracks_2 = cracks_1 + [
        (3, 8), (4, 9), (5, 9), (6, 10), (7, 11),
        (10, 4), (11, 5), (10, 6), (9, 7), (10, 9), (11, 10), (12, 11),
    ]
    for x, y in cracks_1:
        f1[y * w + x] = 1
        if x + 1 < w:
            f1[y * w + x + 1] = 2
    for x, y in cracks_2:
        f2[y * w + x] = 1
        if y + 1 < h and f2[(y + 1) * w + x] > 3:
            f2[(y + 1) * w + x] = 2
    return [f0, f1, f2]


def make_checker(w: int, h: int, tile: int = 8) -> Image.Image:
    bg = Image.new("RGBA", (w, h), (42, 40, 52, 255))
    px = bg.load()
    for y in range(h):
        for x in range(w):
            if ((x // tile) + (y // tile)) & 1:
                px[x, y] = (58, 56, 70, 255)
    return bg


def build_audit_sheet(entries: Sequence[Tuple[str, Image.Image, Image.Image, str]], out_path: Path) -> None:
    """
    Side-by-side 8x zoomed audit image:
    Original PNG (left) vs OKLab-remapped C99 4bpp Indexed (right).
    """
    scale = 8
    cols = 2
    rows = (len(entries) + cols - 1) // cols
    cell_w = 520
    cell_h = 300
    pad_top = 48
    canvas = Image.new("RGBA", (cols * cell_w + 24, pad_top + rows * cell_h + 16), (22, 20, 28, 255))
    draw = ImageDraw.Draw(canvas)
    try:
        font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf", 14)
        font_sm = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 12)
    except Exception:
        font = ImageFont.load_default()
        font_sm = font

    draw.text(
        (16, 14),
        "PROJECT RELIC — INGESTION AUDIT (8x NEAREST): ORIGINAL PNG [LEFT]  vs  C99 4BPP OKLAB [RIGHT]",
        fill=(245, 224, 150, 255),
        font=font,
    )

    for i, (name, orig_im, idx_im, meta) in enumerate(entries):
        col = i % cols
        row = i // cols
        ox = 12 + col * cell_w
        oy = pad_top + row * cell_h

        draw.rectangle((ox + 2, oy + 2, ox + cell_w - 6, oy + cell_h - 6), fill=(30, 28, 38, 255), outline=(88, 82, 108, 255))
        draw.text((ox + 12, oy + 8), f"{name}", fill=(255, 250, 230, 255), font=font)
        draw.text((ox + 12, oy + 26), meta, fill=(176, 180, 205, 255), font=font_sm)

        # Render both previews scaled 8x (cap box at 230x230 if large source)
        for side, src in enumerate((orig_im, idx_im)):
            sw, sh = src.size
            s = scale if (sw * scale <= 228 and sh * scale <= 228) else max(1, min(228 // sw, 228 // sh))
            up = src.resize((sw * s, sh * s), Image.NEAREST)
            bx = ox + 16 + side * 246
            by = oy + 54
            chk = make_checker(228, 228, 8)
            px = bx + (228 - up.size[0]) // 2
            py = by + (228 - up.size[1]) // 2
            canvas.paste(chk, (bx, by))
            canvas.paste(up, (px, py), up)
            draw.rectangle((bx, by, bx + 228, by + 228), outline=(120, 114, 145, 255))

    out_path.parent.mkdir(parents=True, exist_ok=True)
    canvas.save(out_path, "PNG")


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Zaid Asim deterministic asset ingestion & OKLab/exact-color transcoder"
    )
    parser.add_argument(
        "--exact-palettes",
        action="store_true",
        help="Build dedicated per-asset 16-color banks (1:1 exact if <=15 colors, else OKLab k-means) starting at bank 26+",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Report palette preservation stats without overwriting tier1_16px/, master_palettes.json, or manifest.json",
    )
    args = parser.parse_args()

    mapper = OKLabPaletteMapper(PALETTES_JSON)
    manifest = json.loads(MANIFEST_JSON.read_text(encoding="utf-8"))
    by_name: Dict[str, dict] = {a["name"]: a for a in manifest["assets"]}

    if not args.dry_run:
        OUT_DIR.mkdir(parents=True, exist_ok=True)
        AUDIT_DIR.mkdir(parents=True, exist_ok=True)

    # Preserve sacred master banks 0..25 intact
    master_banks = list(mapper.raw_json["banks"][:MASTER_BANK_COUNT])
    next_bank_id = MASTER_BANK_COUNT
    per_asset_banks: List[dict] = []

    def allocate_exact_bank(
        name: str,
        images: Sequence[Image.Image],
        force_opaque: bool = False,
    ) -> Tuple[int, Dict[str, object]]:
        nonlocal next_bank_id
        if next_bank_id >= MAX_PALETTE_BANKS:
            raise RuntimeError(f"Exceeded MAX_PALETTE_BANKS ({MAX_PALETTE_BANKS})")
        bank_vals, info = extract_exact_or_kmeans_palette(images, max_colors=15, force_opaque=force_opaque)
        bank_id = next_bank_id
        next_bank_id += 1
        mapper.set_bank(bank_id, bank_vals)
        per_asset_banks.append(
            {
                "id": bank_id,
                "name": name,
                "hex": [rgb565_to_hex(v) for v in bank_vals],
                "rgb565": [f"0x{v:04X}" for v in bank_vals],
            }
        )
        return bank_id, info

    lg = RAW_ROOT / "Lantern_Gate_Free_v3.4" / "Lantern_Gate_Free" / "2D_TopDown"
    slime_dir = (
        RAW_ROOT
        / "craftpix-net-788364-free-slime-mobs-pixel-art-top-down-sprite-pack"
        / "PNG"
        / "Slime1"
        / "Without_shadow"
    )
    vamp_base = (
        RAW_ROOT
        / "craftpix-net-208004-free-vampire-4-direction-pixel-character-sprite-pack"
        / "PNG"
    )
    bridges_png = (
        RAW_ROOT
        / "craftpix-net-668008-free-bridges-top-down-pixel-art-asset-pack"
        / "PNG_n_Tiled"
        / "Bridges.png"
    )

    audit_entries: List[Tuple[str, Image.Image, Image.Image, str]] = []
    ingested_names: List[str] = []

    def commit_asset(
        name: str,
        src_preview: Image.Image,
        target_frames_rgba: List[Image.Image],
        avoid_outline: bool = False,
        force_opaque: bool = False,
        allowed_indices: Optional[Sequence[int]] = None,
        custom_idx_frames: Optional[List[List[int]]] = None,
        note: str = "",
        exact_pal_override: Optional[Tuple[int, Dict[str, object]]] = None,
    ) -> None:
        spec = by_name[name]
        w = spec["width_px"]
        h = spec["height_px"]
        fc = spec["frame_count"]
        pal_id = spec["default_palette"]
        pal_info: Optional[Dict[str, object]] = None
        use_avoid_outline = avoid_outline
        use_allowed = allowed_indices

        if args.exact_palettes:
            if exact_pal_override is not None:
                pal_id, pal_info = exact_pal_override
            elif target_frames_rgba:
                pal_id, pal_info = allocate_exact_bank(name, target_frames_rgba, force_opaque=force_opaque)
            spec["default_palette"] = pal_id
            # Dedicated per-asset banks can use every allocated slot directly without master-bank hue restrictions
            use_avoid_outline = False
            use_allowed = None

        if custom_idx_frames is not None:
            idx_frames = custom_idx_frames
        else:
            if len(target_frames_rgba) != fc:
                raise ValueError(f"{name}: frame count {len(target_frames_rgba)} != manifest {fc}")
            idx_frames = [
                mapper.quantize_image(
                    im, pal_id,
                    avoid_outline=use_avoid_outline,
                    force_opaque=force_opaque,
                    allowed_indices=use_allowed,
                )
                for im in target_frames_rgba
            ]

        if len(idx_frames) != fc:
            raise ValueError(f"{name}: idx frame count {len(idx_frames)} != manifest {fc}")

        rgba_frames = [mapper.indices_to_rgba(f, w, h, pal_id) for f in idx_frames]
        if not args.dry_run:
            idx_path = REPO_ROOT / spec["idx_file"]
            png_path = REPO_ROOT / spec["png_file"]
            write_idx4(idx_path, w, h, idx_frames)
            write_strip_png(png_path, rgba_frames)

        pal_summary = ""
        if pal_info is not None:
            pal_summary = (
                f"[{pal_info['mode']} "
                f"rgb8={pal_info['unique_rgb8']} "
                f"rgb565={pal_info['unique_rgb565']} "
                f"slots={pal_info['used_slots']}/15] "
            )
        meta = f"{w}x{h} x{fc}f | PAL={pal_id} | anchor=({spec['anchor_x']},{spec['anchor_y']})"
        if note:
            meta += f" | {note}"
        audit_entries.append((name, src_preview, rgba_frames[0], meta))
        ingested_names.append(name)
        tag = "[DRY]" if args.dry_run else "[OK] "
        print(f"{tag} {name:<20s} {w:2d}x{h:2d} x{fc:2d}f  PAL={pal_id:3d}  {pal_summary}{note}")

    # 1. Signpost (fixes opaque background bug — now crisp transparent Index 0!)
    p_sign = lg / "objects" / "16" / "signpost.png"
    assert_safe_source(p_sign)
    im_sign = Image.open(p_sign).convert("RGBA")
    commit_asset("tile_signpost", im_sign, [im_sign], note="LanternGate objects/16/signpost.png")

    # 2. Chests (closed & open, transparent bg)
    for name, fname in [
        ("tile_chest_closed", "chest_wood.png"),
        ("tile_chest_open", "chest_wood_open.png"),
    ]:
        p = lg / "objects" / "16" / fname
        assert_safe_source(p)
        im = Image.open(p).convert("RGBA")
        commit_asset(name, im, [im], note=f"LanternGate objects/16/{fname}")

    # 3. Animated Torch / Brazier (brazier_strip.png has 66% transparent bg unlike opaque wall_torch_strip.png!)
    p_torch = lg / "objects" / "animated" / "brazier_strip.png"
    torch_frames = load_strip_cells(p_torch, 16, 16, row=0)
    commit_asset("tile_torch", torch_frames[0], torch_frames, note="LanternGate brazier_strip.png (transparent)")

    # 4. Pillar (transparent bg outside stone column — restrict to neutral stone indices!)
    p_pillar = lg / "objects" / "16" / "pillar_bottom.png"
    assert_safe_source(p_pillar)
    im_pillar = Image.open(p_pillar).convert("RGBA")
    commit_asset(
        "tile_pillar", im_pillar, [im_pillar],
        allowed_indices=(1, 6, 7, 8, 15),
        note="pillar_bottom.png (stone ramp)",
    )

    # 5. Dungeon Floor (calm slate stone floor, avoid index 1 dark outline & brown/orange hues!)
    p_dfloor = lg / "tiles" / "16" / "floor_stone_1.png"
    assert_safe_source(p_dfloor)
    im_dfloor = Image.open(p_dfloor).convert("RGBA")
    commit_asset(
        "tile_dung_floor", im_dfloor, [im_dfloor],
        force_opaque=True,
        allowed_indices=(2, 3, 4, 10, 11),
        note="floor_stone_1 (calm slate)",
    )

    # 6. Dungeon Wall (slate bricks, avoid garish purple/yellow)
    p_dwall = lg / "tiles" / "16" / "wall_brick_1.png"
    assert_safe_source(p_dwall)
    im_dwall = Image.open(p_dwall).convert("RGBA")
    commit_asset(
        "tile_dung_wall", im_dwall, [im_dwall],
        force_opaque=True,
        allowed_indices=(1, 2, 3, 4, 10, 11, 12),
        note="wall_brick_1 (slate ramp)",
    )

    # 7. Stairs Up & Down (neutral stone indices so stairs stay clean carved limestone)
    for name, fname in [
        ("tile_stairs_n_up", "stairs_up.png"),
        ("tile_stairs_s_down", "stairs_down.png"),
    ]:
        p = lg / "tiles" / "16" / fname
        assert_safe_source(p)
        im = Image.open(p).convert("RGBA")
        commit_asset(
            name, im, [im],
            force_opaque=True,
            allowed_indices=(1, 6, 7, 8, 15),
            note=f"{fname} (stone ramp)",
        )

    # 8. Bridge Deck (seamless blue-slate cobblestone bridge deck from CraftPix Bridges.png)
    assert_safe_source(bridges_png)
    br_sheet = Image.open(bridges_png).convert("RGBA")
    im_bridge = br_sheet.crop((112, 224, 112 + 16, 224 + 16))
    commit_asset(
        "tile_bridge_deck", im_bridge, [im_bridge],
        force_opaque=True,
        allowed_indices=(6, 7, 8, 15),
        note="Bridges.png @(112,224) cobble",
    )

    # 9. Sandstone (3 damage stages from LanternGate floor_dirt_2.png)
    p_sand = lg / "tiles" / "16" / "floor_dirt_2.png"
    assert_safe_source(p_sand)
    im_sand = Image.open(p_sand).convert("RGBA")
    if args.exact_palettes:
        sand_pal_pair = allocate_exact_bank("tile_dung_sandstone", [im_sand], force_opaque=True)
        sand_base = mapper.quantize_image(im_sand, sand_pal_pair[0], avoid_outline=False, force_opaque=True)
    else:
        sand_pal_pair = None
        sand_base = mapper.quantize_image(im_sand, by_name["tile_dung_sandstone"]["default_palette"], avoid_outline=True, force_opaque=True)
    sand_frames = add_crack_damage_frames(sand_base, 16, 16)
    commit_asset(
        "tile_dung_sandstone", im_sand, [],
        custom_idx_frames=sand_frames,
        exact_pal_override=sand_pal_pair,
        note="floor_dirt_2 + cracks",
    )

    # 10. Mob: Slime (12 frames, 16x16, anchor (8,14), 1:1 crop skipping stray top bubbles so face stays crisp!)
    slime_idle = load_strip_cells(slime_dir / "Slime1_Idle_without_shadow.png", 64, 64, row=0)
    slime_walk = load_strip_cells(slime_dir / "Slime1_Walk_without_shadow.png", 64, 64, row=0)
    slime_raw = list(slime_idle[:6]) + resample_frames(slime_walk, 6)
    # Crop main slime body directly (24, 24, 40, 40) -> crisp 1:1 16x16 with zero downscale blur!
    slime_frames = [place_with_foot_anchor(c.crop((23, 24, 41, 40)), 16, 16, 8, 14, allow_scale=False) for c in slime_raw]
    slime_prev = slime_idle[0].crop((16, 16, 48, 48))
    commit_asset("mob_slime", slime_prev, slime_frames, note="Slime1 1:1 body crop (no blur)")

    # 11. Stalkers: Hunter, Trapper, Lurker (24 frames each, 24x32, anchor (12,30))
    for name, vdir, allowed, pre_crop in [
        ("stalker_hunter", "Vampires1", (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 15), None),
        ("stalker_trapper", "Vampires2", None, None),
        # Center-crop Lurker to trim extreme outer wingtips so silhouette stays imposing (24x23 instead of 24x16)
        ("stalker_lurker", "Vampires3", None, (17, 16, 47, 45)),
    ]:
        vd = vamp_base / vdir / "Without_shadow"
        idle_f = load_strip_cells(vd / f"{vdir}_Idle_without_shadow.png", 64, 64, row=0)
        walk_f = load_strip_cells(vd / f"{vdir}_Walk_without_shadow.png", 64, 64, row=0)
        run_f = load_strip_cells(vd / f"{vdir}_Run_without_shadow.png", 64, 64, row=0)
        atk_f = load_strip_cells(vd / f"{vdir}_Attack_without_shadow.png", 64, 64, row=0)
        raw_24 = list(idle_f[:4]) + list(walk_f[:6]) + list(run_f[:8]) + resample_frames(atk_f, 6)
        if pre_crop is not None:
            raw_24 = [c.crop(pre_crop) for c in raw_24]
        placed = [place_with_foot_anchor(c, 24, 32, 12, 30, allow_scale=True) for c in raw_24]
        prev = idle_f[0].crop((12, 12, 52, 52))
        commit_asset(name, prev, placed, allowed_indices=allowed, note=f"{vdir} 4+6+8+6f")

    # 12. Mob: Bone Guard (12 frames, 16x16, anchor (8,15), LanternGate bone_walker)
    bw_dir = lg / "characters" / "bone_walker" / "strips"
    bw_idle = load_strip_cells(bw_dir / "idle_down.png", 16, 16, row=0)
    bw_walk = load_strip_cells(bw_dir / "walk_down.png", 16, 16, row=0)
    bw_atk = load_strip_cells(bw_dir / "attack_down.png", 16, 16, row=0)
    bw_raw = list(bw_idle[:4]) + list(bw_walk[:6]) + [bw_atk[0], bw_atk[2]]
    bw_frames = [place_with_foot_anchor(c, 16, 16, 8, 15, allow_scale=False) for c in bw_raw]
    commit_asset("mob_bone_guard", bw_idle[0], bw_frames, note="bone_walker 4+6+2f")

    # 13. Loot Items (8 frames each, 16x16 bob + twinkle glint)
    # Use gem_ruby_round.png for loot_gem because PAL_UI_AND_WEAPONS has a rich crimson ramp (no green!)
    for name, fname in [
        ("loot_gem", "gem_ruby_round.png"),
        ("loot_relic", "amulet_gold_emerald.png"),
        ("loot_shard", "gem_sapphire_round.png"),
    ]:
        p = lg / "items" / "16" / fname
        assert_safe_source(p)
        im = Image.open(p).convert("RGBA")
        if args.exact_palettes:
            loot_pal_pair = allocate_exact_bank(name, [im], force_opaque=False)
            used_slots = int(loot_pal_pair[1]["used_slots"])
            base_idx = mapper.quantize_image(im, loot_pal_pair[0])
            glint_idx = max(1, used_slots)
            glint_min = max(1, used_slots - max(1, used_slots // 2))
            frames = add_gem_glint_bob_frames(base_idx, 16, 16, 8, glint_idx=glint_idx, glint_min_idx=glint_min)
        else:
            loot_pal_pair = None
            base_idx = mapper.quantize_image(im, by_name[name]["default_palette"])
            frames = add_gem_glint_bob_frames(base_idx, 16, 16, 8)
        commit_asset(
            name, im, [],
            custom_idx_frames=frames,
            exact_pal_override=loot_pal_pair,
            note=f"{fname} +8f bob/glint",
        )

    if args.exact_palettes and not args.dry_run:
        combined_banks = master_banks + per_asset_banks
        out_pal_json = dict(mapper.raw_json)
        out_pal_json["bank_count"] = len(combined_banks)
        out_pal_json["banks"] = combined_banks
        PALETTES_JSON.write_text(json.dumps(out_pal_json, indent=2) + "\n", encoding="utf-8")

        manifest["palette_count"] = len(combined_banks)
        MANIFEST_JSON.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
        print(
            f"\n[PALETTES] Wrote {len(combined_banks)} total banks "
            f"(master 0..{MASTER_BANK_COUNT - 1} preserved + {len(per_asset_banks)} per-asset banks) "
            f"-> {PALETTES_JSON} & {MANIFEST_JSON}"
        )

    if args.dry_run:
        print(
            f"\n[DRY-RUN] Verified {len(ingested_names)} assets "
            f"(would allocate {len(per_asset_banks)} banks: {MASTER_BANK_COUNT}..{next_bank_id - 1} "
            f"if --exact-palettes is run without --dry-run). Zero files modified."
        )
        return 0

    # Generate side-by-side 8x audit PNG
    audit_path = AUDIT_DIR / "original_vs_c99_4bpp_8x.png"
    build_audit_sheet(audit_entries, audit_path)
    print(f"\n[AUDIT] Saved {len(audit_entries)} side-by-side comparisons -> {audit_path}")
    print(f"[DONE] Ingested {len(ingested_names)} Tier 1 assets with {'exact/OKLab per-asset' if args.exact_palettes else 'OKLab master'} RGB565 palettes.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
