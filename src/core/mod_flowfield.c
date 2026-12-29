#include "mod_flowfield.h"

#include <string.h>

#define FLOW_QUEUE_IDX_MASK  0x0FFFU
#define FLOW_QUEUE_Z_SHIFT   12U
#define FLOW_QUEUE_Z_MASK    0x03U
#define FLOW_UNREACHABLE     0xFFU

/* =========================================================================
 * Bitset Helpers
 * ========================================================================= */

bool room_is_dug(const RoomInstance *r, uint16_t idx) {
    uint16_t max_bits;
    if (r == NULL) {
        return false;
    }
    max_bits = (uint16_t)(sizeof(r->dug_open) * 8U);
    if (idx >= max_bits) {
        return false;
    }
    return (r->dug_open[idx >> 3U] & (uint8_t)(1U << (idx & 7U))) != 0U;
}

void room_set_dug(RoomInstance *r, uint16_t idx) {
    uint16_t max_bits;
    if (r == NULL) {
        return;
    }
    max_bits = (uint16_t)(sizeof(r->dug_open) * 8U);
    if (idx >= max_bits) {
        return;
    }
    r->dug_open[idx >> 3U] = (uint8_t)(r->dug_open[idx >> 3U] | (uint8_t)(1U << (idx & 7U)));
}

bool room_is_chest_open(const RoomInstance *r, uint8_t chest_idx) {
    if (r == NULL) {
        return false;
    }
    return (r->chest_opened[chest_idx >> 3U] & (uint8_t)(1U << (chest_idx & 7U))) != 0U;
}

void room_set_chest_open(RoomInstance *r, uint8_t chest_idx) {
    if (r == NULL) {
        return;
    }
    r->chest_opened[chest_idx >> 3U] =
        (uint8_t)(r->chest_opened[chest_idx >> 3U] | (uint8_t)(1U << (chest_idx & 7U)));
}

bool room_is_explored(const RoomInstance *r, uint16_t idx) {
    uint16_t max_bits;
    if (r == NULL) {
        return false;
    }
    max_bits = (uint16_t)(sizeof(r->explored) * 8U);
    if (idx >= max_bits) {
        return false;
    }
    return (r->explored[idx >> 3U] & (uint8_t)(1U << (idx & 7U))) != 0U;
}

void room_set_explored(RoomInstance *r, uint16_t idx) {
    uint16_t max_bits;
    if (r == NULL) {
        return;
    }
    max_bits = (uint16_t)(sizeof(r->explored) * 8U);
    if (idx >= max_bits) {
        return;
    }
    r->explored[idx >> 3U] = (uint8_t)(r->explored[idx >> 3U] | (uint8_t)(1U << (idx & 7U)));
}

/* =========================================================================
 * Internal Helpers
 * ========================================================================= */

static uint16_t tile_prop_flags(const TileMaterialDef *tile_defs, uint16_t base_tile_id) {
    if (tile_defs == NULL || base_tile_id >= 256U) {
        return 0U;
    }
    return tile_defs[base_tile_id].prop_flags;
}

static bool cell_in_bounds(const RomMapTemplate *map, int16_t x, int16_t y) {
    if (map == NULL || map->width == 0U || map->height == 0U) {
        return false;
    }
    if (x < 0 || y < 0) {
        return false;
    }
    if (x >= (int16_t)map->width || y >= (int16_t)map->height) {
        return false;
    }
    return true;
}

static uint16_t cell_index(const RomMapTemplate *map, int16_t x, int16_t y) {
    return (uint16_t)((uint32_t)(uint16_t)y * (uint32_t)map->width + (uint32_t)(uint16_t)x);
}

static bool tile_is_dug_open(const TileCell *cell, const RoomInstance *room, uint16_t idx) {
    if ((cell->flags & TILE_FLAG_DUG_OPEN) != 0U) {
        return true;
    }
    return room_is_dug(room, idx);
}

static bool stair_connects_pair(
    const TileCell *cell,
    const TileMaterialDef *tile_defs,
    uint8_t z_a,
    uint8_t z_b
) {
    uint16_t props = tile_prop_flags(tile_defs, cell->base_tile_id);
    uint8_t base_z = (uint8_t)(cell->flags & TILE_FLAG_ELEV_MASK);
    bool is_up = ((cell->flags & TILE_FLAG_STAIRS_UP) != 0U) ||
                 ((props & TMAT_STAIRS_UP) != 0U);
    bool is_down = ((cell->flags & TILE_FLAG_STAIRS_DOWN) != 0U) ||
                   ((props & TMAT_STAIRS_DOWN) != 0U);
    uint8_t z_lo = (z_a < z_b) ? z_a : z_b;
    uint8_t z_hi = (z_a < z_b) ? z_b : z_a;

    if ((uint8_t)(z_hi - z_lo) != 1U) {
        return false;
    }
    if (is_up && base_z < 3U && z_lo == base_z && z_hi == (uint8_t)(base_z + 1U)) {
        return true;
    }
    if (is_down && base_z > 0U && z_hi == base_z && z_lo == (uint8_t)(base_z - 1U)) {
        return true;
    }
    return false;
}

