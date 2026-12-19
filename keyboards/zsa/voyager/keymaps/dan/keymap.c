// Copyright 2026 Daniel
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "navigator.h"
#include "os_detection.h"

// Tap: KC_EQUAL, Hold: KC_ESCAPE (uses LT for tap/hold detection)
#define DUAL_FUNC_0 LT(5, KC_5)

enum layers {
    _BASE,
    _NAV,
    _UTIL,
    _EVE,
    _GTA,
};

// Game layers in picker order: double-tap the bottom-right key, then press 1
// for the first entry, 2 for the second and so on. 0 leaves every game layer.
static const uint8_t game_layers[] = {_EVE, _GTA};
#define GAME_PICK_TIMEOUT 2000

static bool     game_picking;
static uint16_t game_pick_timer;

// Workspace switching — macOS: Ctrl+Arrow, Linux: GUI+HJKL
enum custom_keycodes {
    WS_LEFT = SAFE_RANGE,
    WS_DOWN,
    WS_UP,
    WS_RIGHT,
    AM_LOCK,  // toggle auto-mouse lockout (prevents trackball bumps from activating the mouse layer)
    // Flight modes: each picks what the trackball drives. Keep these consecutive
    // and in the same order as fly_mode_t.
    FLY_STK,  // stick: roll and pitch
    FLY_THR,  // throttle
    FLY_TIL,  // nose wheel tiller
    FLY_TRM,  // elevator trim
};

enum td_keycodes {
    TD_LAYER_TOGGLE,
    TD_OH_HIGH,  // tap: Ctrl+3 (overheat high rack), hold: MO(_NAV)
    TD_OH_MID,   // tap: Ctrl+2 (overheat mid rack),  hold: Shift
    TD_OH_LOW,   // tap: Ctrl+1 (overheat low rack),  hold: CTRL
};

static void game_layers_off(void) {
    for (uint8_t i = 0; i < ARRAY_SIZE(game_layers); i++) {
        layer_off(game_layers[i]);
    }
}

// The next key press after the double tap picks the game. It is read from the
// base layer so the number row works whatever layer is active. The press is
// swallowed, whichever key it is.
static void game_pick(keyrecord_t *record) {
    game_picking = false;
    uint16_t keycode = keymap_key_to_keycode(_BASE, record->event.key);
    if (keycode == KC_0) {
        game_layers_off();
    } else if (keycode >= KC_1 && keycode <= KC_9 && keycode - KC_1 < ARRAY_SIZE(game_layers)) {
        game_layers_off();
        layer_on(game_layers[keycode - KC_1]);
    }
}

// Single tap: toggle mouse layer (_UTIL), double tap: pick a game layer
// When exiting mouse mode, auto_mouse_reset_trigger() must be used instead of
// layer_invert() so the trackball cooldown fires and the layer doesn't
// immediately re-engage. layer_state_set_user() clears scroll state on deactivation.
static void td_layer_toggle_finished(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        if (layer_state_is(_UTIL)) {
            auto_mouse_reset_trigger(true);
        } else {
            layer_on(_UTIL);
        }
    } else if (state->count == 2) {
        game_picking    = true;
        game_pick_timer = timer_read();
    }
}

// Overheat high rack: tap = Ctrl+3, hold = MO(_NAV)
static void td_oh_high_finished(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        if (state->pressed) {
            layer_on(_NAV);
        } else {
            tap_code16(LCTL(KC_3));
        }
    }
}
static void td_oh_high_reset(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        layer_off(_NAV);
    }
}

// Overheat mid rack: tap = Ctrl+2, hold = Shift
static void td_oh_mid_finished(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        if (state->pressed) {
            register_code(KC_LEFT_SHIFT);
        } else {
            tap_code16(LCTL(KC_2));
        }
    }
}
static void td_oh_mid_reset(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        unregister_code(KC_LEFT_SHIFT);
        clear_mods();
        send_keyboard_report();
    }
}

// Overheat low rack: tap = Ctrl+1, hold = CTRL
static void td_oh_low_finished(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        if (state->pressed) {
            register_code(KC_LEFT_CTRL);
        } else {
            tap_code16(LCTL(KC_1));
        }
    }
}
static void td_oh_low_reset(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        unregister_code(KC_LEFT_CTRL);
        clear_mods();
        send_keyboard_report();
    }
}

