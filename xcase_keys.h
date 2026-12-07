#pragma once

/* Key lists for xcase, kept out of xcase.c so the logic there stays readable.
 * Private to the module: include xcase.h from your keymap, not this file.
 */

#include "quantum.h"

/**
 * @brief Check if a keycode always keeps xcase running.
 * These are the hardcoded exclusions. Digits are not here: they depend on
 * Shift, and xcase.c handles them.
 * @param keycode The keycode to check.
 * @return True if the keycode never ends xcase, false otherwise.
 */
static inline bool xcase_key_continues(uint16_t keycode) {
    // layering keys and one-shot mods
    if (IS_QK_MOMENTARY(keycode) ||
        IS_QK_DEF_LAYER(keycode) ||
        IS_QK_TOGGLE_LAYER(keycode) ||
        IS_QK_ONE_SHOT_LAYER(keycode) ||
        IS_QK_TO(keycode) ||
        IS_QK_LAYER_MOD(keycode) ||
        IS_QK_ONE_SHOT_MOD(keycode)
    ) {
        return true;
    }

    switch (keycode) {
#ifdef TRI_LAYER_ENABLE // Ignore Tri Layer keys.
        case QK_TRI_LAYER_LOWER ... QK_TRI_LAYER_UPPER:
#endif
#ifdef LAYER_LOCK_ENABLE // Ignore Layer Lock key.
        case QK_LAYER_LOCK:
#endif
        // letters and numpad digits
        case KC_A ... KC_Z:
        case KC_P1 ... KC_P0:
        // international language keys
        case KC_INTERNATIONAL_1 ... KC_LANGUAGE_9:
        // common delimiters
        case KC_UNDERSCORE:
        case KC_MINUS:
        case KC_KP_MINUS:
        // editing keys
        case KC_BACKSPACE:
        case KC_DELETE:
        case KC_LEFT:
        case KC_RIGHT:
        case KC_UP:
        case KC_DOWN:
        // modifier keys
        case KC_LEFT_CTRL ... KC_RIGHT_GUI:
        case KC_CAPS:
            return true;
        default:
            return false;
    }
}

/**
 * @brief Check if a basic keycode can never be a delimiter.
 * @param basic The delimiter's basic keycode, modifiers stripped.
 * @return True if the key must be refused, false otherwise.
 */
static inline bool xcase_key_is_bad_delimiter(uint8_t basic) {
    switch (basic) {
        case KC_NO:
        case KC_F1 ... KC_F12:
        case KC_F13 ... KC_LPAD:
        case KC_BACKSPACE:
        case KC_DEL:
        case KC_HOME:
        case KC_END:
        case KC_PGUP:
        case KC_PGDN:
        case KC_PSCR:
        case KC_SCRL:
        case KC_PAUS:
        case KC_INS:
        case KC_NUM:
        case KC_ESC:
        case KC_LCTL:
        case KC_RCTL:
        case KC_LALT:  // a bare Alt/Opt or AltGr types nothing
        case KC_RALT:
        case KC_LCMD:
        case KC_RCMD:
        case KC_SPACE:  // ...seriously?
            return true;
        default:
            return false;
    }
}
