#include "keyboard.h"
#include "DRV2605L.h"
#include "hid.h"
#include <class/hid/hid.h>
#include <stdlib.h>

struct key keyboard_keys[ADC_CHANNEL_COUNT][AMUX_CHANNEL_COUNT] = {0};
struct user_config keyboard_user_config = {0};

uint32_t keyboard_last_cycle_duration = 0;

static uint8_t key_triggered = 0;

uint8_t get_bitmask_for_modifier(uint8_t keycode) {
  switch (keycode) {
  case HID_KEY_CONTROL_LEFT:
    return 0b00000001;
  case HID_KEY_SHIFT_LEFT:
    return 0b00000010;
  case HID_KEY_ALT_LEFT:
    return 0b00000100;
  case HID_KEY_GUI_LEFT:
    return 0b00001000;
  case HID_KEY_CONTROL_RIGHT:
    return 0b00010000;
  case HID_KEY_SHIFT_RIGHT:
    return 0b00100000;
  case HID_KEY_ALT_RIGHT:
    return 0b01000000;
  case HID_KEY_GUI_RIGHT:
    return 0b10000000;
  default:
    return 0b00000000;
  }
}

uint16_t get_usage_consumer_control(uint16_t value) {
  if (value > 0xFF) {
    return value & 0b0111111111111111;
  } else {
    return 0;
  }
}

void keyboard_resolve_layer(struct layer *layer, uint16_t keycode) {
  layer->type = KEY_TYPE_EMPTY;
  layer->value = 0;
  if (keycode == ____ || keycode == XXXX) {
    return;
  }
  if (keycode == KC_FN) {
    layer->type = KEY_TYPE_FN;
    layer->value = 0;
    return;
  }
  uint16_t usage_consumer_control = get_usage_consumer_control(keycode);
  if (usage_consumer_control) {
    layer->type = KEY_TYPE_CONSUMER_CONTROL;
    layer->value = usage_consumer_control;
    return;
  }
  uint8_t bitmask = get_bitmask_for_modifier(keycode);
  if (bitmask) {
    layer->type = KEY_TYPE_MODIFIER;
    layer->value = bitmask;
  } else {
    layer->type = KEY_TYPE_NORMAL;
    layer->value = keycode;
  }
}

static void reset_key_runtime(struct key *key) {
  key->is_idle = 0;
  key->idle_counter = 0;
  key->calibration.cycles_count = 0;
  key->calibration.idle_value = IDLE_VALUE_APPROX;
  key->calibration.max_distance = MAX_DISTANCE_APPROX;
  key->state.value = 0;
  key->state.distance = 0;
  key->state.distance_8bits = 0;
  key->state.filtered_distance = 0;
  key->state.filtered_distance_8bits = 0;
  key->state.velocity = 0;
  key->actuation.status = STATUS_RESET;
  key->actuation.direction = GOING_UP;
  key->actuation.direction_changed_point = 0;
}

void init_key(uint8_t adc_channel, uint8_t amux_channel, uint8_t row, uint8_t column) {
  struct key *key = &keyboard_keys[adc_channel][amux_channel];

  reset_key_runtime(key);
  key->is_enabled = 1;
  key->is_idle = 0;
  key->row = row;
  key->column = column;

  key->calibration.cycles_count = 0;
  key->calibration.idle_value = IDLE_VALUE_APPROX;
  key->calibration.max_distance = MAX_DISTANCE_APPROX;

  key->actuation.status = STATUS_RESET;
  key->actuation.trigger_offset = keyboard_user_config.trigger_offset;
  key->actuation.reset_offset = keyboard_user_config.trigger_offset - keyboard_user_config.reset_threshold;
  key->actuation.rapid_trigger_offset = keyboard_user_config.rapid_trigger_offset;
  key->actuation.is_continuous_rapid_trigger_enabled = 0;

  for (uint8_t i = 0; i < LAYERS_COUNT; i++) {
    keyboard_resolve_layer(&key->layers[i], keyboard_user_config.keymaps[i][row][column]);
  }
  keyboard_resolve_layer(&key->fn_layer, keyboard_fn_keymap[row][column]);
  key->pressed_with_fn = 0;
}