tap_dance_action_t tap_dance_actions[] = {
    [TD_LAYER_TOGGLE] = ACTION_TAP_DANCE_FN_ADVANCED(NULL, td_layer_toggle_finished, NULL),
    [TD_OH_HIGH]      = ACTION_TAP_DANCE_FN_ADVANCED(NULL, td_oh_high_finished, td_oh_high_reset),
    [TD_OH_MID]       = ACTION_TAP_DANCE_FN_ADVANCED(NULL, td_oh_mid_finished,  td_oh_mid_reset),
    [TD_OH_LOW]       = ACTION_TAP_DANCE_FN_ADVANCED(NULL, td_oh_low_finished,  td_oh_low_reset),
};


const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [_BASE] = LAYOUT(
        DUAL_FUNC_0,    KC_1,           KC_2,           KC_3,           KC_4,           KC_5,                                           KC_6,           KC_7,           KC_8,           KC_9,           KC_0,           KC_MINUS,
        MO(_NAV),       KC_Q,           KC_W,           KC_E,           KC_R,           KC_T,                                           KC_Y,           KC_U,           KC_I,           KC_O,           KC_P,           KC_BSLS,
        KC_LEFT_GUI,    KC_A,           KC_S,           KC_D,           KC_F,           KC_G,                                           KC_H,           KC_J,           KC_K,           KC_L,           KC_SCLN,        KC_QUOTE,
        KC_LEFT_CTRL,   KC_Z,           KC_X,           KC_C,           KC_V,           KC_B,                                           KC_N,           KC_M,           KC_COMMA,       KC_DOT,         KC_SLASH,       TD(TD_LAYER_TOGGLE),
                                                        MT(MOD_LALT, KC_BSPC), KC_LSFT,                                        MT(MOD_RSFT, KC_ENTER), MT(MOD_RALT, KC_SPACE)
    ),

    [_NAV] = LAYOUT(
        KC_GRV,         KC_F1,          KC_F2,          KC_F3,          KC_F4,          KC_F5,                                          KC_F6,          KC_F7,          KC_F8,          KC_F9,          KC_F10,         KC_F11,
        _______,        _______,        _______,        _______,        KC_PSCR,        KC_SCRL,                                        _______,        KC_LBRC,        KC_RBRC,        KC_LCBR,        KC_RCBR,        KC_F12,
        _______,        _______,        _______,        _______,        FLY_STK,        FLY_THR,                                        KC_LEFT,        KC_DOWN,        KC_UP,          KC_RIGHT,       _______,        _______,
        _______,        _______,        _______,        _______,        FLY_TIL,        FLY_TRM,                                        KC_HOME,        KC_PGDN,        KC_PGUP,        KC_END,         KC_APP,         AM_LOCK,
                                                        KC_DEL,         KC_TAB,                                                         KC_TAB,         KC_INS
    ),

    // Navigator automouse layer — activates automatically when trackball moves
    [_UTIL] = LAYOUT(
        NAVIGATOR_DEC_CPI, NAVIGATOR_INC_CPI, _______,     _______,        _______,        _______,                                        _______,        _______,        _______,        _______,        _______,        _______,
        _______,        _______,        _______,        _______,        _______,        _______,                                        _______,        _______,        _______,        _______,        _______,        _______,
        _______,        _______,        _______,        _______,        _______,        _______,                                        MS_LEFT,        MS_DOWN,        MS_UP,          MS_RGHT,       _______,        _______,
        _______,        _______,        _______,        _______,        _______,        _______,                                        _______,        _______,        _______,        _______,        _______,        TD(TD_LAYER_TOGGLE),
                                                        TOGGLE_SCROLL,  MS_BTN1,                                                        MS_BTN2,        MS_BTN3
    ),

    // EVE Online module layer
    // QWERT = high slots 1-5 (F1-F5), ASDFG = mid slots 1-5 (Alt+F1-F5), ZXCVB = low slots 1-5 (Cmd+F1-F5)
    // Number row: dock/jump (D), lock target (F16), approach (Q), keep at range (E), align to (A), warp to (S)
    [_EVE] = LAYOUT(
        KC_D,           KC_F16,         KC_Q,           KC_E,           KC_A,           KC_S,                                           _______,        _______,        _______,        _______,        _______,        _______,
        TD(TD_OH_HIGH), KC_F1,          KC_F2,          KC_F3,          KC_F4,          KC_F5,                                          KC_F13,         LCTL(KC_F),     LCTL(KC_I),     LCTL(KC_L),     KC_LBRC,        KC_RBRC,
        TD(TD_OH_MID),  LALT(KC_F1),    LALT(KC_F2),    LALT(KC_F3),    LALT(KC_F4),    LALT(KC_F5),                                    WS_LEFT,        WS_DOWN,        WS_UP,          WS_RIGHT,       _______,        _______,
        TD(TD_OH_LOW),  LGUI(KC_F1),    LGUI(KC_F2),    LGUI(KC_F3),    LGUI(KC_F4),    LGUI(KC_F5),                                    LCTL(LALT(KC_SPC)), KC_M,      LSFT(KC_M),     _______,        _______,        TD(TD_LAYER_TOGGLE),
                                                        _______,        _______,                                                        _______,        _______
    ),

    // GTA: Tab in place of GUI. Plain Shift, Enter and Space on the thumbs, so
    // they can be held. Backspace keeps Alt on hold.
    [_GTA] = LAYOUT(
        _______,        _______,        _______,        _______,        _______,        _______,                                        _______,        _______,        _______,        _______,        _______,        _______,
        _______,        _______,        _______,        _______,        _______,        _______,                                        _______,        _______,        _______,        _______,        _______,        _______,
        KC_TAB,         _______,        _______,        _______,        _______,        _______,                                        _______,        _______,        _______,        _______,        _______,        _______,
        _______,        _______,        _______,        _______,        _______,        _______,                                        _______,        _______,        _______,        _______,        _______,        _______,
                                                        _______,        KC_LSFT,                                                        KC_ENTER,       KC_SPACE
    ),
};

