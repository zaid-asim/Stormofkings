#!/usr/bin/env python3
"""
Zaid Asim — Build-Time Map Compiler (tools/map_compiler.py)
Compiles ASCII-grid JSON maps from assets_src/maps/*.json into strict ISO C99
read-only ROM tables: src/core/world_maps.h and src/core/world_maps.c.

Validates:
- Map dimensions & grid consistency
- Tile names & elevation bounds (0..3)
- Player spawn walkability & elevation match
- BridgeSpan bounds & lower/upper elevation sanity
- MapPortal bounds, destination room existence, walkability & elevation match
- DungeonSpawnDef (Stalkers & mobs) bounds, walkability & elevation match
- Optional NPC ScheduleEntry walkability audit against src/core/npc_data.c
"""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path
from typing import Dict, List, Tuple

REPO_ROOT = Path(__file__).resolve().parent.parent
MAPS_DIR = REPO_ROOT / "assets_src" / "maps"
OUT_H = REPO_ROOT / "src" / "core" / "world_maps.h"
OUT_C = REPO_ROOT / "src" / "core" / "world_maps.c"
NPC_C = REPO_ROOT / "src" / "core" / "npc_data.c"

# Exact mirror of src/core/engine_types.h enums and flags
TILE_ENUM = [
    "TILE_VOID",
    "TILE_GRASS",
    "TILE_GRASS_TALL",
    "TILE_PATH",
    "TILE_COBBLESTONE",
    "TILE_WATER",
    "TILE_CLIFF_WALL",
    "TILE_STAIRS_N_UP",
    "TILE_STAIRS_S_DOWN",
    "TILE_HOUSE_WALL",
    "TILE_HOUSE_ROOF",
    "TILE_DOOR_TEMPLE",
    "TILE_DOOR_DUNGEON_EXIT",
    "TILE_DOOR_HOUSE",
    "TILE_DOOR_SMITH",
    "TILE_DOOR_GYM",
    "TILE_BRIDGE_DECK",
    "TILE_TORCH",
    "TILE_FORGE",
    "TILE_SOUP_POT",
    "TILE_MIRROR",
    "TILE_PILLAR",
    "TILE_TREE",
    "TILE_DUNG_FLOOR",
    "TILE_DUNG_WALL",
    "TILE_DUNG_EARTH",
    "TILE_DUNG_SANDSTONE",
    "TILE_DUNG_BASALT",
    "TILE_DUNG_OBSIDIAN",
    "TILE_DUNG_RUBBLE",
    "TILE_CHEST_CLOSED",
    "TILE_CHEST_OPEN",
    "TILE_GYM_FLOOR",
    "TILE_SIGNPOST",
    "TILE_FLOWER",
    "TILE_BARREL",
    "TILE_LAVA",
    "TILE_BED",
    "TILE_WAGON",
    "TILE_WOOD_FLOOR",
    "TILE_BARN",
]
TILE_ID_MAP = {name: idx for idx, name in enumerate(TILE_ENUM)}

DIR_MAP = {
    "DIR_NORTH": 0,
    "DIR_EAST": 1,
    "DIR_SOUTH": 2,
    "DIR_WEST": 3,
    "DIR_NONE": 255,
}

ROOM_MAP = {
    "ROOM_ID_VILLAGE": 0,
    "ROOM_ID_DUNGEON_F1": 1,
    "ROOM_ID_TEMPLE": 2,
    "ROOM_ID_GYM": 3,
    "ROOM_ID_HOME": 4,
    "ROOM_ID_COMMUNITY": 5,
    "ROOM_ID_RESTAURANT": 6,
}

ZONE_MAP = {
    "ZONE_VILLAGE": 0,
    "ZONE_TEMPLE": 1,
    "ZONE_DUNGEON": 2,
    "ZONE_GYM": 3,
}

SPACE_MAP = {
    "SPACE_OUTDOOR": 0,
    "SPACE_WOOD_INTERIOR": 1,
    "SPACE_STONE_CHAMBER": 2,
}

