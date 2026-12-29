#ifndef RELIC_MOD_INPUT_H
#define RELIC_MOD_INPUT_H

#include <stdint.h>
#include <stdbool.h>
#include "engine_types.h"
#include "hal.h"

void    input_init_player(PlayerInputState *st);
void    input_update_player(PlayerInputState *st, uint16_t raw_pad);
bool    input_is_held(const PlayerInputState *st, uint16_t btn);
bool    input_just_pressed(const PlayerInputState *st, uint16_t btn);
bool    input_just_released(const PlayerInputState *st, uint16_t btn);
uint8_t input_resolve_dir(const PlayerInputState *st);
uint8_t input_consume_dash_dir(PlayerInputState *st);

#endif /* RELIC_MOD_INPUT_H */
