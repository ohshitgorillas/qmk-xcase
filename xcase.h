#pragma once

#include "quantum.h"

/**
 * @brief Enable xcase with a given delimiter.
 * @param delimiter The keycode to use as a delimiter.
 */
void enable_xcase_with(uint16_t delimiter);

/**
 * @brief Disable xcase.
 */
void disable_xcase(void);

/**
 * @brief Check if xcase is active.
 * @return True if xcase is active, false otherwise.
 */
bool is_xcase_active(void);

/**
 * @brief Called when xcase turns on or off.
 * Weak: define it in your keymap to drive an LED, a layer color, a sound...
 * @param active True if xcase just turned on, false if it just turned off.
 */
void xcase_set_user(bool active);

/**
 * @brief Add a keycode to the exclusion list
 * (keys that will not trigger the end of xcase).
 * @param keycode The keycode to add.
 */
void add_xcase_exclusion_keycode(uint16_t keycode);

/**
 * @brief Remove a keycode from the exclusion list
 * (keys that will not trigger the end of xcase).
 * @param keycode The keycode to remove.
 */
void remove_xcase_exclusion_keycode(uint16_t keycode);

/**
 * @brief Check if a keycode keeps xcase running
 * (keys that will not trigger the end of xcase).
 * Checks the user's exclusion list, the active delimiter, unshifted digits
 * and the built-in list in xcase_keys.h.
 * @param keycode The keycode to check.
 * @return True if the keycode is an exclusion, false otherwise.
 */
bool is_xcase_exclusion_keycode(uint16_t keycode);

/**
 * @brief Process a keypress with xcase.
 * @param keycode The keycode of the keypress.
 * @param record The keyrecord to process.
 * @return True if the keypress is returned to the caller, false otherwise.
 */
bool process_record_xcase(uint16_t keycode, keyrecord_t *record);