ACTOR_KIND_MAP = {
    "ACTOR_STALKER": 2,
    "ACTOR_MOB": 3,
    "ACTOR_MINER": 5,
}

SUBTYPE_MAP = {
    "STALKER_HUNTER": 0,
    "STALKER_TRAPPER": 1,
    "STALKER_LURKER": 2,
    "MOB_SLIME": 0,
    "MOB_SCARAB": 1,
    "MOB_BAT": 2,
    "MOB_BONE_GUARD": 3,
    "MINER_DELVER": 0,
}

# TileCell flag bits
TILE_FLAG_ELEV_MASK = 0x03
TILE_FLAG_SOLID = 1 << 2
TILE_FLAG_DIGGABLE = 1 << 3
TILE_FLAG_STAIRS_UP = 1 << 4
TILE_FLAG_STAIRS_DOWN = 1 << 5
TILE_FLAG_CHEST = 1 << 6

# TMAT property bits
TMAT_SOLID = 1 << 0
TMAT_WATER = 1 << 1
TMAT_FORGE = 1 << 2
TMAT_SOUP_POT = 1 << 3
TMAT_TORCH = 1 << 4
TMAT_TALL_GRASS = 1 << 5
TMAT_DOORWAY = 1 << 6
TMAT_WALL_TALL = 1 << 7
TMAT_DIGGABLE = 1 << 8
TMAT_STAIRS_UP = 1 << 9
TMAT_STAIRS_DOWN = 1 << 10
TMAT_CHEST = 1 << 11
TMAT_BRIDGE = 1 << 12
TMAT_MIRROR = 1 << 13
TMAT_SHOP_SMITH = 1 << 14
TMAT_SHOP_TAILOR = 1 << 15

