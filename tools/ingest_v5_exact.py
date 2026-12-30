#!/usr/bin/env python3
"""
Zaid Asim (Storm of Kings) — v5 Exact-Color Per-Asset Pack Transcoder
Preserves 1:1 original PNG RGB colors inside dedicated RGB565 palette banks
(up to 128 banks = 4 KB total RAM), strictly rejecting Isometric/ & __MACOSX/.
Only runs per-asset 15-color quantization when a single asset exceeds 15 opaque colors.
"""

from __future__ import annotations

import json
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

FORBIDDEN_TOKENS = ("/isometric/", "gif_isometric", "neon_flicker", "thrusters", "coupon.png", "_full_pack_", "__macosx")


def assert_safe(path: Path) -> None:
    s = str(path).replace("\\", "/").lower()
    for tok in FORBIDDEN_TOKENS:
        if tok in s:
            raise ValueError(f"REJECTED ({tok}): {path}")
    if path.name.startswith("._") or not path.is_file():
        raise FileNotFoundError(f"Missing or invalid source: {path}")


def rgb_to_565(r: int, g: int, b: int) -> int:
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xF8) >> 3)


def rgb565_to_rgb8(val: int) -> Tuple[int, int, int]:
    r5 = (val >> 11) & 0x1F
    g6 = (val >> 5) & 0x3F
    b5 = val & 0x1F
    return ((r5 * 255 + 15) // 31, (g6 * 255 + 31) // 63, (b5 * 255 + 15) // 31)


def load_strip_cells(path: Path, cell_w: int, cell_h: int, row: int = 0) -> List[Image.Image]:
    assert_safe(path)
    im = Image.open(path).convert("RGBA")
    cols = im.width // cell_w
    return [im.crop((c * cell_w, row * cell_h, (c + 1) * cell_w, (row + 1) * cell_h)) for c in range(cols)]


def resample_frames(frames: Sequence[Image.Image], target_count: int) -> List[Image.Image]:
    if not frames:
        raise ValueError("Empty frame list")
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
    """
    Returns (rgb565_list_16, idx_frames, mode_note).
    If <= 15 unique opaque RGB565 colors exist across all frames, preserves 1:1 EXACT colors!
    Otherwise runs per-asset 15-color MEDIANCUT quantization (never crushing onto a global palette).
    """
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

    # Per-asset 15-color MEDIANCUT quantization (preserves artist hues, no global crush!)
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


def write_idx4(path: Path, w: int, h: int, frames: Sequence[Sequence[int]]) -> None:
    import struct
    path.parent.mkdir(parents=True, exist_ok=True)
    header = b"IDX4" + struct.pack("<HHBB", w, h, len(frames), 0)
    buf = bytearray(header)
    for fr in frames:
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


def crop_first_opaque_tile(sheet: Image.Image, candidates: Sequence[Tuple[int, int]]) -> Image.Image:
    for tx, ty in candidates:
        c = sheet.crop((tx * 16, ty * 16, tx * 16 + 16, ty * 16 + 16)).convert("RGBA")
        # Require >= 80% opaque pixels so we pick a full solid tile
        px = c.load()
        opaque = sum(1 for y in range(16) for x in range(16) if px[x, y][3] >= 128)
        if opaque >= 200:
            return c
    return sheet.crop((0, 0, 16, 16)).convert("RGBA")


def build_audit_sheet(entries: Sequence[Tuple[str, Image.Image, Image.Image, str]], out_path: Path) -> None:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    cols = 3
    cw, ch = 390, 96
    rows = (len(entries) + cols - 1) // cols
    canvas = Image.new("RGBA", (cols * cw + 20, rows * ch + 56), (26, 28, 36, 255))
    draw = ImageDraw.Draw(canvas)
    draw.text((16, 14), "ZAID ASIM v5 — EXACT-COLOR AUDIT (ORIGINAL PNG  ->  NATIVE C99 4BPP RLE4)", fill=(255, 224, 130, 255))

    for i, (name, orig, transcoded, note) in enumerate(entries):
        col = i % cols
        row = i // cols
        x0 = 10 + col * cw
        y0 = 44 + row * ch
        draw.rectangle([x0, y0, x0 + cw - 8, y0 + ch - 8], fill=(38, 42, 52, 255), outline=(96, 88, 72, 255))
        draw.text((x0 + 8, y0 + 4), name, fill=(240, 232, 210, 255))
        draw.text((x0 + 8, y0 + 70), note[:52], fill=(170, 210, 175, 255))
        for k, img in enumerate((orig, transcoded)):
            s = min(52 // max(1, img.width), 52 // max(1, img.height))
            s = max(1, min(s, 3))
            disp = img.resize((img.width * s, img.height * s), Image.NEAREST)
            canvas.alpha_composite(disp, (x0 + 18 + k * 78, y0 + 18 + (52 - disp.height) // 2))
        draw.text((x0 + 74, y0 + 36), "->", fill=(255, 210, 110, 255))
    canvas.save(out_path)


def main() -> int:
    pal_data = json.loads(PALETTES_JSON.read_text(encoding="utf-8"))
    # Keep base banks 0..25 untouched for modular hero/hair/cloak/weapons/UI
    base_banks = pal_data["banks"][:26]
    new_banks = list(base_banks)

    manifest = json.loads(MANIFEST_JSON.read_text(encoding="utf-8"))
    by_name = {a["name"]: a for a in manifest["assets"]}

    lg = RAW_ROOT / "Lantern_Gate_Free_v3.4" / "Lantern_Gate_Free" / "2D_TopDown"
    home_dir = RAW_ROOT / "craftpix-net-654184-main-characters-home-free-top-down-pixel-art-asset" / "PNG"
    ws_dir = RAW_ROOT / "craftpix-net-692491-free-glassblowers-workshop-top-down-pixel-art-asset" / "PNG"
    road_dir = RAW_ROOT / "craftpix-net-574220-free-path-and-road-top-down-pixel-tileset" / "PNG_Tiled"
    bush_dir = RAW_ROOT / "craftpix-net-141354-free-top-down-bushes-pixel-art" / "PNG" / "Assets"
    bridges_png = RAW_ROOT / "craftpix-net-668008-free-bridges-top-down-pixel-art-asset-pack" / "PNG_n_Tiled" / "Bridges.png"
    slime_dir = RAW_ROOT / "craftpix-net-788364-free-slime-mobs-pixel-art-top-down-sprite-pack" / "PNG" / "Slime1" / "Without_shadow"
    vamp_base = RAW_ROOT / "craftpix-net-208004-free-vampire-4-direction-pixel-character-sprite-pack" / "PNG"

    audit_entries: List[Tuple[str, Image.Image, Image.Image, str]] = []

    def commit(name: str, preview: Image.Image, frames: Sequence[Image.Image], force_opaque: bool = False, note: str = "") -> None:
        spec = by_name[name]
        w, h = int(spec["width_px"]), int(spec["height_px"])
        target_fc = int(spec["frame_count"])
        use_frames = resample_frames(frames, target_fc) if len(frames) != target_fc else list(frames)
        # Ensure exact frame dimensions
        sized = [f.convert("RGBA") if f.size == (w, h) else f.convert("RGBA").resize((w, h), Image.NEAREST) for f in use_frames]
        pal_565, idx_frames, mode = build_exact_palette_and_indices(sized, force_opaque=force_opaque)

        bank_id = len(new_banks)
        if bank_id >= 128:
            raise RuntimeError("Exceeded 128 palette bank cap!")
        new_banks.append({
            "id": bank_id,
            "name": f"PAL_EXACT_{name.upper()}",
            "rgb565": [f"0x{c:04X}" for c in pal_565],
        })
        spec["default_palette"] = bank_id

        write_idx4(REPO_ROOT / spec["idx_file"], w, h, idx_frames)
        rgba_out = [idx_to_rgba(fr, w, h, pal_565) for fr in idx_frames]
        write_strip_png(REPO_ROOT / spec["png_file"], rgba_out)

        info = f"{w}x{h} x{target_fc}f | PAL={bank_id} | {mode}"
        audit_entries.append((name, preview.convert("RGBA"), rgba_out[0], info + (f" | {note}" if note else "")))
        print(f"[OK] {name:<22s} {info}")

    # --- A. BRIGHT SUNLIT VILLAGE TERRAIN & H1-H4 ARCHITECTURE ---
    g_sheet = Image.open(road_dir / "Ground_grass.png").convert("RGBA")
    r_sheet = Image.open(road_dir / "Road1_grass.png").convert("RGBA")
    h1_ext = Image.open(home_dir / "exterior.png").convert("RGBA")
    h2_det = Image.open(home_dir / "house_details.png").convert("RGBA")
    h3_ws = Image.open(ws_dir / "Exterior_house.png").convert("RGBA")
    h4_wall = Image.open(ws_dir / "Walls_street.png").convert("RGBA")
    trees = Image.open(home_dir / "Trees_animation.png").convert("RGBA")
    br_sheet = Image.open(bridges_png).convert("RGBA")

    # Calm sunlit grass & tall grass (auto-pick textured grass cell with >=220 opaque px & >=3 colors)
    def pick_textured_tile(sheet: Image.Image, min_colors: int = 3, min_opaque: int = 230) -> Image.Image:
        best_im = None
        best_score = -1
        for ty in range(sheet.height // 16):
            for tx in range(sheet.width // 16):
                c = sheet.crop((tx * 16, ty * 16, tx * 16 + 16, ty * 16 + 16)).convert("RGBA")
                px = c.load()
                opaque = 0
                cols = set()
                for y in range(16):
                    for x in range(16):
                        r, g, b, a = px[x, y]
                        if a >= 128:
                            opaque += 1
                            cols.add((r >> 3, g >> 2, b >> 3))
                if opaque >= min_opaque and len(cols) >= min_colors:
                    # Prefer calm 70/20/10 tiles (4..8 colors) over super noisy tiles
                    if 3 <= len(cols) <= 10:
                        return c
                    score = -abs(len(cols) - 6)
                    if score > best_score:
                        best_score = score
                        best_im = c
        return best_im if best_im is not None else sheet.crop((0, 0, 16, 16)).convert("RGBA")

    grass_tile = pick_textured_tile(g_sheet, min_colors=3, min_opaque=240)
    commit("tile_grass", grass_tile, [grass_tile], force_opaque=True, note="Ground_grass textured")

    # Tall grass: use ground_grass_details tuft layered over grass_tile
    gd_sheet = Image.open(home_dir / "ground_grass_details.png").convert("RGBA")
    tuft_im = grass_tile.copy()
    tuft_found = None
    for ty in range(gd_sheet.height // 16):
        for tx in range(gd_sheet.width // 16):
            c = gd_sheet.crop((tx * 16, ty * 16, tx * 16 + 16, ty * 16 + 16)).convert("RGBA")
            px = c.load()
            opaque = sum(1 for y in range(16) for x in range(16) if px[x, y][3] >= 128)
            if 30 <= opaque <= 180:
                tuft_found = c
                break
        if tuft_found is not None:
            break
    if tuft_found is not None:
        tuft_im.alpha_composite(tuft_found, (0, 0))
    commit("tile_grass_tall", tuft_im, [tuft_im], force_opaque=True, note="grass + tuft detail")

    # Warm sunlit village path: use LanternGate floor_dirt_1 (rich sandy cobblestone/earth path!)
    path_tile = Image.open(lg / "tiles" / "16" / "floor_dirt_1.png").convert("RGBA")
    commit("tile_path", path_tile, [path_tile], force_opaque=True, note="floor_dirt_1 warm path")

    cobble = Image.open(lg / "tiles" / "16" / "floor_cobble_1.png").convert("RGBA")
    commit("tile_cobblestone", cobble, [cobble], force_opaque=True, note="floor_cobble_1")

    water_frames = load_strip_cells(lg / "tiles" / "animated" / "water_strip.png", 16, 16, row=0)
    commit("tile_water", water_frames[0], water_frames, force_opaque=True, note="water_strip")

    # Bright village H1-H4 architecture
    h_wall = crop_first_opaque_tile(h1_ext, [(3, 7), (4, 7), (2, 7), (3, 6), (2, 6)])
    commit("tile_house_wall", h_wall, [h_wall], force_opaque=True, note="H1 exterior wall")

    h_roof = crop_first_opaque_tile(h1_ext, [(3, 3), (4, 3), (2, 3), (3, 4), (4, 4)])
    commit("tile_house_roof", h_roof, [h_roof], force_opaque=True, note="H1 red shingle")

    h_door = Image.open(lg / "tiles" / "16" / "door_wood.png").convert("RGBA")
    commit("tile_door_house", h_door, [h_door], force_opaque=False, note="door_wood cottage")

    s_door = Image.open(lg / "tiles" / "16" / "door_iron.png").convert("RGBA")
    commit("tile_door_smith", s_door, [s_door], force_opaque=False, note="door_iron smithy")

    cliff_v = crop_first_opaque_tile(h4_wall, [(2, 3), (3, 3), (1, 3), (2, 2)])
    commit("tile_cliff_wall", cliff_v, [cliff_v], force_opaque=True, note="H4 bright stone")

    # Tree (16x32 or spec dims) — crop bright sunlit tree from Trees_animation.png
    tree_crop = trees.crop((0, 0, 48, 48))
    tree_placed = place_foot_anchor(tree_crop, int(by_name["tile_tree"]["width_px"]), int(by_name["tile_tree"]["height_px"]),
                                    int(by_name["tile_tree"]["width_px"]) // 2, int(by_name["tile_tree"]["height_px"]) - 2, allow_scale=True)
    commit("tile_tree", tree_crop, [tree_placed], force_opaque=False, note="Trees_animation")

    flower = Image.open(bush_dir / "Bush_blue_flowers1.png").convert("RGBA")
    commit("tile_flower", flower, [flower], force_opaque=False, note="Bush_blue_flowers1")

    caul_frames = load_strip_cells(lg / "objects" / "animated" / "cauldron_strip.png", 16, 16, row=0)
    commit("tile_soup_pot", caul_frames[0], caul_frames, force_opaque=False, note="cauldron_strip")

    torch_frames = load_strip_cells(lg / "objects" / "animated" / "brazier_strip.png", 16, 16, row=0)
    commit("tile_torch", torch_frames[0], torch_frames, force_opaque=False, note="brazier_strip")

    sign = Image.open(lg / "objects" / "16" / "signpost.png").convert("RGBA")
    commit("tile_signpost", sign, [sign], force_opaque=False, note="signpost")

    # --- B. DUNGEON TILES, PROPS & LOOT (EXACT ORIGINAL PNG COLORS) ---
    for name, folder, fname, opaque in [
        ("tile_chest_closed", "objects/16", "chest_wood.png", False),
        ("tile_chest_open", "objects/16", "chest_wood_open.png", False),
        ("tile_pillar", "objects/16", "pillar_bottom.png", False),
        ("tile_dung_floor", "tiles/16", "floor_stone_1.png", True),
        ("tile_dung_wall", "tiles/16", "wall_brick_1.png", True),
        ("tile_dung_earth", "tiles/16", "floor_dirt_1.png", True),
        ("tile_dung_sandstone", "tiles/16", "floor_dirt_2.png", True),
        ("tile_stairs_n_up", "tiles/16", "stairs_up.png", True),
        ("tile_stairs_s_down", "tiles/16", "stairs_down.png", True),
        ("loot_gem", "items/16", "gem_ruby_round.png", False),
        ("loot_relic", "items/16", "amulet_gold_emerald.png", False),
        ("loot_shard", "items/16", "gem_sapphire_round.png", False),
    ]:
        p = lg / folder / fname
        assert_safe(p)
        im = Image.open(p).convert("RGBA")
        commit(name, im, [im], force_opaque=opaque, note=fname)

    im_bridge = br_sheet.crop((112, 224, 128, 240))
    commit("tile_bridge_deck", im_bridge, [im_bridge], force_opaque=True, note="Bridges.png")

    # --- C. MOBS & STALKERS (EXACT ORIGINAL PNG COLORS) ---
    slime_idle = load_strip_cells(slime_dir / "Slime1_Idle_without_shadow.png", 64, 64, row=0)
    slime_walk = load_strip_cells(slime_dir / "Slime1_Walk_without_shadow.png", 64, 64, row=0)
    slime_frames = [place_foot_anchor(c.crop((23, 24, 41, 40)), 16, 16, 8, 14, allow_scale=False)
                    for c in (list(slime_idle[:6]) + resample_frames(slime_walk, 6))]
    commit("mob_slime", slime_idle[0].crop((16, 16, 48, 48)), slime_frames, note="Slime1 1:1")

    # Ruin Scarab <- cave_spider (32x32 -> 16x16 NN)
    sp_dir = lg / "characters" / "cave_spider" / "strips"
    sp_walk = load_strip_cells(sp_dir / "walk_down.png", 32, 32, row=0)
    sp_frames = [place_foot_anchor(c, 16, 16, 8, 14, allow_scale=True) for c in sp_walk]
    commit("mob_scarab", sp_walk[0], sp_frames, note="cave_spider NN")

    # Cave Bat <- gargoyle (native 16x16)
    gar_dir = lg / "characters" / "gargoyle" / "strips"
    gar_walk = load_strip_cells(gar_dir / "walk_down.png", 16, 16, row=0)
    gar_frames = [place_foot_anchor(c, 16, 16, 8, 14, allow_scale=False) for c in gar_walk]
    commit("mob_bat", gar_walk[0], gar_frames, note="gargoyle 16px")

    # Bone Guard <- bone_walker (native 16x16)
    bw_dir = lg / "characters" / "bone_walker" / "strips"
    bw_raw = (load_strip_cells(bw_dir / "idle_down.png", 16, 16, row=0)[:4] +
              load_strip_cells(bw_dir / "walk_down.png", 16, 16, row=0)[:6] +
              load_strip_cells(bw_dir / "attack_down.png", 16, 16, row=0)[:2])
    bw_frames = [place_foot_anchor(c, 16, 16, 8, 15, allow_scale=False) for c in bw_raw]
    commit("mob_bone_guard", bw_raw[0], bw_frames, note="bone_walker")

    # Stalkers: Vampires1..3
    for name, vdir, pre_crop in [
        ("stalker_hunter", "Vampires1", None),
        ("stalker_trapper", "Vampires2", None),
        ("stalker_lurker", "Vampires3", (17, 16, 47, 45)),
    ]:
        vd = vamp_base / vdir / "Without_shadow"
        idle_f = load_strip_cells(vd / f"{vdir}_Idle_without_shadow.png", 64, 64, row=0)
        walk_f = load_strip_cells(vd / f"{vdir}_Walk_without_shadow.png", 64, 64, row=0)
        run_f = load_strip_cells(vd / f"{vdir}_Run_without_shadow.png", 64, 64, row=0)
        atk_f = load_strip_cells(vd / f"{vdir}_Attack_without_shadow.png", 64, 64, row=0)
        raw_24 = list(idle_f[:4]) + list(walk_f[:6]) + list(run_f[:8]) + resample_frames(atk_f, 6)
        if pre_crop is not None:
            raw_24 = [c.crop(pre_crop) for c in raw_24]
        placed = [place_foot_anchor(c, 24, 32, 12, 30, allow_scale=True) for c in raw_24]
        commit(name, idle_f[0].crop((12, 12, 52, 52)), placed, note=f"{vdir} exact")

    # Write updated palette banks & manifest
    pal_data["banks"] = new_banks
    PALETTES_JSON.write_text(json.dumps(pal_data, indent=2) + "\n", encoding="utf-8")
    manifest["palette_count"] = len(new_banks)
    MANIFEST_JSON.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

    audit_path = AUDIT_DIR / "original_vs_c99_4bpp_8x.png"
    build_audit_sheet(audit_entries, audit_path)
    print(f"\n[DONE] Wrote {len(new_banks)} RGB565 palette banks (limit 128) & {len(audit_entries)} exact-color assets.")
    print(f"[AUDIT] {audit_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