uint8_t update_key_state(struct key *key) {
  struct state state;

  // Get a reading
  state.value = keyboard_user_config.reverse_magnet_pole ? 4500 - keyboard_read_adc() : keyboard_read_adc();

  if (key->calibration.cycles_count < CALIBRATION_CYCLES) {
    // Calibrate idle value
    float delta = 0.6;
    key->calibration.idle_value = (1 - delta) * state.value + delta * key->calibration.idle_value;
    key->calibration.cycles_count++;

    return 0;
  }

  // Calibrate idle value
  if (state.value > key->calibration.idle_value) {
    // opti possible sur float
    float delta = 0.8;
    key->calibration.idle_value = (1 - delta) * state.value + delta * key->calibration.idle_value;
    state.value = key->calibration.idle_value;
  }

  // Do nothing if key is idle
  if (key->state.distance == 0 && state.value >= key->calibration.idle_value - IDLE_VALUE_OFFSET) {
    if (key->idle_counter >= IDLE_CYCLES_UNTIL_SLEEP) {
      key->is_idle = 1;
      return 0;
    }
    key->idle_counter++;
  }

  // Get distance from top
  if (state.value >= key->calibration.idle_value - IDLE_VALUE_OFFSET) {
    state.distance = 0;
    key->actuation.direction_changed_point = 0;
  } else {
    state.distance = key->calibration.idle_value - IDLE_VALUE_OFFSET - state.value;
    key->is_idle = 0;
    key->idle_counter = 0;
  }

  // Calibrate max distance value
  if (state.distance > key->calibration.max_distance) {
    key->calibration.max_distance = state.distance;
  }

  // Limit max distance
  if (state.distance >= key->calibration.max_distance - MAX_DISTANCE_OFFSET) {
    state.distance = key->calibration.max_distance;
  }

  // Map distance in percentages
  state.distance_8bits = (state.distance * 0xff) / key->calibration.max_distance;

  float delta = 0.8;
  state.filtered_distance = (1 - delta) * state.distance_8bits + delta * key->state.filtered_distance;
  state.filtered_distance_8bits = state.filtered_distance;

  // Update velocity
  state.velocity = state.filtered_distance_8bits - key->state.filtered_distance_8bits;

  // Update direction
  if (key->state.velocity > 0 && state.velocity > 0 && key->actuation.direction != GOING_DOWN) {
    key->actuation.direction = GOING_DOWN;
    if (key->actuation.direction_changed_point != 0) {
      key->actuation.direction_changed_point = key->state.filtered_distance_8bits;
    }
  } else if (key->state.velocity < 0 && state.velocity < 0 && key->actuation.direction != GOING_UP) {
    key->actuation.direction = GOING_UP;
    if (key->actuation.direction_changed_point != 255) {
      key->actuation.direction_changed_point = key->state.filtered_distance_8bits;
    }
  }

  key->state = state;
  return 1;
}

void update_key_actuation(struct key *key) {
  /**
   * https://www.youtube.com/watch?v=_Sl-T6iQr8U&t
   *
   *                          -----   |--------|                           -
   *                            |     |        |                           |
   *    is_before_reset_offset  |     |        |                           |
   *                            |     |        |                           | Continuous rapid trigger domain (deactivated when full_reset)
   *                          -----   | ------ | <- reset_offset           |
   *                            |     |        |                           |
   *                          -----   | ------ | <- trigger_offset         -
   *                            |     |        |                           |
   *                            |     |        |                           |
   *   is_after_trigger_offset  |     |        |                           | Rapid trigger domain
   *                            |     |        |                           |
   *                            |     |        |                           |
   *                          -----   |--------|                           -
   *
   */

  // if rapid trigger enable, move trigger and reset offsets according to the distance taht began the trigger

  uint32_t now = keyboard_get_time();
  uint8_t is_after_trigger_offset = key->state.distance_8bits > key->actuation.trigger_offset;
  uint8_t is_before_reset_offset = key->state.distance_8bits < key->actuation.reset_offset;
  uint8_t has_rapid_trigger = key->actuation.rapid_trigger_offset != 0;
  uint8_t is_after_rapid_trigger_offset = key->state.distance_8bits > key->actuation.direction_changed_point - key->actuation.rapid_trigger_offset + keyboard_user_config.reset_threshold;
  uint8_t is_before_rapid_reset_offset = key->state.distance_8bits < key->actuation.direction_changed_point - key->actuation.rapid_trigger_offset;

  switch (key->actuation.status) {

  case STATUS_RESET:
    // if reset, can be triggered or tap
    if (is_after_trigger_offset) {
      if (key->layers[_TAP_LAYER].value) {
        key->actuation.status = STATUS_MIGHT_BE_TAP;
        // key_triggered = 1;
      } else {
        key->actuation.status = STATUS_TRIGGERED;
        key_triggered = 1;
        hid_press_key(key, _BASE_LAYER);
      }
      key->actuation.triggered_at = now;
    }
    break;

  case STATUS_RAPID_TRIGGER_RESET:
    if (!has_rapid_trigger) {
      key->actuation.status = STATUS_RESET;
      break;
    }
    // if reset, can be triggered or tap
    if (is_after_trigger_offset && key->actuation.direction == GOING_DOWN && is_after_rapid_trigger_offset) {
      if (key->layers[_TAP_LAYER].value) {
        key->actuation.status = STATUS_MIGHT_BE_TAP;
        key_triggered = 1;
      } else {
        key->actuation.status = STATUS_TRIGGERED;
        key_triggered = 1;
        hid_press_key(key, _BASE_LAYER);
      }
      key->actuation.triggered_at = now;
    } else if (is_before_reset_offset) {
      key->actuation.status = STATUS_RESET;
    }
    break;

  case STATUS_TAP:
    // if tap, can be reset
    key->actuation.status = STATUS_RESET;
    hid_release_key(key, _TAP_LAYER);
    break;

  case STATUS_TRIGGERED:
    // if triggered, can be reset
    if (is_before_reset_offset) {
      key->actuation.status = STATUS_RESET;
      hid_release_key(key, _BASE_LAYER);
    } else if (has_rapid_trigger && key->actuation.direction == GOING_UP && is_before_rapid_reset_offset) {
      key->actuation.status = STATUS_RAPID_TRIGGER_RESET;
      hid_release_key(key, _BASE_LAYER);
    }
    break;

  default:
    break;
  }
}