# (prop_flags_expr, prop_flags_int, hardness_hits, min_pick_tier, noise_radius, stair_dir_expr, gem_drop_base)
TILE_DEFS: Dict[str, Tuple[str, int, int, int, int, str, int]] = {
    "TILE_VOID": ("TMAT_SOLID", TMAT_SOLID, 0, 1, 0, "DIR_NONE", 0),
    "TILE_GRASS": ("0U", 0, 0, 1, 0, "DIR_NONE", 0),
    "TILE_GRASS_TALL": ("TMAT_TALL_GRASS", TMAT_TALL_GRASS, 0, 1, 0, "DIR_NONE", 0),
    "TILE_PATH": ("0U", 0, 0, 1, 0, "DIR_NONE", 0),
    "TILE_COBBLESTONE": ("0U", 0, 0, 1, 0, "DIR_NONE", 0),
    "TILE_WATER": ("TMAT_SOLID | TMAT_WATER", TMAT_SOLID | TMAT_WATER, 0, 1, 0, "DIR_NONE", 0),
    "TILE_CLIFF_WALL": ("TMAT_SOLID | TMAT_WALL_TALL", TMAT_SOLID | TMAT_WALL_TALL, 255, 4, 0, "DIR_NONE", 0),
    "TILE_STAIRS_N_UP": ("TMAT_STAIRS_UP", TMAT_STAIRS_UP, 0, 1, 0, "DIR_NORTH", 0),
    "TILE_STAIRS_S_DOWN": ("TMAT_STAIRS_DOWN", TMAT_STAIRS_DOWN, 0, 1, 0, "DIR_SOUTH", 0),
    "TILE_HOUSE_WALL": ("TMAT_SOLID | TMAT_WALL_TALL", TMAT_SOLID | TMAT_WALL_TALL, 255, 4, 0, "DIR_NONE", 0),
    "TILE_HOUSE_ROOF": ("TMAT_SOLID | TMAT_WALL_TALL", TMAT_SOLID | TMAT_WALL_TALL, 255, 4, 0, "DIR_NONE", 0),
    "TILE_DOOR_TEMPLE": ("TMAT_DOORWAY", TMAT_DOORWAY, 0, 1, 0, "DIR_NONE", 0),
    "TILE_DOOR_DUNGEON_EXIT": ("TMAT_DOORWAY", TMAT_DOORWAY, 0, 1, 0, "DIR_NONE", 0),
    "TILE_DOOR_HOUSE": ("TMAT_DOORWAY", TMAT_DOORWAY, 0, 1, 0, "DIR_NONE", 0),
    "TILE_DOOR_SMITH": ("TMAT_DOORWAY | TMAT_SHOP_SMITH", TMAT_DOORWAY | TMAT_SHOP_SMITH, 0, 1, 0, "DIR_NONE", 0),
    "TILE_DOOR_GYM": ("TMAT_DOORWAY", TMAT_DOORWAY, 0, 1, 0, "DIR_NONE", 0),
    "TILE_BRIDGE_DECK": ("TMAT_BRIDGE", TMAT_BRIDGE, 0, 1, 0, "DIR_NONE", 0),
    "TILE_TORCH": ("TMAT_SOLID | TMAT_TORCH", TMAT_SOLID | TMAT_TORCH, 0, 1, 0, "DIR_NONE", 0),
    "TILE_FORGE": ("TMAT_SOLID | TMAT_FORGE | TMAT_SHOP_SMITH", TMAT_SOLID | TMAT_FORGE | TMAT_SHOP_SMITH, 0, 1, 0, "DIR_NONE", 0),
    "TILE_SOUP_POT": ("TMAT_SOLID | TMAT_SOUP_POT", TMAT_SOLID | TMAT_SOUP_POT, 0, 1, 0, "DIR_NONE", 0),
    "TILE_MIRROR": ("TMAT_SOLID | TMAT_MIRROR", TMAT_SOLID | TMAT_MIRROR, 0, 1, 0, "DIR_NONE", 0),
    "TILE_PILLAR": ("TMAT_SOLID | TMAT_WALL_TALL", TMAT_SOLID | TMAT_WALL_TALL, 255, 4, 0, "DIR_NONE", 0),
    "TILE_TREE": ("TMAT_SOLID | TMAT_WALL_TALL", TMAT_SOLID | TMAT_WALL_TALL, 255, 4, 0, "DIR_NONE", 0),
    "TILE_DUNG_FLOOR": ("0U", 0, 0, 1, 0, "DIR_NONE", 0),
    "TILE_DUNG_WALL": ("TMAT_SOLID | TMAT_WALL_TALL", TMAT_SOLID | TMAT_WALL_TALL, 255, 4, 0, "DIR_NONE", 0),
    "TILE_DUNG_EARTH": ("TMAT_SOLID | TMAT_DIGGABLE", TMAT_SOLID | TMAT_DIGGABLE, 1, 1, 4, "DIR_NONE", 2),
    "TILE_DUNG_SANDSTONE": ("TMAT_SOLID | TMAT_DIGGABLE", TMAT_SOLID | TMAT_DIGGABLE, 3, 1, 7, "DIR_NONE", 6),
    "TILE_DUNG_BASALT": ("TMAT_SOLID | TMAT_DIGGABLE", TMAT_SOLID | TMAT_DIGGABLE, 4, 2, 10, "DIR_NONE", 12),
    "TILE_DUNG_OBSIDIAN": ("TMAT_SOLID | TMAT_DIGGABLE", TMAT_SOLID | TMAT_DIGGABLE, 4, 3, 12, "DIR_NONE", 25),
    "TILE_DUNG_RUBBLE": ("0U", 0, 0, 1, 0, "DIR_NONE", 0),
    "TILE_CHEST_CLOSED": ("TMAT_SOLID | TMAT_CHEST", TMAT_SOLID | TMAT_CHEST, 0, 1, 0, "DIR_NONE", 25),
    "TILE_CHEST_OPEN": ("TMAT_SOLID", TMAT_SOLID, 0, 1, 0, "DIR_NONE", 0),
    "TILE_GYM_FLOOR": ("0U", 0, 0, 1, 0, "DIR_NONE", 0),
    "TILE_SIGNPOST": ("TMAT_SOLID", TMAT_SOLID, 0, 1, 0, "DIR_NONE", 0),
    "TILE_FLOWER": ("0U", 0, 0, 1, 0, "DIR_NONE", 0),
    "TILE_BARREL": ("TMAT_SOLID", TMAT_SOLID, 0, 1, 0, "DIR_NONE", 0),
    "TILE_LAVA": ("TMAT_SOLID", TMAT_SOLID, 0, 1, 0, "DIR_NONE", 0),
    "TILE_BED": ("TMAT_SOLID", TMAT_SOLID, 0, 1, 0, "DIR_NONE", 0),
    "TILE_WAGON": ("TMAT_SOLID", TMAT_SOLID, 0, 1, 0, "DIR_NONE", 0),
    "TILE_WOOD_FLOOR": ("0U", 0, 0, 1, 0, "DIR_NONE", 0),
    "TILE_BARN": ("TMAT_SOLID", TMAT_SOLID, 0, 1, 0, "DIR_NONE", 0),
}


