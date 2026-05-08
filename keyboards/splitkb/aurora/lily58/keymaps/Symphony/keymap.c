/*
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include QMK_KEYBOARD_H
#include "helpers.h"
#include "effects/fire_effect.h"
#include "raw_hid.h"

#ifdef OS_DETECTION_ENABLE
  #include "os_detection.h"
#endif

// ─── Lilly Peak overlay integration ──────────────────────────────────────────
// Push the active layer to the Lilly Peak desktop overlay over Raw HID.
// Protocol:
//   KB → Host: 0x01 <layer>   "layer is now <layer>"
//   Host → KB: 0x02            "request current layer state"
#define LP_MSG_LAYER_CHANGE  0x01
#define LP_MSG_REQUEST_LAYER 0x02
#define LP_HID_BUF_SIZE      32

static void lp_send_layer(uint8_t layer) {
    uint8_t buf[LP_HID_BUF_SIZE] = {0};
    buf[0] = LP_MSG_LAYER_CHANGE;
    buf[1] = layer;
    raw_hid_send(buf, LP_HID_BUF_SIZE);
}

layer_state_t layer_state_set_user(layer_state_t state) {
    lp_send_layer(get_highest_layer(state));
    return state;
}

void raw_hid_receive(uint8_t *data, uint8_t length) {
    if (length < 1) return;
    if (data[0] == LP_MSG_REQUEST_LAYER) {
        lp_send_layer(get_highest_layer(layer_state));
    }
}
// ─────────────────────────────────────────────────────────────────────────────

enum layers {
    _DEFAULT,
    _NAV,
    _FN,
    _GAME,
    _NUM,
    _SYM,
    _LNAV,
    _LAYERS
};

enum keycodes {
    KC_ARROW_FUNC = QK_USER,
    KC_QUOTE_FUNC
};

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [_DEFAULT] = LAYOUT(
        QK_GESC,  KC_1,    KC_2,    KC_3,    KC_4,    KC_5,                      KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS,
        KC_TAB,  KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,                      KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_LBRC,
        KC_LSFT, KC_A,    KC_S,    KC_D,    KC_F,    KC_G,                      KC_H,    KC_J,    KC_K,    KC_L,    KC_SCLN, KC_QUOT,
        KC_LCTL, KC_Z,    KC_X,    KC_C,    KC_V,    KC_B,    MO(_NAV),  TG(_GAME), KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLASH, KC_RCTL,
                                   TO(_LNAV), MO(_NUM), MO(_SYM), KC_ENT,        KC_SPACE, KC_BSPC, KC_RALT, KC_RGUI
    ),

    [_FN] = LAYOUT(
        RM_TOGG, RM_NEXT, RM_HUEU, RM_SATU, RM_VALU, RM_SPDU,                       KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,
        KC_NO,   RM_HUED, RM_SATD, RM_VALD, KC_NO,   RM_SPDD,                       KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,
        KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,                         KC_MPRV, KC_MPLY, KC_MNXT, KC_MUTE, KC_PSCR, KC_NO,
        KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   MO(_NAV),    TG(_GAME),   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,
                                    TO(_DEFAULT), KC_NO,   EE_CLR,  QK_BOOT,         KC_NO,   KC_NO,   KC_NO,   KC_NO
    ),

    [_NAV] = LAYOUT(
        KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,                         KC_PGUP, KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_DEL,
        KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,                         KC_HOME, KC_UP,   KC_END,  KC_NO,   KC_NO,   KC_NO,
        KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,                         KC_LEFT, KC_DOWN, KC_RGHT, KC_NO,   KC_NO,   KC_NO,
        KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,    TG(_GAME),   KC_PGDN, KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,
                                    TO(_DEFAULT), KC_NO,   MO(_NUM), KC_NO,           KC_NO,   KC_NO,   KC_NO,   KC_NO
    ),

    [_GAME] = LAYOUT(
        QK_GESC,  KC_1,    KC_2,    KC_3,    KC_4,    KC_5,                      KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS,
        KC_TAB,  KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,                      KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_LBRC,
        KC_LSFT, KC_A,    KC_S,    KC_D,    KC_F,    KC_G,                      KC_H,    KC_J,    KC_K,    KC_L,    KC_SCLN, KC_QUOT,
        KC_LCTL, KC_Z,    KC_X,    KC_C,    KC_V,    KC_B,    MO(_NAV),  TG(_GAME), KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLASH, KC_RCTL,
                                   TO(_LNAV), MO(_NUM), MO(_SYM), KC_SPACE,      KC_ENT, KC_BSPC, KC_RALT, KC_LALT
    ),

    [_NUM] = LAYOUT(
        KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,                         KC_BSPC,    KC_EQUAL,   KC_SLASH,   KC_KP_ASTERISK,   KC_NO,   KC_NO,
        KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,                         KC_7,       KC_8,       KC_9,       KC_KP_MINUS,    KC_NO,   KC_NO,
        KC_LSFT,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,                         KC_4,       KC_5,       KC_6,       KC_KP_PLUS,     KC_NO,   KC_NO,
        KC_LCTL,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,  MO(_NAV),    TG(_GAME),   KC_1,   KC_2,   KC_3,   KC_KP_ENTER,   KC_NO,   KC_NO,
                                    TO(_DEFAULT), KC_NO,   KC_NO,   KC_ENT,          KC_SPACE,   KC_0,   KC_KP_DOT,   KC_NO
    ),

    [_SYM] = LAYOUT(
        KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,                                 KC_ARROW_FUNC,              S(KC_9),                S(KC_0),                KC_SLASH,   KC_NO,   KC_NO,
        KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,                                 KC_QUOTE_FUNC,              S(KC_COMMA),  S(KC_DOT), KC_BACKSLASH,   KC_8,   KC_NO,
       KC_LSFT,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,                                 KC_GRAVE,                    KC_LEFT_BRACKET,        KC_RIGHT_BRACKET,       KC_MINUS,   KC_NO, KC_NO,
        KC_LCTL,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   KC_NO,   MO(_NAV),        TG(_GAME),  KC_SEMICOLON,               KC_COMMA,               KC_DOT,                 KC_EQUAL,   KC_NO,   KC_NO,
                                    TO(_DEFAULT), KC_NO,   MO(_NUM),   KC_NO,              KC_SPACE,  KC_BSPC,   KC_RALT,   KC_NO
    ),

    [_LNAV] = LAYOUT(
        KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,                     KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS, TO(_FN), TO(_GAME), TO(_NAV), TO(_NUM), TO(_SYM),               KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,                     KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, TG(_GAME), KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,
                                   TO(_DEFAULT), KC_TRNS, KC_TRNS, KC_TRNS,       KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS
    )

};

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
  bool is_keypress = is_key_press(keycode, record);

  switch (keycode) {
    case KC_ARROW_FUNC:
        if (!is_keypress) {
            return false;
        };

        tap_code(KC_EQUAL);
        tap_code16(S(KC_DOT));

        return false;
    case KC_QUOTE_FUNC:
        if (!is_keypress) {
                return false;
        };

        if (is_shift_pressed()) {
            tap_code16(S(KC_QUOTE));
        } else if (is_alt_pressed()) {
            tap_code(KC_GRAVE);
        } else {
            tap_code(KC_QUOTE);
        };
        return false;
    default:
      return true;
  }
}

#ifdef RGB_MATRIX_ENABLE

void matrix_init_user(void) {
}

bool rgb_matrix_indicators_user(void) {
    rgb_matrix_enable();

    // LED indices are local per-half: 0-4 = indicator strip, 5-10 = row 0,
    // 11-16 = row 1, 17-22 = row 2, 23-28 = row 3, 29 = LI/RI, 30-33 = thumbs.
    bool master = is_keyboard_master();
    switch(get_highest_layer(layer_state)) {
        case _GAME:
            rgb_matrix_set_color_all(128, 17, 0);
            fire_effect_update();
            if (master) {
                // WASD + Space in warm yellow — forge sparks against Mordor base
                rgb_matrix_set_color(13, 250, 192, 0); // W (L1,2)
                rgb_matrix_set_color(18, 250, 192, 0); // A (L2,1)
                rgb_matrix_set_color(19, 250, 192, 0); // S (L2,2)
                rgb_matrix_set_color(20, 250, 192, 0); // D (L2,3)
                rgb_matrix_set_color(33, 250, 192, 0); // Space (LT,3)
            }
            break;
        case _NAV:
            rgb_matrix_set_color_all(0, 0, 0);
            if (master) {
                rgb_matrix_set_color(29, 255, 223, 0); // LI   = MO(_NAV)
                rgb_matrix_set_color(30, 255, 223, 0); // LT,0 = TO(_DEFAULT)
                rgb_matrix_set_color(32, 255, 223, 0); // LT,2 = MO(_NUM)
            } else {
                rgb_matrix_set_color(5,  255, 223, 0); // R0,0 = PgUp
                rgb_matrix_set_color(10, 255, 223, 0); // R0,5 = Del
                rgb_matrix_set_color(11, 255, 223, 0); // R1,0 = Home
                rgb_matrix_set_color(12, 255, 223, 0); // R1,1 = Up
                rgb_matrix_set_color(13, 255, 223, 0); // R1,2 = End
                rgb_matrix_set_color(17, 255, 223, 0); // R2,0 = Left
                rgb_matrix_set_color(18, 255, 223, 0); // R2,1 = Down
                rgb_matrix_set_color(19, 255, 223, 0); // R2,2 = Right
                rgb_matrix_set_color(23, 255, 223, 0); // R3,0 = PgDn
                rgb_matrix_set_color(29, 255, 223, 0); // RI   = TG(_GAME)
            }
            break;
        case _FN:
            rgb_matrix_set_color_all(0, 0, 0);
            if (master) {
                rgb_matrix_set_color(5,  200, 200, 200); // L0,0 = RM_TOGG
                rgb_matrix_set_color(6,  200, 200, 200); // L0,1 = RM_NEXT
                rgb_matrix_set_color(7,  200, 200, 200); // L0,2 = RM_HUEU
                rgb_matrix_set_color(8,  200, 200, 200); // L0,3 = RM_SATU
                rgb_matrix_set_color(9,  200, 200, 200); // L0,4 = RM_VALU
                rgb_matrix_set_color(10, 200, 200, 200); // L0,5 = RM_SPDU
                rgb_matrix_set_color(12, 200, 200, 200); // L1,1 = RM_HUED
                rgb_matrix_set_color(13, 200, 200, 200); // L1,2 = RM_SATD
                rgb_matrix_set_color(14, 200, 200, 200); // L1,3 = RM_VALD
                rgb_matrix_set_color(16, 200, 200, 200); // L1,5 = RM_SPDD
                rgb_matrix_set_color(29, 200, 200, 200); // LI   = MO(_NAV)
                rgb_matrix_set_color(30, 200, 200, 200); // LT,0 = TO(_DEFAULT)
                rgb_matrix_set_color(32, 200, 200, 200); // LT,2 = EE_CLR
                rgb_matrix_set_color(33, 200, 200, 200); // LT,3 = QK_BOOT
            } else {
                rgb_matrix_set_color(5,  200, 200, 200); // R0,0 = F1
                rgb_matrix_set_color(6,  200, 200, 200); // R0,1 = F2
                rgb_matrix_set_color(7,  200, 200, 200); // R0,2 = F3
                rgb_matrix_set_color(8,  200, 200, 200); // R0,3 = F4
                rgb_matrix_set_color(9,  200, 200, 200); // R0,4 = F5
                rgb_matrix_set_color(10, 200, 200, 200); // R0,5 = F6
                rgb_matrix_set_color(11, 200, 200, 200); // R1,0 = F7
                rgb_matrix_set_color(12, 200, 200, 200); // R1,1 = F8
                rgb_matrix_set_color(13, 200, 200, 200); // R1,2 = F9
                rgb_matrix_set_color(14, 200, 200, 200); // R1,3 = F10
                rgb_matrix_set_color(15, 200, 200, 200); // R1,4 = F11
                rgb_matrix_set_color(16, 200, 200, 200); // R1,5 = F12
                rgb_matrix_set_color(17, 200, 200, 200); // R2,0 = Prev
                rgb_matrix_set_color(18, 200, 200, 200); // R2,1 = Play
                rgb_matrix_set_color(19, 200, 200, 200); // R2,2 = Next
                rgb_matrix_set_color(20, 200, 200, 200); // R2,3 = Mute
                rgb_matrix_set_color(21, 200, 200, 200); // R2,4 = PScr
                rgb_matrix_set_color(29, 200, 200, 200); // RI   = TG(_GAME)
            }
            break;
        case _NUM:
            rgb_matrix_set_color_all(0, 0, 0);
            if (master) {
                rgb_matrix_set_color(17, 255, 223, 0); // L2,0 = Shift
                rgb_matrix_set_color(23, 255, 223, 0); // L3,0 = Ctrl
                rgb_matrix_set_color(29, 255, 223, 0); // LI   = MO(_NAV)
                rgb_matrix_set_color(30, 255, 223, 0); // LT,0 = TO(_DEFAULT)
                rgb_matrix_set_color(33, 255, 223, 0); // LT,3 = KC_ENT
            } else {
                rgb_matrix_set_color(5,  255, 223, 0); // R0,0 = Bsp
                rgb_matrix_set_color(6,  255, 223, 0); // R0,1 = =
                rgb_matrix_set_color(7,  255, 223, 0); // R0,2 = /
                rgb_matrix_set_color(8,  255, 223, 0); // R0,3 = *
                rgb_matrix_set_color(11, 255, 223, 0); // R1,0 = 7
                rgb_matrix_set_color(12, 255, 223, 0); // R1,1 = 8
                rgb_matrix_set_color(13, 255, 223, 0); // R1,2 = 9
                rgb_matrix_set_color(14, 255, 223, 0); // R1,3 = -
                rgb_matrix_set_color(17, 255, 223, 0); // R2,0 = 4
                rgb_matrix_set_color(18, 255, 223, 0); // R2,1 = 5
                rgb_matrix_set_color(19, 255, 223, 0); // R2,2 = 6
                rgb_matrix_set_color(20, 255, 223, 0); // R2,3 = +
                rgb_matrix_set_color(23, 255, 223, 0); // R3,0 = 1
                rgb_matrix_set_color(24, 255, 223, 0); // R3,1 = 2
                rgb_matrix_set_color(25, 255, 223, 0); // R3,2 = 3
                rgb_matrix_set_color(26, 255, 223, 0); // R3,3 = Enter
                rgb_matrix_set_color(29, 255, 223, 0); // RI   = TG(_GAME)
                rgb_matrix_set_color(30, 255, 223, 0); // RT,0 = Space
                rgb_matrix_set_color(31, 255, 223, 0); // RT,1 = 0
                rgb_matrix_set_color(32, 255, 223, 0); // RT,2 = .
            }
            break;
        case _SYM:
            rgb_matrix_set_color_all(0, 0, 0);
            if (master) {
                rgb_matrix_set_color(17, 255, 223, 0); // L2,0 = Shift
                rgb_matrix_set_color(23, 255, 223, 0); // L3,0 = Ctrl
                rgb_matrix_set_color(29, 255, 223, 0); // LI   = MO(_NAV)
                rgb_matrix_set_color(30, 255, 223, 0); // LT,0 = TO(_DEFAULT)
                rgb_matrix_set_color(32, 255, 223, 0); // LT,2 = MO(_NUM)
            } else {
                rgb_matrix_set_color(5,  255, 223, 0); // R0,0 = =>
                rgb_matrix_set_color(6,  255, 223, 0); // R0,1 = (
                rgb_matrix_set_color(7,  255, 223, 0); // R0,2 = )
                rgb_matrix_set_color(8,  255, 223, 0); // R0,3 = /
                rgb_matrix_set_color(11, 255, 223, 0); // R1,0 = quote
                rgb_matrix_set_color(12, 255, 223, 0); // R1,1 = <
                rgb_matrix_set_color(13, 255, 223, 0); // R1,2 = >
                rgb_matrix_set_color(14, 255, 223, 0); // R1,3 = backslash
                rgb_matrix_set_color(15, 255, 223, 0); // R1,4 = 8
                rgb_matrix_set_color(17, 255, 223, 0); // R2,0 = `
                rgb_matrix_set_color(18, 255, 223, 0); // R2,1 = [
                rgb_matrix_set_color(19, 255, 223, 0); // R2,2 = ]
                rgb_matrix_set_color(20, 255, 223, 0); // R2,3 = -
                rgb_matrix_set_color(23, 255, 223, 0); // R3,0 = ;
                rgb_matrix_set_color(24, 255, 223, 0); // R3,1 = ,
                rgb_matrix_set_color(25, 255, 223, 0); // R3,2 = .
                rgb_matrix_set_color(26, 255, 223, 0); // R3,3 = =
                rgb_matrix_set_color(29, 255, 223, 0); // RI   = TG(_GAME)
                rgb_matrix_set_color(30, 255, 223, 0); // RT,0 = Space
                rgb_matrix_set_color(31, 255, 223, 0); // RT,1 = Bsp
                rgb_matrix_set_color(32, 255, 223, 0); // RT,2 = RAlt
            }
            break;
        case _LNAV:
            rgb_matrix_set_color_all(0, 100, 200);
            if (master) {
                // Q-row layer destinations in bright white
                rgb_matrix_set_color(12, 255, 255, 255); // L1,1 Q = TO(_FN)
                rgb_matrix_set_color(13, 255, 255, 255); // L1,2 W = TO(_GAME)
                rgb_matrix_set_color(14, 255, 255, 255); // L1,3 E = TO(_NAV)
                rgb_matrix_set_color(15, 255, 255, 255); // L1,4 R = TO(_NUM)
                rgb_matrix_set_color(16, 255, 255, 255); // L1,5 T = TO(_SYM)
                rgb_matrix_set_color(30, 255, 255, 255); // LT,0 = TO(_DEFAULT)
            }
            break;
        default:
            rgb_matrix_set_color_all(128, 17, 0);
            for (uint8_t i = 0; i < 4; i++) {
                rgb_matrix_set_color(i, 255, 223, 0);
            }
            break;
    }

    return true;
}

#endif

#ifdef ENCODER_ENABLE
bool encoder_update_user(uint8_t index, bool clockwise) {
        switch (get_highest_layer(layer_state)) {
            case _DEFAULT:
                // Control volume on the default layer
                if (clockwise) {
                    tap_code(KC_VOLU);
                } else {
                    tap_code(KC_VOLD);
                }
                break;
            case _GAME:
                // Control volume in game mode
                if (clockwise) {
                    tap_code(KC_VOLU);
                } else {
                    tap_code(KC_VOLD);
                }
                break;
            case _NAV:
                // Cycle through desktops on the NAV layer
                if (clockwise) {
                    tap_code16(G(KC_TAB)); // Switch to next desktop
                } else {
                    tap_code16(S(G(KC_TAB))); // Switch to previous desktop
                }
                break;
            case _FN:
                // Add and switch to a new desktop
                if (clockwise) {
                    tap_code16(G(KC_D)); // Windows: Create a new virtual desktop
                } else {
                    tap_code16(G(S(KC_D))); // macOS/Windows: Close current desktop
                }
                break;
        }
    return true;
}
#endif



#ifdef OLED_ENABLE
oled_rotation_t oled_init_user(oled_rotation_t rotation) {
    return OLED_ROTATION_180;
};

bool oled_task_user(void) {

    if (is_keyboard_master()) {
        oled_write_P(PSTR("Layer: "), false);
    switch (get_highest_layer(layer_state)) {
            case _DEFAULT:
                oled_write_P(PSTR("Default\n"), false);
                break;
            case _FN:
                oled_write_P(PSTR("FN\n"), false);
                break ;
            case _NAV:
                oled_write_P(PSTR("NAV\n"), false);
                break;
            case _GAME:
                oled_write_P(PSTR("GAME\n"), false);
                break;
            case _NUM:
                oled_write_P(PSTR("NUM\n"), false);
                break;
            case _SYM:
                oled_write_P(PSTR("SYM\n"), false);
                break;
            case _LNAV:
                oled_write_P(PSTR("MENU\n"), false);
                break;
            default:
                // Or use the write_ln shortcut over adding '\n' to the end of your string
                oled_write_ln_P(PSTR("Undefined"), false);
        }
    } else {

    #ifdef OS_DETECTION_ENABLE
        switch (detected_host_os()) {
            case OS_UNSURE:
                oled_write_P(PSTR("OS_UNSURE"), false);
                break;
            case OS_LINUX:
                oled_write_P(PSTR("OS_LINUX"), false);
                break;
            case OS_WINDOWS:
                oled_write_P(PSTR("OS_WINDOWS"), false);
                break;
            case OS_MACOS:
                oled_write_P(PSTR("OS_MACOS"), false);
                break;
            case OS_IOS:
                oled_write_P(PSTR("OS_IOS"), false);
                break;
            default:
                oled_write_P(PSTR("Unknown"), false);
            }
    #endif
    }

    // Host Keyboard LED Status
    led_t led_state = host_keyboard_led_state();
    oled_write_P(led_state.num_lock ? PSTR("NUM ") : PSTR("    "), false);
    oled_write_P(led_state.caps_lock ? PSTR("CAP ") : PSTR("    "), false);
    oled_write_P(led_state.scroll_lock ? PSTR("SCR ") : PSTR("    "), false);

    return false;
}
#endif
