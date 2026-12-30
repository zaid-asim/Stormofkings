#ifndef RELIC_MOD_INPUT_H
#define RELIC_MOD_INPUT_H

#include <stdint.h>
#include <stdbool.h>
#include "engine_types.h"
#include "hal.h"

typedef enum InputAction {
    ACT_MOVE_UP = 0,
    ACT_MOVE_DOWN,
    ACT_MOVE_LEFT,
    ACT_MOVE_RIGHT,
    ACT_PRIMARY,
    ACT_SECONDARY,
    ACT_MENU,
    ACT_PING,
    ACT_DASH,
    ACT_COUNT
} InputAction;

typedef struct InputActionMap {
    uint16_t mask[ACT_COUNT];
} InputActionMap;

void    input_init_player(PlayerInputState *st);
void    input_update_player(PlayerInputState *st, uint16_t raw_pad);
bool    input_is_held(const PlayerInputState *st, uint16_t btn);
bool    input_just_pressed(const PlayerInputState *st, uint16_t btn);
bool    input_just_released(const PlayerInputState *st, uint16_t btn);
uint8_t input_resolve_dir(const PlayerInputState *st);
uint8_t input_consume_dash_dir(PlayerInputState *st);

void    input_default_action_map(InputActionMap *map);
void    input_bind_action(InputActionMap *map, InputAction act, uint16_t btn_mask);
bool    input_action_held(const PlayerInputState *st, const InputActionMap *map, InputAction act);
bool    input_action_pressed(const PlayerInputState *st, const InputActionMap *map, InputAction act);

#endif /* RELIC_MOD_INPUT_H */