def compute_cell_flags(tile_name: str, elev: int) -> int:
    props = TILE_DEFS[tile_name][1]
    flags = elev & TILE_FLAG_ELEV_MASK
    if props & TMAT_SOLID:
        flags |= TILE_FLAG_SOLID
    if props & TMAT_DIGGABLE:
        flags |= TILE_FLAG_DIGGABLE
    if props & TMAT_STAIRS_UP:
        flags |= TILE_FLAG_STAIRS_UP
    if props & TMAT_STAIRS_DOWN:
        flags |= TILE_FLAG_STAIRS_DOWN
    if props & TMAT_CHEST:
        flags |= TILE_FLAG_CHEST
    return flags


def is_cell_walkable(map_obj: dict, x: int, y: int, z: int) -> bool:
    w = map_obj["width"]
    h = map_obj["height"]
    if x < 0 or y < 0 or x >= w or y >= h:
        return False
    tile_name, elev = map_obj["_cells"][y * w + x]
    props = TILE_DEFS[tile_name][1]
    if (props & TMAT_SOLID) == 0 and elev == z:
        return True
    # Also allow walking on upper BridgeSpan deck
    for b in map_obj.get("bridges", []):
        if b["x0"] <= x <= b["x1"] and b["y0"] <= y <= b["y1"] and b["upper_z"] == z:
            return True
    return False