static const BridgeSpan *find_bridge_at(const RomMapTemplate *map, int16_t x, int16_t y) {
    uint8_t i;
    if (map->bridges == NULL || map->bridge_count == 0U) {
        return NULL;
    }
    for (i = 0U; i < map->bridge_count; i++) {
        const BridgeSpan *b = &map->bridges[i];
        if (x >= (int16_t)b->x0 && x <= (int16_t)b->x1 &&
            y >= (int16_t)b->y0 && y <= (int16_t)b->y1) {
            return b;
        }
    }
    return NULL;
}

/* =========================================================================
 * Public Queries
 * ========================================================================= */

bool room_is_tile_walkable(
    const RomMapTemplate *map,
    const RoomInstance *room,
    const TileMaterialDef *tile_defs,
    int16_t x,
    int16_t y,
    uint8_t z
) {
    uint16_t idx;
    const TileCell *cell;
    uint16_t props;
    bool dug;
    uint8_t tile_z;
    const BridgeSpan *bridge;
    bool is_up;
    bool is_down;

    if (!cell_in_bounds(map, x, y) || map->cells == NULL || z > 3U) {
        return false;
    }

    idx = cell_index(map, x, y);
    cell = &map->cells[idx];
    props = tile_prop_flags(tile_defs, cell->base_tile_id);
    dug = tile_is_dug_open(cell, room, idx);

    bridge = find_bridge_at(map, x, y);
    if (bridge != NULL) {
        if (z == bridge->upper_z) {
            return true;
        }
        if (z == bridge->lower_z) {
            if ((props & TMAT_WATER) != 0U) {
                return false;
            }
            if (!dug) {
                if ((cell->flags & TILE_FLAG_SOLID) != 0U && (props & TMAT_BRIDGE) == 0U) {
                    return false;
                }
                if ((props & TMAT_SOLID) != 0U && (props & TMAT_BRIDGE) == 0U) {
                    return false;
                }
            }
            return true;
        }
        return false;
    }

    tile_z = (uint8_t)(cell->flags & TILE_FLAG_ELEV_MASK);
    is_up = ((cell->flags & TILE_FLAG_STAIRS_UP) != 0U) ||
            ((props & TMAT_STAIRS_UP) != 0U);
    is_down = ((cell->flags & TILE_FLAG_STAIRS_DOWN) != 0U) ||
              ((props & TMAT_STAIRS_DOWN) != 0U);

    if (z != tile_z) {
        bool valid_stair_elev = false;
        if (is_up && tile_z < 3U && z == (uint8_t)(tile_z + 1U)) {
            valid_stair_elev = true;
        }
        if (is_down && tile_z > 0U && z == (uint8_t)(tile_z - 1U)) {
            valid_stair_elev = true;
        }
        if (!valid_stair_elev) {
            return false;
        }
    }

    if (dug) {
        return true;
    }
    if ((cell->flags & TILE_FLAG_SOLID) != 0U) {
        return false;
    }
    if ((props & TMAT_SOLID) != 0U) {
        return false;
    }
    return true;
}

bool room_tile_blocks_los(
    const RomMapTemplate *map,
    const RoomInstance *room,
    const TileMaterialDef *tile_defs,
    int16_t x,
    int16_t y,
    uint8_t z
) {
    uint16_t idx;
    const TileCell *cell;
    uint16_t props;
    uint8_t tile_z;
    const BridgeSpan *bridge;
    uint16_t transparent_solid_mask;

    if (!cell_in_bounds(map, x, y) || map->cells == NULL) {
        return true;
    }

    idx = cell_index(map, x, y);
    cell = &map->cells[idx];
    if (tile_is_dug_open(cell, room, idx)) {
        return false;
    }

    bridge = find_bridge_at(map, x, y);
    if (bridge != NULL && z == bridge->upper_z) {
        return false;
    }

    props = tile_prop_flags(tile_defs, cell->base_tile_id);
    tile_z = (uint8_t)(cell->flags & TILE_FLAG_ELEV_MASK);

    if (tile_z < z) {
        return false;
    }
    if ((props & TMAT_WALL_TALL) != 0U) {
        return true;
    }
    if ((props & TMAT_DIGGABLE) != 0U) {
        return true;
    }

    transparent_solid_mask = (uint16_t)(TMAT_WATER | TMAT_BRIDGE | TMAT_TORCH |
                                        TMAT_CHEST | TMAT_FORGE | TMAT_SOUP_POT |
                                        TMAT_MIRROR);
    if ((props & transparent_solid_mask) != 0U) {
        return false;
    }

    if ((props & TMAT_SOLID) != 0U || (cell->flags & TILE_FLAG_SOLID) != 0U) {
        return true;
    }
    return false;
}

