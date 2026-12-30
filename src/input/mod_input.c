#include "mod_input.h"

static uint16_t dir_to_btn(uint8_t dir) {
    switch (dir) {
        case DIR_NORTH: return (uint16_t)BTN_UP;
        case DIR_EAST:  return (uint16_t)BTN_RIGHT;
        case DIR_SOUTH: return (uint16_t)BTN_DOWN;
        case DIR_WEST:  return (uint16_t)BTN_LEFT;
        default:        return 0U;
    }
}

static uint8_t first_dir_in_mask(uint16_t mask) {
    if ((mask & BTN_UP) != 0U) {
        return (uint8_t)DIR_NORTH;
    }
    if ((mask & BTN_RIGHT) != 0U) {
        return (uint8_t)DIR_EAST;
    }
    if ((mask & BTN_DOWN) != 0U) {
        return (uint8_t)DIR_SOUTH;
    }
    if ((mask & BTN_LEFT) != 0U) {
        return (uint8_t)DIR_WEST;
    }
    return (uint8_t)DIR_NONE;
}

void input_init_player(PlayerInputState *st) {
    if (st == NULL) {
        return;
    }
    st->curr_pad = 0U;
    st->prev_pad = 0U;
    st->last_axis_dir = (uint8_t)DIR_NONE;
    st->last_tap_dir = (uint8_t)DIR_NONE;
    st->double_tap_timer = 0U;
    st->double_tap_released = 0U;
    st->triggered_dash_dir = (uint8_t)DIR_NONE;
    st->pad_reserved[0] = 0U;
    st->pad_reserved[1] = 0U;
    st->pad_reserved[2] = 0U;
}

void input_update_player(PlayerInputState *st, uint16_t raw_pad) {
    uint16_t pressed;
    uint8_t newly_pressed_dir;
    uint8_t held_dir;

    if (st == NULL) {
        return;
    }

    st->prev_pad = st->curr_pad;
    st->curr_pad = raw_pad;
    st->triggered_dash_dir = (uint8_t)DIR_NONE;

    pressed = (uint16_t)(raw_pad & (uint16_t)(~st->prev_pad));
    newly_pressed_dir = first_dir_in_mask(pressed);
    held_dir = first_dir_in_mask(raw_pad);

    /* Last-pressed diagonal axis resolution (Pokemon GBA feel) */
    if (newly_pressed_dir != (uint8_t)DIR_NONE) {
        st->last_axis_dir = newly_pressed_dir;
    } else if (st->last_axis_dir < 4U) {
        if ((raw_pad & dir_to_btn(st->last_axis_dir)) == 0U) {
            st->last_axis_dir = held_dir;
        }
    } else {
        st->last_axis_dir = held_dir;
    }

    /* Track release within active double-tap window */
    if (st->double_tap_timer > 0U && st->last_tap_dir < 4U) {
        if ((raw_pad & dir_to_btn(st->last_tap_dir)) == 0U) {
            st->double_tap_released = 1U;
        }
    }

    /* Double-tap same-direction Dash detector (tap -> release -> tap within 12 ticks) */
    if (newly_pressed_dir != (uint8_t)DIR_NONE) {
        if (st->double_tap_timer > 0U &&
            st->double_tap_released != 0U &&
            st->last_tap_dir == newly_pressed_dir) {
            st->triggered_dash_dir = newly_pressed_dir;
            st->double_tap_timer = 0U;
            st->double_tap_released = 0U;
            st->last_tap_dir = (uint8_t)DIR_NONE;
        } else {
            st->last_tap_dir = newly_pressed_dir;
            st->double_tap_timer = (uint8_t)DOUBLE_TAP_WINDOW_TICKS;
            st->double_tap_released = 0U;
        }
    } else if (st->double_tap_timer > 0U) {
        st->double_tap_timer = (uint8_t)(st->double_tap_timer - 1U);
        if (st->double_tap_timer == 0U) {
            st->last_tap_dir = (uint8_t)DIR_NONE;
            st->double_tap_released = 0U;
        }
    }
}

bool input_is_held(const PlayerInputState *st, uint16_t btn) {
    if (st == NULL) {
        return false;
    }
    return (st->curr_pad & btn) != 0U;
}

bool input_just_pressed(const PlayerInputState *st, uint16_t btn) {
    if (st == NULL) {
        return false;
    }
    return ((st->curr_pad & btn) != 0U) && ((st->prev_pad & btn) == 0U);
}

bool input_just_released(const PlayerInputState *st, uint16_t btn) {
    if (st == NULL) {
        return false;
    }
    return ((st->curr_pad & btn) == 0U) && ((st->prev_pad & btn) != 0U);
}

uint8_t input_resolve_dir(const PlayerInputState *st) {
    if (st == NULL) {
        return (uint8_t)DIR_NONE;
    }
    if (st->last_axis_dir < 4U && (st->curr_pad & dir_to_btn(st->last_axis_dir)) != 0U) {
        return st->last_axis_dir;
    }
    return first_dir_in_mask(st->curr_pad);
}

uint8_t input_consume_dash_dir(PlayerInputState *st) {
    uint8_t dir;
    if (st == NULL) {
        return (uint8_t)DIR_NONE;
    }
    dir = st->triggered_dash_dir;
    st->triggered_dash_dir = (uint8_t)DIR_NONE;
    return dir;
}

void input_default_action_map(InputActionMap *map) {
    if (map == NULL) {
        return;
    }
    map->mask[ACT_MOVE_UP]    = (uint16_t)BTN_UP;
    map->mask[ACT_MOVE_DOWN]  = (uint16_t)BTN_DOWN;
    map->mask[ACT_MOVE_LEFT]  = (uint16_t)BTN_LEFT;
    map->mask[ACT_MOVE_RIGHT] = (uint16_t)BTN_RIGHT;
    map->mask[ACT_PRIMARY]    = (uint16_t)BTN_A;
    map->mask[ACT_SECONDARY]  = (uint16_t)BTN_B;
    map->mask[ACT_MENU]       = (uint16_t)BTN_START;
    map->mask[ACT_PING]       = (uint16_t)BTN_SELECT;
    map->mask[ACT_DASH]       = (uint16_t)BTN_DASH;
}

void input_bind_action(InputActionMap *map, InputAction act, uint16_t btn_mask) {
    if (map == NULL || (unsigned int)act >= (unsigned int)ACT_COUNT) {
        return;
    }
    map->mask[act] = btn_mask;
}

bool input_action_held(const PlayerInputState *st, const InputActionMap *map, InputAction act) {
    uint16_t btn_mask;
    if (st == NULL || map == NULL || (unsigned int)act >= (unsigned int)ACT_COUNT) {
        return false;
    }
    btn_mask = map->mask[act];
    if (btn_mask == 0U) {
        return false;
    }
    return input_is_held(st, btn_mask);
}

bool input_action_pressed(const PlayerInputState *st, const InputActionMap *map, InputAction act) {
    uint16_t btn_mask;
    if (st == NULL || map == NULL || (unsigned int)act >= (unsigned int)ACT_COUNT) {
        return false;
    }
    btn_mask = map->mask[act];
    if (btn_mask == 0U) {
        return false;
    }
    return ((st->curr_pad & btn_mask) != 0U) && ((st->prev_pad & btn_mask) == 0U);
}