// ---------------------------------------------------------------------------
// Flight mode — trackball as a joystick
// ---------------------------------------------------------------------------
//
// F, G, V and B on the NAV layer pick what the trackball drives: the stick,
// the throttle, the tiller or the elevator trim. Pressing the active mode's key again gives the ball
// back to the mouse. Switching between modes leaves every axis where it is,
// so a climb keeps its back pressure while you set the throttle. Going back
// to the mouse returns the stick and tiller to center over FLY_CENTER_MS.
// Throttle and trim always hold. The mouse report is zeroed in every flight mode so
// the cursor stays put and auto-mouse stays off.
//
// Rolling the ball toward you pulls the stick back. Rolling it away adds
// throttle. Rolling it toward you trims nose up. Left and right roll the
// stick and steer the tiller.

enum fly_axis { AX_ROLL, AX_PITCH, AX_THROTTLE, AX_TILLER, AX_TRIM, AX_COUNT };
_Static_assert(JOYSTICK_AXIS_COUNT == AX_COUNT, "one joystick axis per flight control");

typedef enum { FLY_MOUSE, FLY_STICK, FLY_THROTTLE, FLY_TILLER, FLY_TRIM } fly_mode_t;

static fly_mode_t fly_mode = FLY_MOUSE;
// Throttle starts at idle. Zero would be half throttle to the sim.
static int32_t  fly_axes[AX_COUNT] = {[AX_THROTTLE] = -JOYSTICK_MAX_VALUE};
static uint16_t fly_last_tick;
// Recent stick motion per axis, in counts * 256. Fades with a time constant
// of about 32 ms, a few trackball reads. Used to tell which axis you are moving.
static uint32_t fly_motion[2];

static void fly_select(fly_mode_t mode) {
    fly_mode      = (fly_mode == mode) ? FLY_MOUSE : mode;
    fly_motion[0] = 0;
    fly_motion[1] = 0;
    if (fly_mode != FLY_MOUSE) {
        layer_off(_UTIL);
    }
}

static int32_t fly_clamp(int32_t v) {
    if (v > JOYSTICK_MAX_VALUE) return JOYSTICK_MAX_VALUE;
    if (v < -JOYSTICK_MAX_VALUE) return -JOYSTICK_MAX_VALUE;
    return v;
}