/* =========================================================================
 * Sequential BFS Flow-Field Builder (up to 64x64 inside FrameScratchArena)
 * ========================================================================= */

bool room_rebuild_flow_field(
    const RomMapTemplate *map,
    const RoomInstance *room,
    const TileMaterialDef *tile_defs,
    int16_t goal_x,
    int16_t goal_y,
    uint8_t goal_z,
    uint8_t *out_dist,
    uint16_t *scratch_queue,
    uint16_t max_cells
) {
    static const int8_t dx_lut[4] = { 0, 1, 0, -1 };
    static const int8_t dy_lut[4] = { -1, 0, 1, 0 };

    uint32_t total_cells;
    uint16_t head = 0U;
    uint16_t tail = 0U;
    uint16_t goal_idx;

    if (map == NULL || map->cells == NULL || out_dist == NULL || scratch_queue == NULL) {
        return false;
    }
    if (map->width == 0U || map->height == 0U ||
        map->width > MAX_MAP_WIDTH || map->height > MAX_MAP_HEIGHT) {
        return false;
    }
    if (goal_z > 3U) {
        return false;
    }

    total_cells = (uint32_t)map->width * (uint32_t)map->height;
    if (total_cells > (uint32_t)max_cells || total_cells > (uint32_t)MAX_MAP_CELLS) {
        return false;
    }
    if (!cell_in_bounds(map, goal_x, goal_y)) {
        return false;
    }

    memset(out_dist, (int)FLOW_UNREACHABLE, (size_t)total_cells);

    goal_idx = cell_index(map, goal_x, goal_y);
    out_dist[goal_idx] = 0U;
    scratch_queue[tail] = (uint16_t)((uint32_t)(goal_idx & FLOW_QUEUE_IDX_MASK) |
                                     (((uint32_t)goal_z & FLOW_QUEUE_Z_MASK) << FLOW_QUEUE_Z_SHIFT));
    tail = (uint16_t)(tail + 1U);

    while (head < tail) {
        uint16_t packed = scratch_queue[head];
        uint16_t cur_idx = (uint16_t)(packed & FLOW_QUEUE_IDX_MASK);
        uint8_t cur_z = (uint8_t)((packed >> FLOW_QUEUE_Z_SHIFT) & FLOW_QUEUE_Z_MASK);
        int16_t cx = (int16_t)(cur_idx % (uint16_t)map->width);
        int16_t cy = (int16_t)(cur_idx / (uint16_t)map->width);
        uint8_t cur_dist = out_dist[cur_idx];
        const TileCell *cur_cell = &map->cells[cur_idx];
        uint8_t dir;

        head = (uint16_t)(head + 1U);

        if (cur_dist >= (uint8_t)(FLOW_UNREACHABLE - 1U)) {
            continue;
        }

        for (dir = 0U; dir < 4U; dir++) {
            int16_t nx = (int16_t)(cx + dx_lut[dir]);
            int16_t ny = (int16_t)(cy + dy_lut[dir]);
            uint16_t n_idx;
            const TileCell *n_cell;
            uint8_t next_z = cur_z;
            bool can_move = false;

            if (!cell_in_bounds(map, nx, ny)) {
                continue;
            }
            n_idx = cell_index(map, nx, ny);
            if (out_dist[n_idx] != FLOW_UNREACHABLE) {
                continue;
            }

            n_cell = &map->cells[n_idx];

            if (room_is_tile_walkable(map, room, tile_defs, nx, ny, cur_z)) {
                next_z = cur_z;
                can_move = true;
            } else if (cur_z < 3U &&
                       (stair_connects_pair(cur_cell, tile_defs, cur_z, (uint8_t)(cur_z + 1U)) ||
                        stair_connects_pair(n_cell, tile_defs, cur_z, (uint8_t)(cur_z + 1U))) &&
                       room_is_tile_walkable(map, room, tile_defs, nx, ny, (uint8_t)(cur_z + 1U))) {
                next_z = (uint8_t)(cur_z + 1U);
                can_move = true;
            } else if (cur_z > 0U &&
                       (stair_connects_pair(cur_cell, tile_defs, cur_z, (uint8_t)(cur_z - 1U)) ||
                        stair_connects_pair(n_cell, tile_defs, cur_z, (uint8_t)(cur_z - 1U))) &&
                       room_is_tile_walkable(map, room, tile_defs, nx, ny, (uint8_t)(cur_z - 1U))) {
                next_z = (uint8_t)(cur_z - 1U);
                can_move = true;
            }

            if (can_move && tail < max_cells && (uint32_t)tail < total_cells) {
                out_dist[n_idx] = (uint8_t)(cur_dist + 1U);
                scratch_queue[tail] =
                    (uint16_t)((uint32_t)(n_idx & FLOW_QUEUE_IDX_MASK) |
                               (((uint32_t)next_z & FLOW_QUEUE_Z_MASK) << FLOW_QUEUE_Z_SHIFT));
                tail = (uint16_t)(tail + 1U);
            }
        }
    }

    return true;
}