def load_and_validate_maps() -> List[dict]:
    json_files = sorted(MAPS_DIR.glob("*.json"))
    if not json_files:
        raise SystemExit(f"ERROR: No JSON map files found in {MAPS_DIR}")

    maps_by_id: Dict[int, dict] = {}
    for jf in json_files:
        with jf.open("r", encoding="utf-8") as fh:
            data = json.load(fh)

        name = data["name"]
        tid_name = data["template_id"]
        if tid_name not in ROOM_MAP:
            raise SystemExit(f"ERROR [{jf.name}]: Unknown template_id '{tid_name}'")
        tid = ROOM_MAP[tid_name]
        w = int(data["width"])
        h = int(data["height"])
        if w <= 0 or h <= 0 or w > 64 or h > 64:
            raise SystemExit(f"ERROR [{jf.name}]: Invalid dimensions {w}x{h}")
        if data.get("is_dungeon", False) and (w > 48 or h > 48):
            raise SystemExit(f"ERROR [{jf.name}]: Dungeon dimensions {w}x{h} exceed 48x48")

        rows = data["grid"]
        if len(rows) != h:
            raise SystemExit(f"ERROR [{jf.name}]: Expected {h} grid rows, got {len(rows)}")

        elev_rows = data.get("elev_grid")
        if elev_rows is not None and len(elev_rows) != h:
            raise SystemExit(f"ERROR [{jf.name}]: Expected {h} elev_grid rows, got {len(elev_rows)}")

        legend = data["legend"]
        cells: List[Tuple[str, int]] = []
        chest_count = 0
        for y, row in enumerate(rows):
            if len(row) != w:
                raise SystemExit(f"ERROR [{jf.name}]: Row {y} length {len(row)} != {w}")
            elev_row = elev_rows[y] if elev_rows is not None else None
            if elev_row is not None and len(elev_row) != w:
                raise SystemExit(f"ERROR [{jf.name}]: elev_grid row {y} length {len(elev_row)} != {w}")
            for x, ch in enumerate(row):
                if ch not in legend:
                    raise SystemExit(f"ERROR [{jf.name}]: Unknown legend char '{ch}' at ({x},{y})")
                entry = legend[ch]
                tile_name = entry["tile"]
                if tile_name not in TILE_ID_MAP:
                    raise SystemExit(f"ERROR [{jf.name}]: Unknown tile '{tile_name}' for '{ch}'")
                elev = int(entry.get("elev", 0))
                if elev_row is not None:
                    elev = int(elev_row[x])
                if not (0 <= elev <= 3):
                    raise SystemExit(f"ERROR [{jf.name}]: Invalid elev {elev} at ({x},{y})")
                if tile_name == "TILE_CHEST_CLOSED":
                    chest_count += 1
                cells.append((tile_name, elev))

        # Validate bridges
        for b in data.get("bridges", []):
            if not (0 <= b["x0"] <= b["x1"] < w and 0 <= b["y0"] <= b["y1"] < h):
                raise SystemExit(f"ERROR [{jf.name}]: Bridge out of bounds: {b}")
            if not (0 <= b["lower_z"] < b["upper_z"] <= 3):
                raise SystemExit(f"ERROR [{jf.name}]: Bridge elevations invalid: {b}")
            if b["deck_tile_id"] not in TILE_ID_MAP:
                raise SystemExit(f"ERROR [{jf.name}]: Bridge deck tile unknown: {b}")

        data["_tid"] = tid
        data["_cells"] = cells
        data["_chest_count"] = chest_count
        data["_file"] = jf.name
        if tid in maps_by_id:
            raise SystemExit(f"ERROR: Duplicate template_id {tid_name} in {jf.name}")
        maps_by_id[tid] = data

    # Ensure all 6 required templates exist
    for rname, rid in ROOM_MAP.items():
        if rid not in maps_by_id:
            raise SystemExit(f"ERROR: Missing required room template {rname} (id={rid})")

    # Cross-validate spawns, portals, and dungeon enemy spawns
    for rid in sorted(maps_by_id):
        m = maps_by_id[rid]
        sx, sy, sz = int(m["spawn_x"]), int(m["spawn_y"]), int(m["spawn_z"])
        if not is_cell_walkable(m, sx, sy, sz):
            raise SystemExit(f"ERROR [{m['_file']}]: Player spawn ({sx},{sy},z={sz}) is NOT walkable!")

        for p in m.get("portals", []):
            px, py = int(p["src_x"]), int(p["src_y"])
            if not (0 <= px < m["width"] and 0 <= py < m["height"]):
                raise SystemExit(f"ERROR [{m['_file']}]: Portal src ({px},{py}) out of bounds!")
            src_tile, _ = m["_cells"][py * m["width"] + px]
            if TILE_DEFS[src_tile][1] & TMAT_SOLID:
                raise SystemExit(f"ERROR [{m['_file']}]: Portal src ({px},{py}) is solid ({src_tile})!")
            dst_id = ROOM_MAP[p["dst_room_id"]]
            dst_m = maps_by_id[dst_id]
            dx, dy, dz = int(p["dst_x"]), int(p["dst_y"]), int(p["dst_z"])
            if not is_cell_walkable(dst_m, dx, dy, dz):
                raise SystemExit(
                    f"ERROR [{m['_file']}]: Portal ({px},{py}) -> {p['dst_room_id']} "
                    f"({dx},{dy},z={dz}) is NOT walkable!"
                )
            # Ensure player doesn't spawn directly on a return portal
            for dp in dst_m.get("portals", []):
                if int(dp["src_x"]) == dx and int(dp["src_y"]) == dy:
                    raise SystemExit(
                        f"ERROR [{m['_file']}]: Portal ({px},{py}) lands directly on return portal "
                        f"({dx},{dy}) in {dst_m['_file']}!"
                    )

        for sp in m.get("spawns", []):
            ex, ey, ez = int(sp["tile_x"]), int(sp["tile_y"]), int(sp["elevation_z"])
            if not is_cell_walkable(m, ex, ey, ez):
                raise SystemExit(
                    f"ERROR [{m['_file']}]: Spawn {sp['subtype']} at ({ex},{ey},z={ez}) is NOT walkable!"
                )

    return [maps_by_id[rid] for rid in sorted(maps_by_id)]


