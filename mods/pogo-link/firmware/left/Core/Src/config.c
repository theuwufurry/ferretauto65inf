#include "config.h"
#include "keyboard.h"
#include "stdlib.h"
#include <class/hid/hid.h>

// ferret auto 65 inf (split65) keymap. Generated from the KiCad schematics (Key / Net fields).
// Changes from the schematic labels: top-left is Esc (Fn+Esc = `), right Ctrl position is Fn.

const struct user_config keyboard_default_user_config = {
    .reverse_magnet_pole = DEFAULT_REVERSE_MAGNET_POLE,
    .trigger_offset = DEFAULT_TRIGGER_OFFSET,
    .reset_threshold = DEFAULT_RESET_THRESHOLD,
    .rapid_trigger_offset = DEFAULT_RAPID_TRIGGER_OFFSET,
    .screaming_velocity_trigger = DEFAULT_SCREAMING_VELOCITY_TRIGGER,
    .tap_timeout = DEFAULT_TAP_TIMEOUT,
    .keymaps = {
        // clang-format off
        [_BASE_LAYER] = {
            {HID_KEY_ESCAPE, HID_KEY_1, HID_KEY_2, HID_KEY_3, HID_KEY_4, HID_KEY_5, HID_KEY_6, HID_KEY_7, HID_KEY_8, HID_KEY_9, HID_KEY_0, HID_KEY_MINUS, HID_KEY_EQUAL, HID_KEY_BACKSPACE, HID_KEY_DELETE},
            {HID_KEY_TAB, HID_KEY_Q, HID_KEY_W, HID_KEY_E, HID_KEY_R, HID_KEY_T, HID_KEY_Y, HID_KEY_U, HID_KEY_I, HID_KEY_O, HID_KEY_P, HID_KEY_BRACKET_LEFT, HID_KEY_BRACKET_RIGHT, HID_KEY_BACKSLASH, HID_KEY_PAGE_UP},
            {HID_KEY_CAPS_LOCK, HID_KEY_A, HID_KEY_S, HID_KEY_D, HID_KEY_F, HID_KEY_G, HID_KEY_H, HID_KEY_J, HID_KEY_K, HID_KEY_L, HID_KEY_SEMICOLON, HID_KEY_APOSTROPHE, HID_KEY_ENTER, HID_KEY_PAGE_DOWN, XXXX},
            {HID_KEY_SHIFT_LEFT, HID_KEY_Z, HID_KEY_X, HID_KEY_C, HID_KEY_V, HID_KEY_B, HID_KEY_N, HID_KEY_M, HID_KEY_COMMA, HID_KEY_PERIOD, HID_KEY_SLASH, HID_KEY_SHIFT_RIGHT, HID_KEY_ARROW_UP, HID_KEY_END, XXXX},
            {HID_KEY_CONTROL_LEFT, HID_KEY_GUI_LEFT, HID_KEY_ALT_LEFT, HID_KEY_SPACE, HID_KEY_SPACE, HID_KEY_ALT_RIGHT, HID_KEY_GUI_RIGHT, KC_FN, HID_KEY_ARROW_LEFT, HID_KEY_ARROW_DOWN, HID_KEY_ARROW_RIGHT, XXXX, XXXX, XXXX, XXXX},
        },
        [_TAP_LAYER] = {
            {____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____},
            {____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____},
            {____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, XXXX},
            {____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, XXXX},
            {____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, XXXX, XXXX, XXXX, XXXX},
        },
        // clang-format on
    }};

// Held Fn layer (____ = same as base layer)
const uint16_t keyboard_fn_keymap[MATRIX_ROWS][MATRIX_COLS] = {
    // clang-format off
            {HID_KEY_GRAVE, HID_KEY_F1, HID_KEY_F2, HID_KEY_F3, HID_KEY_F4, HID_KEY_F5, HID_KEY_F6, HID_KEY_F7, HID_KEY_F8, HID_KEY_F9, HID_KEY_F10, HID_KEY_F11, HID_KEY_F12, SPECIAL(HID_USAGE_CONSUMER_MUTE), SPECIAL(HID_USAGE_CONSUMER_PLAY_PAUSE)},
            {____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, HID_KEY_HOME},
            {____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, HID_KEY_END, ____},
            {____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, ____, SPECIAL(HID_USAGE_CONSUMER_VOLUME_INCREMENT), HID_KEY_PRINT_SCREEN, ____},
            {____, ____, ____, ____, HID_KEY_CONTROL_RIGHT, ____, ____, ____, SPECIAL(HID_USAGE_CONSUMER_SCAN_PREVIOUS), SPECIAL(HID_USAGE_CONSUMER_VOLUME_DECREMENT), SPECIAL(HID_USAGE_CONSUMER_SCAN_NEXT), ____, ____, ____, ____},
    // clang-format on
};

// {adc_channel, amux_channel}: ADC 0-1 = left half, ADC 2-4 = right half (over the cable)
const uint8_t channels_by_row_col[MATRIX_ROWS][MATRIX_COLS][2] = {
            {{0, 0}, {0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 5}, {0, 6}, {2, 0}, {2, 1}, {2, 2}, {2, 3}, {2, 4}, {2, 5}, {2, 6}, {2, 7}},
            {{0, 7}, {0, 8}, {0, 9}, {0, 10}, {0, 11}, {0, 12}, {2, 8}, {2, 9}, {2, 10}, {2, 11}, {2, 12}, {2, 13}, {2, 14}, {2, 15}, {3, 0}},
            {{0, 13}, {0, 14}, {0, 15}, {1, 0}, {1, 1}, {1, 2}, {3, 1}, {3, 2}, {3, 3}, {3, 4}, {3, 5}, {3, 6}, {3, 7}, {3, 8}, {XXXX, XXXX}},
            {{1, 3}, {1, 4}, {1, 5}, {1, 6}, {1, 7}, {1, 8}, {3, 9}, {3, 10}, {3, 11}, {3, 12}, {3, 13}, {3, 14}, {3, 15}, {4, 0}, {XXXX, XXXX}},
            {{1, 9}, {1, 10}, {1, 11}, {1, 12}, {4, 1}, {4, 2}, {4, 3}, {4, 4}, {4, 5}, {4, 6}, {4, 7}, {XXXX, XXXX}, {XXXX, XXXX}, {XXXX, XXXX}, {XXXX, XXXX}},
};