uint8_t room_flow_next_dir(
    const RomMapTemplate *map,
    const RoomInstance *room,
    const uint8_t *dist_map,
    int16_t x,
    int16_t y
) {
    static const int8_t dx_lut[4] = { 0, 1, 0, -1 };
    static const int8_t dy_lut[4] = { -1, 0, 1, 0 };

    uint8_t best_dist;
    uint8_t best_dir = (uint8_t)DIR_NONE;
    uint8_t dir;

    (void)room;

    if (map == NULL || dist_map == NULL || !cell_in_bounds(map, x, y)) {
        return (uint8_t)DIR_NONE;
    }

    best_dist = dist_map[cell_index(map, x, y)];

    for (dir = 0U; dir < 4U; dir++) {
        int16_t nx = (int16_t)(x + dx_lut[dir]);
        int16_t ny = (int16_t)(y + dy_lut[dir]);
        uint8_t d;

        if (!cell_in_bounds(map, nx, ny)) {
            continue;
        }
        d = dist_map[cell_index(map, nx, ny)];
        if (d < best_dist) {
            best_dist = d;
            best_dir = dir;
        }
    }

    return best_dir;
}

/* =========================================================================
 * Integer Bresenham Line-of-Sight
 * ========================================================================= */

bool room_check_los(
    const RomMapTemplate *map,
    const RoomInstance *room,
    const TileMaterialDef *tile_defs,
    int16_t x0,
    int16_t y0,
    int16_t x1,
    int16_t y1,
    uint8_t z,
    uint8_t max_range
) {
    int32_t dx_s;
    int32_t dy_s;
    int32_t dx;
    int32_t dy;
    int32_t sx;
    int32_t sy;
    int32_t err;
    int32_t cx;
    int32_t cy;
    int32_t max_r = (int32_t)max_range;
    uint16_t steps;
    uint16_t max_steps;

    if (map == NULL || map->cells == NULL) {
        return false;
    }
    if (!cell_in_bounds(map, x0, y0) || !cell_in_bounds(map, x1, y1)) {
        return false;
    }

    dx_s = (int32_t)x1 - (int32_t)x0;
    dy_s = (int32_t)y1 - (int32_t)y0;
    dx = (dx_s < 0) ? -dx_s : dx_s;
    dy = (dy_s < 0) ? -dy_s : dy_s;

    if (dx > max_r || dy > max_r) {
        return false;
    }
    if ((dx * dx + dy * dy) > (max_r * max_r)) {
        return false;
    }

    if (x0 == x1 && y0 == y1) {
        return true;
    }

    sx = (dx_s > 0) ? 1 : -1;
    sy = (dy_s > 0) ? 1 : -1;
    err = dx - dy;
    cx = (int32_t)x0;
    cy = (int32_t)y0;
    max_steps = (uint16_t)(dx + dy + 2);

    for (steps = 0U; steps < max_steps; steps++) {
        int32_t e2 = err * 2;
        if (e2 > -dy) {
            err -= dy;
            cx += sx;
        }
        if (e2 < dx) {
            err += dx;
            cy += sy;
        }
        if (cx == (int32_t)x1 && cy == (int32_t)y1) {
            return true;
        }
        if (room_tile_blocks_los(map, room, tile_defs, (int16_t)cx, (int16_t)cy, z)) {
            return false;
        }
    }

    return false;
}