static void fly_move(enum fly_axis axis, int16_t counts) {
    fly_axes[axis] = fly_clamp(fly_axes[axis] + (int32_t)counts * JOYSTICK_MAX_VALUE / FLY_FULL_COUNTS);
}

// Move an axis toward zero by step without crossing it.
static void fly_center(enum fly_axis axis, int32_t step) {
    int32_t v = fly_axes[axis];
    fly_axes[axis] = (v > step) ? v - step : (v < -step) ? v + step : 0;
}

// Drop motion on an axis that is much smaller than the other, so a pitch
// stroke does not leak into roll and the reverse. Diagonals pass.
static void fly_filter_stick(int16_t *x, int16_t *y, uint16_t elapsed) {
    for (uint16_t t = 0; t < elapsed && (fly_motion[0] || fly_motion[1]); t++) {
        fly_motion[0] -= (fly_motion[0] + 31) >> 5;
        fly_motion[1] -= (fly_motion[1] + 31) >> 5;
    }
    fly_motion[0] += (uint32_t)abs(*x) << 8;
    fly_motion[1] += (uint32_t)abs(*y) << 8;

    uint32_t major = MAX(fly_motion[0], fly_motion[1]);
    if (fly_motion[0] * FLY_AXIS_RATIO < major) *x = 0;
    if (fly_motion[1] * FLY_AXIS_RATIO < major) *y = 0;
}

report_mouse_t pointing_device_task_user(report_mouse_t mouse_report) {
    uint16_t elapsed = timer_elapsed(fly_last_tick);
    fly_last_tick    = timer_read();
    int16_t x        = mouse_report.x;
    int16_t y        = mouse_report.y;

    switch (fly_mode) {
    case FLY_MOUSE: {
        int32_t step = (int32_t)elapsed * JOYSTICK_MAX_VALUE / FLY_CENTER_MS;
        fly_center(AX_ROLL, step);
        fly_center(AX_PITCH, step);
        fly_center(AX_TILLER, step);
        break;
    }
    case FLY_STICK:
        fly_filter_stick(&x, &y, elapsed);
        fly_move(AX_ROLL, x);
        fly_move(AX_PITCH, y);
        break;
    case FLY_THROTTLE:
        fly_move(AX_THROTTLE, -y);
        break;
    case FLY_TILLER:
        fly_move(AX_TILLER, x);
        break;
    case FLY_TRIM:
        fly_move(AX_TRIM, y);
        break;
    }

    for (uint8_t i = 0; i < AX_COUNT; i++) {
        joystick_set_axis(i, fly_axes[i]);
    }
    if (fly_mode != FLY_MOUSE) {
        mouse_report.x = 0;
        mouse_report.y = 0;
    }
    return mouse_report;
}

// A mod-tap sends its tap key on release, and QMK releases it again about
// 1 ms later. Games that read key state once per frame miss that. So the tap
// key stays down for MOD_TAP_HOLD_MS after release, without blocking the
// keyboard. 50 ms covers a game running at 20 fps or faster.
#define MOD_TAP_HOLD_MS 50

typedef struct {
    uint8_t        keycode;  // KC_NO when the slot is free
    deferred_token token;
} held_tap_t;

// One slot per mod-tap key in the keymap is enough.
static held_tap_t held_taps[4];

static uint32_t held_tap_release(uint32_t trigger_time, void *cb_arg) {
    held_tap_t *tap = cb_arg;
    unregister_code(tap->keycode);
    tap->keycode = KC_NO;
    return 0;
}

static held_tap_t *held_tap_find(uint8_t keycode) {
    for (uint8_t i = 0; i < ARRAY_SIZE(held_taps); i++) {
        if (held_taps[i].keycode == keycode) return &held_taps[i];
    }
    return NULL;
}

