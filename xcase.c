/* Simple xcase implementation
* Replaces spaces with delimiters for snake_case, kebab-case, camelCase
*/

#include "xcase.h"


// private variables
static bool xcase_active = false;
static uint16_t xcase_delimiter = KC_UNDS;
static uint16_t last_keycode = KC_NO;

#define MAX_EXCLUSION_KEYCODES 16
static uint16_t exclusion_keycodes[MAX_EXCLUSION_KEYCODES];
static uint8_t exclusion_keycode_count = 0;


// private functions

/**
 * @brief Check if a keycode is on the user's exclusion list.
 * @param keycode The keycode to check.
 * @return True if the user added the keycode, false otherwise.
 */
static bool is_user_exclusion_keycode(uint16_t keycode) {
    for (uint8_t i = 0; i < exclusion_keycode_count; i++) {
        if (exclusion_keycodes[i] == keycode) {
            return true;
        }
    }
    return false;
}


/**
 * @brief Get every modifier that would apply to the next keypress.
 * @return Real, weak and (where available) one-shot mods, as mod bits.
 */
static uint8_t xcase_active_mods(void) {
    uint8_t mods = get_mods() | get_weak_mods();
#ifndef NO_ACTION_ONESHOT
    mods |= get_oneshot_mods();
#endif
    return mods;
}


// public functions

/**
 * @brief Check if xcase is active.
 * @return True if xcase is active, false otherwise.
 */
bool is_xcase_active(void) {
    return xcase_active;
}


/**
 * @brief Check if a keycode is an exclusion.
 * Exclusions are keycodes that will not trigger the end of xcase.
 * @param keycode The keycode to check.
 * @return True if the keycode is an exclusion, false otherwise.
 */
bool is_xcase_exclusion_keycode(uint16_t keycode) {
    // pass keycodes on the user's exclusion list
    if (is_user_exclusion_keycode(keycode)) {
        return true;
    }

    // pass the active delimiter, typed by hand: either the exact keycode,
    // or its base key (e.g. Shift held + KC_SLSH when the delimiter is KC_QUES)
    if (xcase_active &&
        (keycode == xcase_delimiter ||
         keycode == QK_MODS_GET_BASIC_KEYCODE(xcase_delimiter))
    ) {
        return true;
    }

    // pass layering keys and one-shot mods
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
        // alphanumeric keys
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
        case KC_LEFT_SHIFT:
        case KC_RIGHT_SHIFT:
        case KC_LEFT_CTRL:
        case KC_RIGHT_CTRL:
        case KC_LEFT_GUI:
        case KC_RIGHT_GUI:
        case KC_RIGHT_ALT:
        case KC_LEFT_ALT:
        case KC_CAPS:
            return true;
        case KC_1 ... KC_0:
            if (xcase_active_mods() & MOD_MASK_SHIFT) {
                // do not pass symbols like !@#$ through
                return false;
            } else {
                // do pass unshifted numbers through
                return true;
            }
        default:
            return false;
    }
}


/**
 * @brief Add a keycode to the exclusion list.
 * @param keycode The keycode to add.
 */
void add_xcase_exclusion_keycode(uint16_t keycode) {
    if (exclusion_keycode_count >= MAX_EXCLUSION_KEYCODES) {
        return;  // List is full
    }
    if (is_user_exclusion_keycode(keycode)) {
        return;  // Already in list
    }
    exclusion_keycodes[exclusion_keycode_count++] = keycode;
}


/**
 * @brief Remove a keycode from the exclusion list.
 * @param keycode The keycode to remove.
 */
void remove_xcase_exclusion_keycode(uint16_t keycode) {
    for (uint8_t i = 0; i < exclusion_keycode_count; i++) {
        if (exclusion_keycodes[i] == keycode) {
            // Shift remaining elements down
            for (uint8_t j = i; j < exclusion_keycode_count - 1; j++) {
                exclusion_keycodes[j] = exclusion_keycodes[j + 1];
            }
            exclusion_keycode_count--;
            return;
        }
    }
}


/**
 * @brief Enable xcase with a given delimiter.
 * @param delimiter The keycode to use as a delimiter.
 */
