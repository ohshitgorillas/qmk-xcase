/* Simple xcase implementation
* Replaces spaces with delimiters for snake_case, kebab-case, camelCase
*/

#include "xcase.h"
#include "xcase_keys.h"

// housekeeping_task needs community modules API 1.0.0
ASSERT_COMMUNITY_MODULES_MIN_API_VERSION(1, 0, 0);

// config.h options

// how many keycodes add_xcase_exclusion_keycode() can hold
#ifndef XCASE_MAX_EXCLUSION_KEYCODES
#    define XCASE_MAX_EXCLUSION_KEYCODES 16
#endif

// turn xcase off after this many milliseconds without a keypress; 0 = never
#ifndef XCASE_IDLE_TIMEOUT
#    define XCASE_IDLE_TIMEOUT 0
#endif


// private variables
static bool xcase_active = false;
static uint16_t xcase_delimiter = KC_UNDS;
static bool last_was_space = false;  // the last key was a space xcase turned into a delimiter

static uint16_t exclusion_keycodes[XCASE_MAX_EXCLUSION_KEYCODES];
static uint8_t exclusion_keycode_count = 0;

#if XCASE_IDLE_TIMEOUT > 0
static uint32_t idle_timer = 0;
#endif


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


/**
 * @brief Restart the idle timer, if there is one.
 */
static void xcase_reset_idle_timer(void) {
#if XCASE_IDLE_TIMEOUT > 0
    idle_timer = timer_read32();
#endif
}


/**
 * @brief Check if xcase is typing camelCase (a shifted letter, not a delimiter).
 */
static bool is_camel_case(void) {
    return xcase_delimiter == KC_LSFT;
}


/**
 * @brief Drop the one-shot shift a space left waiting for the next letter.
 */
static void drop_pending_camel_shift(void) {
#ifndef NO_ACTION_ONESHOT
    del_oneshot_mods(MOD_BIT(KC_LSFT));
#endif
}


/**
 * @brief Type the delimiter in place of a space.
 */
static void send_delimiter(void) {
    if (is_camel_case()) {
#ifndef NO_ACTION_ONESHOT
        add_oneshot_mods(MOD_BIT(KC_LSFT));  // shift the next letter
#endif
    } else {
        tap_code16(xcase_delimiter);
    }
}


/**
 * @brief Take back what send_delimiter() did.
 */
static void undo_delimiter(void) {
    if (is_camel_case()) {
        drop_pending_camel_shift();
    } else if (xcase_delimiter == KC_CAPS) {
        tap_code(KC_CAPS);  // toggle Caps Lock back
    } else {
        tap_code(KC_BSPC);  // remove the delimiter
    }
}


// public functions

/**
 * @brief Called when xcase turns on or off. Override it in your keymap.
 * @param active True if xcase just turned on, false if it just turned off.
 */
__attribute__((weak)) void xcase_set_user(bool active) {}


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

    // digits pass, the symbols on them (!@#$...) do not
    if (keycode >= KC_1 && keycode <= KC_0) {
        return !(xcase_active_mods() & MOD_MASK_SHIFT);
    }

    // everything else is decided by the hardcoded list
    return xcase_key_continues(keycode);
}


/**
 * @brief Add a keycode to the exclusion list.
 * @param keycode The keycode to add.
 */
void add_xcase_exclusion_keycode(uint16_t keycode) {
    if (exclusion_keycode_count >= XCASE_MAX_EXCLUSION_KEYCODES) {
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
    // QK_RALT = Right Option (Mac), AltGr (Windows/Linux)
    // QK_LSFT, QK_RSFT = Shift
    // A keycode holds left mods or right mods, never both, so Shift with
    // Right Alt is stored as QK_RSFT | QK_RALT (QK_LSFT | QK_RALT is the same value)
    bool is_visual_mod = (mods == QK_LSFT) ||
                         (mods == QK_RSFT) ||
                         (mods == QK_LALT) ||
                         (mods == QK_RALT) ||
                         (mods == (QK_LSFT | QK_LALT)) || // Shift+Opt
                         (mods == (QK_RSFT | QK_RALT));   // Shift+AltGr, Shift+Right Opt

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
    if ((basic == KC_LSFT || basic == KC_RSFT) && mods) {
        return;  // a modified shift is not camelCase, and not a character
    }
    if (xcase_key_is_bad_delimiter(basic)) {
        return;  // do not pass go, do not collect $200
    }

    // use the provided delimiter directly
    xcase_delimiter = delimiter;
    last_was_space = false;
    xcase_reset_idle_timer();
    if (!xcase_active) {
        xcase_active = true;
        xcase_set_user(true);
    }
}


/**
 * @brief Disable xcase.
 */
void disable_xcase(void) {
    last_was_space = false;
    if (xcase_active) {
        xcase_active = false;
        xcase_set_user(false);
    }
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

    // any keypress counts as activity
    xcase_reset_idle_timer();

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
            last_was_space = false;
            return true;
        }

        // a double space ends xcase: take back the first one, let the second through
        if (last_was_space) {
            undo_delimiter();
            disable_xcase();
            return true;
        }

        send_delimiter();
        last_was_space = true;
        return false; // do not send space
    }

    // check if this key should continue xcase mode
    if (!is_xcase_exclusion_keycode(base_keycode)) {
        disable_xcase();
    } else {
        last_was_space = false;
    }
    return true;
}


/**
 * @brief Turn xcase off once XCASE_IDLE_TIMEOUT has passed without a keypress.
 */
void housekeeping_task_xcase(void) {
#if XCASE_IDLE_TIMEOUT > 0
    if (xcase_active && timer_elapsed32(idle_timer) >= XCASE_IDLE_TIMEOUT) {
        if (is_camel_case() && last_was_space) {
            drop_pending_camel_shift();
        }
        disable_xcase();
    }
#endif
}