// Returns false when the release was taken over and must not reach QMK.
static bool process_mod_tap(uint16_t keycode, keyrecord_t *record) {
    if (record->tap.count == 0) return true;
    uint8_t     tap_keycode = QK_MOD_TAP_GET_TAP_KEYCODE(keycode);
    held_tap_t *held        = held_tap_find(tap_keycode);
    if (record->event.pressed) {
        // Tapped again before the hold ran out. Release first, so the host
        // sees a second press.
        if (held) {
            cancel_deferred_exec(held->token);
            held_tap_release(0, held);
        }
        return true;
    }
    if (held) return true;
    held = held_tap_find(KC_NO);
    if (!held) return true;
    held->token = defer_exec(MOD_TAP_HOLD_MS, held_tap_release, held);
    if (held->token == INVALID_DEFERRED_TOKEN) return true;
    held->keycode = tap_keycode;
    return false;
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (game_picking && record->event.pressed) {
        game_pick(record);
        return false;
    }

    switch (keycode) {
    case QK_MOD_TAP ... QK_MOD_TAP_MAX:
        return process_mod_tap(keycode, record);

    case WS_LEFT:
    case WS_DOWN:
    case WS_UP:
    case WS_RIGHT: {
        if (!record->event.pressed) return false;
        bool is_macos = detected_host_os() != OS_LINUX;
        uint16_t key = (keycode == WS_LEFT)  ? (is_macos ? LCTL(KC_LEFT)  : LGUI(KC_H)) :
                       (keycode == WS_DOWN)  ? (is_macos ? LCTL(KC_DOWN)  : LGUI(KC_J)) :
                       (keycode == WS_UP)    ? (is_macos ? LCTL(KC_UP)    : LGUI(KC_K)) :
                                               (is_macos ? LCTL(KC_RIGHT) : LGUI(KC_L));
        tap_code16(key);
        clear_mods();
        send_keyboard_report();
        return false;
    }
    case AM_LOCK:
        // Toggle the auto-mouse lockout. While locked, trackball bumps no longer
        // activate the mouse layer (_UTIL) — useful during games. If the mouse
        // layer is already active when we lock, drop out of it immediately.
        if (record->event.pressed) {
            bool enabled = !get_auto_mouse_enable();
            set_auto_mouse_enable(enabled);
            if (!enabled) {
                layer_off(_UTIL);
            }
        }
        return false;

    case FLY_STK:
    case FLY_THR:
    case FLY_TIL:
    case FLY_TRM:
        if (record->event.pressed) {
            fly_select(FLY_STICK + (keycode - FLY_STK));
        }
        return false;

    case QK_MODS ... QK_MODS_MAX:
        // Mouse and consumer keys with modifiers work inconsistently across OSes.
        // Ensure modifiers are always applied to the key that was pressed.
        if (IS_MOUSE_KEYCODE(QK_MODS_GET_BASIC_KEYCODE(keycode))) {
            if (record->event.pressed) {
                add_mods(QK_MODS_GET_MODS(keycode));
                send_keyboard_report();
                wait_ms(2);
                register_code(QK_MODS_GET_BASIC_KEYCODE(keycode));
                return false;
            } else {
                wait_ms(2);
                del_mods(QK_MODS_GET_MODS(keycode));
            }
        }
        break;

    case DUAL_FUNC_0:
        if (record->tap.count > 0) {
            if (record->event.pressed) {
                register_code16(KC_EQUAL);
            } else {
                unregister_code16(KC_EQUAL);
            }
        } else {
            if (record->event.pressed) {
                register_code16(KC_ESCAPE);
            } else {
                unregister_code16(KC_ESCAPE);
            }
        }
        return false;

    }
    return true;
}

// Keep the mouse layer active as long as it is on — only the layer toggle key
// turns it off. Without this, the layer would time out after AUTO_MOUSE_TIME ms
// of inactivity.
bool auto_mouse_activation(report_mouse_t mouse_report) {
    if (layer_state_is(_UTIL)) return true;
    return abs(mouse_report.x) > AUTO_MOUSE_THRESHOLD ||
           abs(mouse_report.y) > AUTO_MOUSE_THRESHOLD ||
           mouse_report.buttons;
}

// ---------------------------------------------------------------------------
// RGB Matrix — per-layer lighting
// ---------------------------------------------------------------------------
//
// LED index map (52 keys):
//   Left hand:  0-5 (row 0), 6-11 (row 1), 12-17 (row 2), 18-23 (row 3), 24-25 (thumbs)
//   Right hand: 26-31 (row 0), 32-37 (row 1), 38-43 (row 2), 44-49 (row 3), 50-51 (thumbs)