void enable_xcase_with(uint16_t delimiter) {
    // 1. camelCase
    // Any plain or one-shot shift means "shift the next letter".
    // Simplify them all to KC_LSFT.
    switch (delimiter) {
        case KC_LSFT:
        case KC_RSFT:
        case OS_LSFT:
        case OS_RSFT:
#ifdef NO_ACTION_ONESHOT
            return;  // camelCase needs one-shot mods
#else
            delimiter = KC_LSFT;
            break;
#endif
    }

    // 2. Analyze Modifiers
    // Extract the high bits (modifiers) from the keycode
    uint16_t mods = delimiter & ~0xFF;

    // Check if the modifiers are "Visual" (Shift, Option, or Shift+Option)
    // QK_LALT = Left Option (Mac)
    // QK_RALT = Right Option (Mac)
    // QK_LSFT = Shift
    bool is_visual_mod = (mods == QK_LSFT) ||
                         (mods == QK_LALT) ||
                         (mods == QK_RALT) ||           // also AltGr
                         (mods == (QK_LSFT | QK_LALT)); // Shift+Opt

    // 3. Rejection Logic: Stage 1
    // If it's NOT a basic key AND it doesn't have valid visual modifiers, reject it.
    if (!IS_QK_BASIC(delimiter) && !is_visual_mod) {
        return;
    }

    // 4. Rejection Logic: Stage 2
    // Reject by base key, so a modifier on top (e.g. S(KC_SPC)) changes nothing.
    // The one exception: a modified international or language key is a
    // character on some layouts (S(KC_INT1) is underscore on JIS), so it stays.
    uint8_t basic = QK_MODS_GET_BASIC_KEYCODE(delimiter);
    if (mods && basic >= KC_INTERNATIONAL_1 && basic <= KC_LANGUAGE_9) {
        basic = KC_A;  // accepted like any character key
    }
    switch (basic) {
        case KC_LSFT:
        case KC_RSFT:
            if (mods) {
                return;  // a modified shift is not camelCase, and not a character
            }
            break;

        // unacceptable delimiters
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
        case KC_LCMD:
        case KC_RCMD:
        case KC_SPACE:  // ...seriously?
            return;  // do not pass go, do not collect $200
    }

    // use the provided delimiter directly
    xcase_delimiter = delimiter;
    last_keycode = KC_NO;
    xcase_active = true;
}


/**
 * @brief Disable xcase.
 */
void disable_xcase(void) {
    xcase_active = false;
    last_keycode = KC_NO;
}


/**
 * @brief Process a keypress with xcase.
 * @param keycode The keycode of the keypress.
 * @param record The keyrecord to process.
 * @return True if the keypress is returned to the caller, false otherwise.
 */
bool process_record_xcase(uint16_t keycode, keyrecord_t *record) {
    // Handle activation/deactivation keycodes first
    if (record->event.pressed) {
        switch (keycode) {
            case XCASE_SNAKE:
                enable_xcase_with(KC_UNDS);
                return false; // Keycode handled
            case XCASE_KEBAB:
                enable_xcase_with(KC_MINS);
                return false; // Keycode handled
            case XCASE_CAMEL:
                enable_xcase_with(KC_LSFT);
                return false; // Keycode handled
            case XCASE_OFF:
                disable_xcase();
                return false; // Keycode handled
        }
    }

    // If not active, pass all keys through; only process on key down
    if (!xcase_active || !record->event.pressed) {
        return true;
    }

    // Strip mod-tap and layer-tap to get base keycode
    uint16_t base_keycode = keycode;
    if (IS_QK_MOD_TAP(keycode) || IS_QK_LAYER_TAP(keycode)) {
#ifndef NO_ACTION_TAPPING
        if (record->tap.count == 0) {
            // held: this is a modifier or a layer key right now, not its tap key
            return true;
        }
#endif
        base_keycode = IS_QK_MOD_TAP(keycode) ? QK_MOD_TAP_GET_TAP_KEYCODE(keycode)
                                              : QK_LAYER_TAP_GET_TAP_KEYCODE(keycode);
    }

    if (base_keycode == KC_SPC) {
        // Ctrl/Alt/GUI + Space is a hotkey (Spotlight, input source, ...), not a word break
        if (xcase_active_mods() & ~MOD_MASK_SHIFT) {
            last_keycode = KC_NO;
            return true;
        }

        // check for double space to exit xcase mode
        if (last_keycode == KC_SPC) {
            // undo what the first space did
            if (xcase_delimiter == KC_LSFT) {
#ifndef NO_ACTION_ONESHOT
                del_oneshot_mods(MOD_BIT(KC_LSFT));  // drop the pending shift for camelCase
#endif
            } else if (xcase_delimiter == KC_CAPS) {
                tap_code(KC_CAPS);  // toggle Caps Lock back
            } else {
                tap_code(KC_BSPC);  // remove the trailing delimiter
            }
            disable_xcase();
            return true; // Let the second space through
        }

        // replace space with delimiter
        if (xcase_delimiter == KC_LSFT) {
#ifndef NO_ACTION_ONESHOT
            add_oneshot_mods(MOD_BIT(KC_LSFT));  // add one-shot shift for camelCase
#endif
        } else {
            tap_code16(xcase_delimiter);  // send the delimiter
        }
        last_keycode = KC_SPC;
        return false; // do not send space
    }

    // check if this key should continue xcase mode
    if (!is_xcase_exclusion_keycode(base_keycode)) {
        disable_xcase();
    } else {
        last_keycode = base_keycode;
    }
    return true;
}