// MARK: spam guard
// If many keys trigger at almost the same moment (finger on the Black Pill, board flex,
// a loose socket...), treat it as a glitch: release everything and ignore keys until all
// of them are back at rest for SPAM_QUIET_MS. If they never settle, re-calibrate.
#define SPAM_NEW_KEYS 6
#define SPAM_WINDOW_MS 20
#define SPAM_QUIET_MS 300
#define SPAM_RECALIBRATE_MS 2000

static uint32_t spam_trigger_times[SPAM_NEW_KEYS] = {0};
static uint8_t spam_trigger_index = 0;
static uint8_t spam_trigger_filled = 0;
static uint8_t spam_guard_active = 0;
static uint8_t spam_guard_busy = 0;
static uint32_t spam_guard_since = 0;
static uint32_t spam_guard_quiet_since = 0;
uint32_t keyboard_spam_guard_trips = 0;

static void spam_guard_trip(uint32_t now) {
  spam_guard_active = 1;
  spam_guard_since = now;
  spam_guard_quiet_since = now;
  spam_trigger_filled = 0;
  keyboard_spam_guard_trips++;
  for (uint8_t a = 0; a < ADC_CHANNEL_COUNT; a++) {
    for (uint8_t m = 0; m < AMUX_CHANNEL_COUNT; m++) {
      struct key *key = &keyboard_keys[a][m];
      if (!key->is_enabled) {
        continue;
      }
      if (key->actuation.status == STATUS_TRIGGERED) {
        hid_release_key(key, _BASE_LAYER);
      } else if (key->actuation.status == STATUS_TAP) {
        hid_release_key(key, _TAP_LAYER);
      }
      key->actuation.status = STATUS_RESET;
      key->actuation.direction_changed_point = 0;
    }
  }
}

static void spam_guard_note_trigger(uint32_t now) {
  spam_trigger_times[spam_trigger_index] = now;
  spam_trigger_index = (spam_trigger_index + 1) % SPAM_NEW_KEYS;
  if (spam_trigger_filled < SPAM_NEW_KEYS) {
    spam_trigger_filled++;
  }
  // spam_trigger_index now points at the oldest of the last SPAM_NEW_KEYS triggers
  if (spam_trigger_filled == SPAM_NEW_KEYS && now - spam_trigger_times[spam_trigger_index] <= SPAM_WINDOW_MS) {
    spam_guard_trip(now);
  }
}

static void spam_guard_end_of_scan(uint32_t now) {
  if (!spam_guard_active) {
    return;
  }
  if (spam_guard_busy) {
    spam_guard_quiet_since = now;
  }
  if (now - spam_guard_quiet_since >= SPAM_QUIET_MS) {
    spam_guard_active = 0;
    return;
  }
  if (now - spam_guard_since >= SPAM_RECALIBRATE_MS) {
    // Readings never came back to rest: take the current levels as the new baseline
    for (uint8_t a = 0; a < ADC_CHANNEL_COUNT; a++) {
      for (uint8_t m = 0; m < AMUX_CHANNEL_COUNT; m++) {
        if (keyboard_keys[a][m].is_enabled) {
          reset_key_runtime(&keyboard_keys[a][m]);
        }
      }
    }
    spam_guard_active = 0;
  }
}

