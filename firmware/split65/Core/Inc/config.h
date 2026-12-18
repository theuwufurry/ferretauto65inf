#ifndef __CONFIG_H
#define __CONFIG_H

#include <stdint.h>

// ferret auto 65 inf (split65) - based on Macrolev by heiso

#define DEFAULT_REVERSE_MAGNET_POLE 0
#define DEFAULT_TRIGGER_OFFSET 64
#define DEFAULT_RESET_THRESHOLD 3
#define DEFAULT_RAPID_TRIGGER_OFFSET 40
#define DEFAULT_SCREAMING_VELOCITY_TRIGGER 45
#define DEFAULT_TAP_TIMEOUT 200

#define ADC_CHANNEL_COUNT 5
#define AMUX_SELECT_PINS_COUNT 4
#define AMUX_CHANNEL_COUNT 16

// ADC channels 0-1 (PA3, PA4) are on the left half, 2-4 (PA5-PA7) come over the cable from the right half
#define RIGHT_HALF_FIRST_ADC_CHANNEL 2
// Right half must be seen (DETECT low) this long before its keys are used
#define RIGHT_HALF_DEBOUNCE_MS 50
// Wait after switching the mux before sampling (cable + mux settling)
#define AMUX_SETTLE_US 3

#define MATRIX_ROWS 5
#define MATRIX_COLS 15

// Keycode for the Fn key (unused HID usage, never sent to the host)
#define KC_FN 0x00FD

extern const struct user_config keyboard_default_user_config;
extern const uint8_t channels_by_row_col[MATRIX_ROWS][MATRIX_COLS][2];
extern const uint16_t keyboard_fn_keymap[MATRIX_ROWS][MATRIX_COLS];

#endif /* __CONFIG_H */