def verify_npc_schedules(maps: List[dict]) -> int:
    if not NPC_C.exists():
        print("INFO: src/core/npc_data.c not found yet; skipping NPC schedule audit.")
        return 0
    maps_by_id = {m["_tid"]: m for m in maps}
    text = NPC_C.read_text(encoding="utf-8")
    # Match entries like: { 360U, ROOM_ID_VILLAGE, 16U, 20U, DIR_SOUTH, 1U, 0U }
    pattern = re.compile(
        r"\{\s*(\d+)U?\s*,\s*(ROOM_ID_[A-Z0-9_]+)\s*,\s*(\d+)U?\s*,\s*(\d+)U?\s*,"
        r"\s*(DIR_[A-Z]+)\s*,\s*([A-Za-z0-9_]+)\s*,\s*(\d+)U?\s*\}"
    )
    matches = list(pattern.finditer(text))
    if not matches:
        raise SystemExit("ERROR: Could not parse any ScheduleEntry items in src/core/npc_data.c")

    errors = []
    for m in matches:
        minute, room_name, tx_s, ty_s, _dir, _anim, _res = m.groups()
        rid = ROOM_MAP[room_name]
        tx, ty = int(tx_s), int(ty_s)
        rm = maps_by_id[rid]
        # Check walkable on z=0 or z=1 (temple terrace/altar/bridge)
        ok = is_cell_walkable(rm, tx, ty, 0) or is_cell_walkable(rm, tx, ty, 1)
        if not ok:
            tile_name, elev = rm["_cells"][ty * rm["width"] + tx] if (0 <= tx < rm["width"] and 0 <= ty < rm["height"]) else ("OOB", -1)
            errors.append(f"  {room_name} ({tx},{ty}) min={minute} -> {tile_name} (elev={elev})")

    if errors:
        raise SystemExit("ERROR: Unwalkable NPC schedule waypoints found:\n" + "\n".join(errors))
    print(f"OK: Verified {len(matches)} NPC ScheduleEntry waypoints are walkable.")
    return len(matches)


def generate_header(maps: List[dict]) -> str:
    lines = [
        "#ifndef RELIC_WORLD_MAPS_H",
        "#define RELIC_WORLD_MAPS_H",
        "",
        "/* AUTO-GENERATED by tools/map_compiler.py — DO NOT EDIT BY HAND. */",
        "",
        "#include <stdint.h>",
        '#include "engine_types.h"',
        "",
        "/* Static spawn metadata for dungeon Stalkers & minor mobs (read-only ROM) */",
        "typedef struct {",
        "    uint8_t actor_kind;   /* ACTOR_STALKER or ACTOR_MOB */",
        "    uint8_t subtype;      /* STALKER_* or MOB_* */",
        "    uint8_t tile_x;",
        "    uint8_t tile_y;",
        "    uint8_t elevation_z;",
        "    uint8_t facing_dir;",
        "    uint8_t reserved[2];",
        "} DungeonSpawnDef;",
        "",
        "/* Cell hp_and_variant encoding:",
        " *   Non-diggable tiles: bits 0..1 = deterministic visual variant (0..3).",
        " *   Diggable tiles:     bits 0..3 = hardness_hits (1..4), bits 4..5 = variant.",
        " *",
        " * Village BridgeSpan layout:",
        " *   Arched stone bridge spans x=30..33, y=31..34 (lower_z=0, upper_z=1).",
        " *   y=31 is a dry cobblestone towpath (z=0 walkable east-west under bridge).",
        " *   y=32..34 is foaming river water (z=0 solid, z=1 walkable deck above).",
        " */",
        "",
        "extern const TileMaterialDef g_tile_defs[TILE_MAT_COUNT];",
        "extern const RomMapTemplate g_rom_maps[MAX_ACTIVE_ROOMS];",
        "",
        "extern const DungeonSpawnDef g_dungeon_f1_spawns[];",
        "extern const uint8_t g_dungeon_f1_spawn_count;",
        "",
        "const RomMapTemplate *world_get_map_template(uint8_t template_id);",
        "const DungeonSpawnDef *world_get_dungeon_spawns(uint8_t template_id, uint8_t *out_count);",
        "",
        "#endif /* RELIC_WORLD_MAPS_H */",
        "",
    ]
    return "\n".join(lines)


