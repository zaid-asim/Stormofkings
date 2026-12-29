#ifndef RELIC_MOD_FLOWFIELD_H
#define RELIC_MOD_FLOWFIELD_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "engine_types.h"

/* Bitset helpers for compact RoomInstance delta tracking */
bool room_is_dug(const RoomInstance *r, uint16_t idx);
void room_set_dug(RoomInstance *r, uint16_t idx);

bool room_is_chest_open(const RoomInstance *r, uint8_t chest_idx);
void room_set_chest_open(RoomInstance *r, uint8_t chest_idx);

bool room_is_explored(const RoomInstance *r, uint16_t idx);
void room_set_explored(RoomInstance *r, uint16_t idx);

/* Tile walkability and LOS queries honoring elevation_z, bridges, and dug deltas */
bool room_is_tile_walkable(
    const RomMapTemplate *map,
    const RoomInstance *room,
    const TileMaterialDef *tile_defs,
    int16_t x,
    int16_t y,
    uint8_t z
);

bool room_tile_blocks_los(
    const RomMapTemplate *map,
    const RoomInstance *room,
    const TileMaterialDef *tile_defs,
    int16_t x,
    int16_t y,
    uint8_t z
);

/* Sequential BFS flow-field builder inside caller-provided FrameScratchArena buffers */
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
);

/* Steepest-descent 4-way flow-field lookup (DIR_NORTH..DIR_WEST or DIR_NONE) */
uint8_t room_flow_next_dir(
    const RomMapTemplate *map,
    const RoomInstance *room,
    const uint8_t *dist_map,
    int16_t x,
    int16_t y
);

/* Integer Bresenham line-of-sight query capped at max_range */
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
);

#endif /* RELIC_MOD_FLOWFIELD_H */