// Colors (R, G, B)
#define CLR_TEAL        0, 80, 80
#define CLR_TEAL_BRIGHT 0, 160, 160
#define CLR_ORANGE      180, 80, 0
#define CLR_ORANGE_DIM  60, 25, 0
#define CLR_WHITE       200, 200, 200
#define CLR_PURPLE      100, 0, 160
#define CLR_PURPLE_DIM  30, 0, 50
#define CLR_GREEN       0, 200, 0
#define CLR_CYAN        0, 180, 180
#define CLR_YELLOW      200, 180, 0
#define CLR_PINK        255, 50, 130
#define CLR_RED         200, 0, 0
#define CLR_BLUE        0, 0, 200
#define CLR_BLUE_PULSE  0, 0, 120
#define CLR_OFF         0, 0, 0
#define REACTIVE_FADE_MS 300

static void set_all(uint8_t led_min, uint8_t led_max, uint8_t r, uint8_t g, uint8_t b) {
    for (uint8_t i = led_min; i < led_max; i++) {
        rgb_matrix_set_color(i, r, g, b);
    }
}

// Set color for a range of LEDs, respecting the batch window
static void set_range(uint8_t first, uint8_t last, uint8_t led_min, uint8_t led_max, uint8_t r, uint8_t g, uint8_t b) {
    uint8_t start = (first > led_min) ? first : led_min;
    uint8_t end   = (last < led_max) ? last : led_max;
    for (uint8_t i = start; i < end; i++) {
        rgb_matrix_set_color(i, r, g, b);
    }
}

// Set color for a single LED if it falls within the batch window
static void set_led(uint8_t idx, uint8_t led_min, uint8_t led_max, uint8_t r, uint8_t g, uint8_t b) {
    if (idx >= led_min && idx < led_max) {
        rgb_matrix_set_color(idx, r, g, b);
    }
}

// Set a single LED to a rainbow color based on timer, offset per key for spread
static void set_led_rainbow(uint8_t idx, uint8_t led_min, uint8_t led_max, uint8_t offset) {
    if (idx < led_min || idx >= led_max) return;
    uint8_t hue = (uint8_t)((timer_read() / 4) + (offset * 60));
    HSV hsv = {hue, 255, 200};
    RGB rgb = hsv_to_rgb(hsv);
    rgb_matrix_set_color(idx, rgb.r, rgb.g, rgb.b);
}

bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    uint8_t layer = get_highest_layer(layer_state);
    bool gui_held = get_mods() & MOD_MASK_GUI;

    switch (layer) {
    case _BASE:
        set_all(led_min, led_max, CLR_TEAL);
        // WASD: W (8), A (13), S (14), D (15) — green
        set_led(8, led_min, led_max, CLR_GREEN);
        set_range(13, 16, led_min, led_max, CLR_GREEN);
        // Home row right: H J K L (38-41)
        if (gui_held) {
            // Rainbow pulse when Cmd is held
            set_led_rainbow(38, led_min, led_max, 0);
            set_led_rainbow(39, led_min, led_max, 1);
            set_led_rainbow(40, led_min, led_max, 2);
            set_led_rainbow(41, led_min, led_max, 3);
        } else {
            set_range(38, 42, led_min, led_max, CLR_TEAL_BRIGHT);
        }
        break;

    case _NAV:
        set_all(led_min, led_max, CLR_ORANGE_DIM);
        // F-keys: left F1-F5 (1-5), right F6-F11 (26-31), F12 (37) — bright purple
        set_range(1, 6, led_min, led_max, CLR_PURPLE);
        set_range(26, 32, led_min, led_max, CLR_PURPLE);
        set_led(37, led_min, led_max, CLR_PURPLE);
        // Arrow keys: H J K L positions (38-41) — bright white
        set_range(38, 42, led_min, led_max, CLR_WHITE);
        // [ ] { } at U I O P positions (33-36) — cyan
        set_range(33, 37, led_min, led_max, CLR_CYAN);
        // Grave/tilde at top-left (0) — cyan (symbol family)
        set_led(0, led_min, led_max, CLR_CYAN);
        // Nav cluster Home/PgDn/PgUp/End under arrows (44-47) — yellow
        set_range(44, 48, led_min, led_max, CLR_YELLOW);
        // Menu/App at the / position (48) — blue
        set_led(48, led_min, led_max, CLR_BLUE);
        // Print Screen / Scroll Lock on left index R/T (10-11) — pink (system pair)
        set_range(10, 12, led_min, led_max, CLR_PINK);
        // Delete on left-outer thumb (24) — red (destructive)
        set_led(24, led_min, led_max, CLR_RED);
        // Insert on right-outer thumb (51) — green (additive, mirrors red Delete)
        set_led(51, led_min, led_max, CLR_GREEN);
        // Auto-mouse lockout toggle (bottom-right, 49) — green when unlocked
        // (the global override below paints it red when locked)
        set_led(49, led_min, led_max, CLR_GREEN);
        // Flight modes: stick F (16), throttle G (17), tiller V (22) — blue
        set_led(16, led_min, led_max, CLR_BLUE);
        set_led(17, led_min, led_max, CLR_BLUE);
        set_led(22, led_min, led_max, CLR_BLUE);
        break;

    case _EVE:
        set_all(led_min, led_max, CLR_OFF);
        // Navigation row (0-5): dock, lock target, approach, keep at range, align to, warp to — cyan
        set_range(0, 6, led_min, led_max, CLR_CYAN);
        // Lock target (index 1) — red to distinguish from nav keys
        set_led(1, led_min, led_max, CLR_RED);
        // Set full speed (N position, index 44) — cyan
        set_led(44, led_min, led_max, CLR_CYAN);
        // Overheat rack keys (6, 12, 18) — match rack colors
        set_led(6,  led_min, led_max, CLR_RED);
        set_led(12, led_min, led_max, CLR_BLUE);
        set_led(18, led_min, led_max, CLR_ORANGE);
        // High slots: QWERT (left row 1, indices 7-11) — red
        set_range(7, 12, led_min, led_max, CLR_RED);
        // Mid slots: ASDFG (left row 2, indices 13-17) — blue
        set_range(13, 18, led_min, led_max, CLR_BLUE);
        // Low slots: ZXCVB (left row 3, indices 19-23) — orange
        set_range(19, 24, led_min, led_max, CLR_ORANGE);
        // PTT key: Y position (32) — pink
        set_led(32, led_min, led_max, CLR_PINK);
        // Window shortcuts: U/I/O (33-35) fleet/inventory/local — green
        // Scan tools: P/\ (36-37) dscan/probe — green
        set_range(33, 38, led_min, led_max, CLR_GREEN);
        // Map keys: M/comma (45-46) system/galaxy map — green
        set_led(45, led_min, led_max, CLR_GREEN);
        set_led(46, led_min, led_max, CLR_GREEN);
        // Workspace switch: HJKL (38-41) — rainbow pulse
        set_led_rainbow(38, led_min, led_max, 0);
        set_led_rainbow(39, led_min, led_max, 1);
        set_led_rainbow(40, led_min, led_max, 2);
        set_led_rainbow(41, led_min, led_max, 3);
        // Thumb mouse buttons fall through from UTIL (24, 25, 50, 51) — green
        set_led(24, led_min, led_max, CLR_GREEN);
        set_led(25, led_min, led_max, CLR_GREEN);
        set_led(50, led_min, led_max, CLR_GREEN);
        set_led(51, led_min, led_max, CLR_GREEN);
        // Toggle key (bottom-right, index 49) — white
        set_led(49, led_min, led_max, CLR_WHITE);
        break;

    case _GTA:
        set_all(led_min, led_max, CLR_TEAL);
        // WASD: W (8), A (13), S (14), D (15) — green
        set_led(8, led_min, led_max, CLR_GREEN);
        set_range(13, 16, led_min, led_max, CLR_GREEN);
        // Tab in place of GUI (12) — yellow
        set_led(12, led_min, led_max, CLR_YELLOW);
        // Plain thumb keys (25, 50, 51) — orange
        set_led(25, led_min, led_max, CLR_ORANGE);
        set_led(50, led_min, led_max, CLR_ORANGE);
        set_led(51, led_min, led_max, CLR_ORANGE);
        // Toggle key (bottom-right, index 49) — white
        set_led(49, led_min, led_max, CLR_WHITE);
        break;

    case _UTIL:
        if (set_scrolling) {
            // Scroll mode active — blue pulse
            set_all(led_min, led_max, CLR_BLUE_PULSE);
        } else {
            set_all(led_min, led_max, CLR_PURPLE_DIM);
        }
        // CPI keys (0, 1) — yellow
        set_led(0, led_min, led_max, CLR_YELLOW);
        set_led(1, led_min, led_max, CLR_YELLOW);
        // Mouse buttons + scroll toggle on thumbs: (24) (25) (50) (51) — green
        set_led(24, led_min, led_max, CLR_GREEN);
        set_led(25, led_min, led_max, CLR_GREEN);
        set_led(50, led_min, led_max, CLR_GREEN);
        set_led(51, led_min, led_max, CLR_GREEN);
        // Mouse movement: HJKL (38-41) — pink
        set_range(38, 42, led_min, led_max, CLR_PINK);
        // Layer toggle key (49) — white
        set_led(49, led_min, led_max, CLR_WHITE);
        break;
    }

    // Auto-mouse lockout indicator: bottom-right key (49) red on every layer
    // while the trackball is locked out, so the state is visible mid-game.
    if (!get_auto_mouse_enable()) {
        set_led(49, led_min, led_max, CLR_RED);
    }

    // Flight mode indicator: the active mode's key green on every layer.
    static const uint8_t fly_mode_led[] = {[FLY_STICK] = 16, [FLY_THROTTLE] = 17, [FLY_TILLER] = 22, [FLY_TRIM] = 23};
    if (fly_mode != FLY_MOUSE) {
        set_led(fly_mode_led[fly_mode], led_min, led_max, CLR_GREEN);
    }

    // Game picker: every key dark except the choices. Game numbers white, 0 teal.
    // Number keys 1-5 are LEDs 1-5, 6-9 are LEDs 26-29 and 0 is LED 30.
    if (game_picking) {
        set_all(led_min, led_max, CLR_OFF);
        for (uint8_t n = 1; n <= ARRAY_SIZE(game_layers); n++) {
            set_led(n <= 5 ? n : n + 20, led_min, led_max, CLR_WHITE);
        }
        set_led(30, led_min, led_max, CLR_TEAL);
    }

    // Reactive flash: white flash on recently pressed keys, fading out
    for (uint8_t j = 0; j < g_last_hit_tracker.count; j++) {
        uint8_t idx = g_last_hit_tracker.index[j];
        if (idx < led_min || idx >= led_max) continue;

        uint16_t tick = g_last_hit_tracker.tick[j];
        // tick increments at ~1 per ms; use directly as elapsed time
        if (tick < REACTIVE_FADE_MS) {
            uint8_t b = 255 - (uint8_t)((uint32_t)255 * tick / REACTIVE_FADE_MS);
            rgb_matrix_set_color(idx, b, b, b);
        }
    }

    return false;
}