def generate_source(maps: List[dict]) -> str:
    lines = [
        "/* AUTO-GENERATED by tools/map_compiler.py — DO NOT EDIT BY HAND. */",
        "",
        "#include <stddef.h>",
        '#include "world_maps.h"',
        "",
        "const TileMaterialDef g_tile_defs[TILE_MAT_COUNT] = {",
    ]
    for name in TILE_ENUM:
        prop_expr, _pi, hard, min_pick, noise, stair_dir, gem = TILE_DEFS[name]
        lines.append(
            f"    {{ (uint16_t)({prop_expr}), {hard}U, {min_pick}U, {noise}U, "
            f"(uint8_t)({stair_dir}), {gem}U, 0U }}, /* {name} */"
        )
    lines.append("};")
    lines.append("")

    # Emit each map's arrays
    for m in maps:
        sym = m["name"]
        w = int(m["width"])
        h = int(m["height"])
        lines.append(f"/* --- {sym} ({w}x{h}, {m['_chest_count']} chests) --- */")
        lines.append(f"static const TileCell s_{sym}_cells[{w}U * {h}U] = {{")
        for y in range(h):
            row_items = []
            for x in range(w):
                tile_name, elev = m["_cells"][y * w + x]
                tid = TILE_ID_MAP[tile_name]
                flags = compute_cell_flags(tile_name, elev)
                variant = ((x * 7) + (y * 13)) & 0x03
                hard = TILE_DEFS[tile_name][2]
                if TILE_DEFS[tile_name][1] & TMAT_DIGGABLE:
                    hp_var = ((variant & 0x03) << 4) | (hard & 0x0F)
                else:
                    hp_var = variant
                row_items.append(f"{{{tid}U,0x{flags:02X}U,{hp_var}U}}")
            lines.append("    " + ", ".join(row_items) + ",")
        lines.append("};")
        lines.append("")

        bridges = m.get("bridges", [])
        if bridges:
            lines.append(f"static const BridgeSpan s_{sym}_bridges[{len(bridges)}U] = {{")
            for b in bridges:
                deck_id = TILE_ID_MAP[b["deck_tile_id"]]
                lines.append(
                    f"    {{ {b['x0']}U, {b['y0']}U, {b['x1']}U, {b['y1']}U, "
                    f"{b['lower_z']}U, {b['upper_z']}U, {deck_id}U }},"
                )
            lines.append("};")
            lines.append("")

        portals = m.get("portals", [])
        if portals:
            lines.append(f"static const MapPortal s_{sym}_portals[{len(portals)}U] = {{")
            for p in portals:
                dst_id = ROOM_MAP[p["dst_room_id"]]
                dst_dir = DIR_MAP[p["dst_dir"]]
                maj = 1 if p.get("is_major_zone", True) else 0
                lines.append(
                    f"    {{ {p['src_x']}U, {p['src_y']}U, {dst_id}U, "
                    f"{p['dst_x']}U, {p['dst_y']}U, {p['dst_z']}U, {dst_dir}U, {maj}U }},"
                )
            lines.append("};")
            lines.append("")

    # Dungeon F1 spawns
    dung = [m for m in maps if m["_tid"] == ROOM_MAP["ROOM_ID_DUNGEON_F1"]][0]
    spawns = dung.get("spawns", [])
    lines.append(f"const DungeonSpawnDef g_dungeon_f1_spawns[{len(spawns)}U] = {{")
    for sp in spawns:
        ak = ACTOR_KIND_MAP[sp["actor_kind"]]
        sub = SUBTYPE_MAP[sp["subtype"]]
        fd = DIR_MAP[sp["facing_dir"]]
        lines.append(
            f"    {{ {ak}U, {sub}U, {sp['tile_x']}U, {sp['tile_y']}U, "
            f"{sp['elevation_z']}U, {fd}U, {{ 0U, 0U }} }}, /* {sp['subtype']} */"
        )
    lines.append("};")
    lines.append(f"const uint8_t g_dungeon_f1_spawn_count = {len(spawns)}U;")
    lines.append("")

    # Master template table
    lines.append("const RomMapTemplate g_rom_maps[MAX_ACTIVE_ROOMS] = {")
    for m in maps:
        sym = m["name"]
        tid = m["_tid"]
        w = int(m["width"])
        h = int(m["height"])
        is_d = 1 if m.get("is_dungeon", False) else 0
        zone = ZONE_MAP[m["default_zone"]]
        space = SPACE_MAP[m["default_space"]]
        bridges = m.get("bridges", [])
        portals = m.get("portals", [])
        b_ptr = f"s_{sym}_bridges" if bridges else "NULL"
        p_ptr = f"s_{sym}_portals" if portals else "NULL"
        lines.append(
            f"    {{ {tid}U, {w}U, {h}U, {is_d}U, {zone}U, {space}U, "
            f"{m['spawn_x']}U, {m['spawn_y']}U, {m['spawn_z']}U, "
            f"{len(bridges)}U, {len(portals)}U, {m['_chest_count']}U, "
            f"s_{sym}_cells, {b_ptr}, {p_ptr} }},"
        )
    lines.append("};")
    lines.append("")

    lines.extend([
        "const RomMapTemplate *world_get_map_template(uint8_t template_id) {",
        "    if (template_id >= MAX_ACTIVE_ROOMS) {",
        "        return NULL;",
        "    }",
        "    return &g_rom_maps[template_id];",
        "}",
        "",
        "const DungeonSpawnDef *world_get_dungeon_spawns(uint8_t template_id, uint8_t *out_count) {",
        "    if (template_id == (uint8_t)ROOM_ID_DUNGEON_F1) {",
        "        if (out_count != NULL) {",
        "            *out_count = g_dungeon_f1_spawn_count;",
        "        }",
        "        return g_dungeon_f1_spawns;",
        "    }",
        "    if (out_count != NULL) {",
        "        *out_count = 0U;",
        "    }",
        "    return NULL;",
        "}",
        "",
    ])
    return "\n".join(lines)


def main() -> int:
    maps = load_and_validate_maps()
    OUT_H.write_text(generate_header(maps), encoding="utf-8")
    OUT_C.write_text(generate_source(maps), encoding="utf-8")

    total_cells = 0
    for m in maps:
        w, h = int(m["width"]), int(m["height"])
        total_cells += w * h
        print(
            f"Compiled {m['name']} (id={m['_tid']}): {w}x{h} = {w*h} cells "
            f"({w*h*4} B), bridges={len(m.get('bridges', []))}, "
            f"portals={len(m.get('portals', []))}, chests={m['_chest_count']}, "
            f"spawns={len(m.get('spawns', []))}"
        )
    print(f"Total ROM cell data: {total_cells * 4} B -> {OUT_H.relative_to(REPO_ROOT)}, {OUT_C.relative_to(REPO_ROOT)}")

    verify_npc_schedules(maps)
    return 0


if __name__ == "__main__":
    sys.exit(main())