static uint8_t is_pressed_status(uint8_t status) {
  return status == STATUS_TRIGGERED || status == STATUS_MIGHT_BE_TAP;
}

void update_key(struct key *key) {
  if (!update_key_state(key)) {
    return;
  }

  if (spam_guard_active) {
    if (key->state.distance_8bits >= key->actuation.reset_offset) {
      spam_guard_busy = 1;
    }
    return;
  }

  uint8_t was_pressed = is_pressed_status(key->actuation.status);
  update_key_actuation(key);
  if (!was_pressed && is_pressed_status(key->actuation.status)) {
    spam_guard_note_trigger(keyboard_get_time());
  }
}

void keyboard_init_keys() {
  keyboard_read_config();

  for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
    for (uint8_t col = 0; col < MATRIX_COLS; col++) {
      if (channels_by_row_col[row][col][0] != XXXX) {
        init_key(channels_by_row_col[row][col][0], channels_by_row_col[row][col][1], row, col);
      }
    }
  }
}

static uint8_t right_half_connected = 0;
static uint8_t right_half_raw = 0;
static uint32_t right_half_changed_at = 0;

static void update_right_half() {
  uint8_t raw = keyboard_is_right_half_connected();
  uint32_t now = keyboard_get_time();
  if (raw != right_half_raw) {
    right_half_raw = raw;
    right_half_changed_at = now;
    return;
  }
  if (raw == right_half_connected || now - right_half_changed_at < RIGHT_HALF_DEBOUNCE_MS) {
    return;
  }
  right_half_connected = raw;
  for (uint8_t adc_channel = RIGHT_HALF_FIRST_ADC_CHANNEL; adc_channel < ADC_CHANNEL_COUNT; adc_channel++) {
    for (uint8_t amux_channel = 0; amux_channel < AMUX_CHANNEL_COUNT; amux_channel++) {
      struct key *key = &keyboard_keys[adc_channel][amux_channel];
      if (!key->is_enabled) {
        continue;
      }
      if (key->actuation.status == STATUS_TRIGGERED) {
        hid_release_key(key, _BASE_LAYER);
      }
      // (Re)calibrate from scratch whenever the right half appears or disappears
      reset_key_runtime(key);
    }
  }
}

void keyboard_task() {
  uint32_t started_at = keyboard_get_time();
  key_triggered = 0;
  spam_guard_busy = 0;

  update_right_half();

  for (uint8_t amux_channel = 0; amux_channel < AMUX_CHANNEL_COUNT; amux_channel++) {
    keyboard_select_amux(amux_channel);
    keyboard_mux_settle();

    for (uint8_t adc_channel = 0; adc_channel < ADC_CHANNEL_COUNT; adc_channel++) {
      if (keyboard_keys[adc_channel][amux_channel].is_enabled == 0) {
        continue;
      }
      if (adc_channel >= RIGHT_HALF_FIRST_ADC_CHANNEL && !right_half_connected) {
        continue;
      }
      keyboard_select_adc(adc_channel);

      update_key(&keyboard_keys[adc_channel][amux_channel]);

      keyboard_close_adc();
    }
  }

  // If a key might be tap and a non tap key has been triggered, then the might be tap key is a normal trigger
  for (uint8_t amux_channel = 0; amux_channel < AMUX_CHANNEL_COUNT; amux_channel++) {
    for (uint8_t adc_channel = 0; adc_channel < ADC_CHANNEL_COUNT; adc_channel++) {
      if (spam_guard_active || keyboard_keys[adc_channel][amux_channel].is_enabled == 0 || keyboard_keys[adc_channel][amux_channel].actuation.status != STATUS_MIGHT_BE_TAP ||
          (adc_channel >= RIGHT_HALF_FIRST_ADC_CHANNEL && !right_half_connected)) {
        continue;
      }

      struct key *key = &keyboard_keys[adc_channel][amux_channel];
      uint8_t is_before_reset_offset = key->state.distance_8bits < key->actuation.reset_offset;
      uint8_t is_before_timeout = keyboard_get_time() - key->actuation.triggered_at <= keyboard_user_config.tap_timeout;

      // if might be tap, can be tap or triggered
      if (is_before_reset_offset && is_before_timeout) {
        key->actuation.status = STATUS_TAP;
        hid_press_key(key, _TAP_LAYER);
      } else if (!is_before_timeout || key_triggered) {
        key->actuation.status = STATUS_TRIGGERED;
        hid_press_key(key, _BASE_LAYER);
      }
    }
  }

  spam_guard_end_of_scan(keyboard_get_time());

  keyboard_last_cycle_duration = keyboard_get_time() - started_at;
}