// ---------------------------------------------------------------------------
// Status LEDs — mode indicators
// ---------------------------------------------------------------------------

layer_state_t layer_state_set_user(layer_state_t state) {
    // Clear scroll mode whenever the mouse layer deactivates, so the
    // trackball x/y reports are non-zero and auto-mouse can re-engage.
    if (!layer_state_cmp(state, _UTIL)) {
        set_scrolling = false;
    }
    // LED 4: mouse layer active
    STATUS_LED_4(layer_state_cmp(state, _UTIL));
    return state;
}

void housekeeping_task_user(void) {
    if (game_picking && timer_elapsed(game_pick_timer) > GAME_PICK_TIMEOUT) {
        game_picking = false;
    }
    // These change outside of layer_state_set, so poll them
    STATUS_LED_1(set_scrolling);
    STATUS_LED_2(is_caps_word_on());
    STATUS_LED_3(leader_sequence_active());
}

void keyboard_post_init_user(void) {
    // Publish idle throttle at power-up, even if the trackball is missing.
    joystick_set_axis(AX_THROTTLE, fly_axes[AX_THROTTLE]);
}

void pointing_device_init_user(void) {
    set_auto_mouse_enable(true);
}

void leader_end_user(void) {
    if (leader_sequence_two_keys(KC_G, KC_P)) {
        SEND_STRING("git push\n");
    } else if (leader_sequence_two_keys(KC_G, KC_S)) {
        SEND_STRING("git status\n");
    } else if (leader_sequence_two_keys(KC_G, KC_L)) {
        SEND_STRING("git log --oneline\n");
    }
}
