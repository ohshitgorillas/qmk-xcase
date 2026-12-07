# xcase: Dynamic Delimiters for QMK
xcase is a QMK feature that replaces spaces with a chosen delimiter, allowing you to automatically type in snake_case, kebab-case, camelCase, and more without interrupting your workflow.

This was inspired by the "case modes" scripts at https://github.com/andrewjrae/kyria-keymap/tree/master, which are now out of date due to reliance on a custom Caps Word implementation. xcase, on the other hand, does not rely on Caps Word (which has since become a standard QMK feature) but rather simply captures and replaces spaces.

Compatible with layer-tap and mod-tap keys.


## Adding xcase To Your Keymap
1. Add the xcase module to your QMK directory. You can do this in one of two ways:

   **Option A: Git Submodule (Recommended)**
   ```bash
   cd <qmk directory>
   git submodule add https://github.com/ohshitgorillas/qmk-xcase.git modules/ohshitgorillas/xcase
   ```

   **Option B: Manual Download**
   
   Download or clone this repository and place the module folder (containing xcase.c, xcase.h, etc.) at the following path inside your QMK firmware directory:
   ```
   <qmk directory>/modules/ohshitgorillas/xcase/
   ```

2. Add the following to your `keymap.json` file:

```json
{
    "modules": [
        "ohshitgorillas/xcase"
    ]
}
```

3. Include a way to activate xcase in your `keymap.c` file.


## How to Activate
There are two ways to activate xcase: using the built-in keycodes or by calling the function within `keymap.c` directly. The former method supports snake, kebab, and camel cases; the latter supports arbitrary delimiters.

Once active, type using the spacebar as you normally would. xcase will intercept the space and replace it with your chosen delimiter.


### Built-in Keycodes (easy)
Add the following keycodes to your layout in `keymap.c`:
- `XCASE_SNAKE` [alias `XC_SNK`]: Activates snake_case.
- `XCASE_KEBAB` [alias `XC_KBB`]: Activates kebab-case.
- `XCASE_CAMEL` [alias `XC_CML`] Activates camelCase.
- `XCASE_OFF` [alias `XC_OFF`]: Deactivates xcase mode.

### Custom triggers (advanced)
Call `enable_xcase_with(delimiter)` from `keymap.c` to activate the mode. This can be done via the Leader key (e.g., Leader, S, C for snake_case), custom macros, or other means.

Leader key example:
```c
void leader_end_user(void) {
    // Leader, S, C for snake_case
    if (leader_sequence_two_keys(KC_S, KC_C)) {
        enable_xcase_with(KC_UNDS);
    }
    // Leader, K, C for kebab-case
    else if (leader_sequence_two_keys(KC_K, KC_C)) {
        enable_xcase_with(KC_MINS);
    }
    // Leader, C, C for camelCase
    else if (leader_sequence_two_keys(KC_C, KC_C)) {
        enable_xcase_with(OS_LSFT);
    }
}
```
For camelCase, you may pass KC_LSFT, KC_RSFT, OS_LSFT, or OS_RSFT. They all resolve to a one-shot left shift. camelCase is unavailable in a build that defines `NO_ACTION_ONESHOT`.


### Dynamic Delimiters
This module may be used to program dynamic, on-the-fly delimiters such `/` to/type/obnoxiously/long/file/paths. Youacanausealettersaasadelimitersatoo, orEVENcapsLOCKtoTYPElikeTHIS.

In the example below for Windows, users may enter Leader, `X`, `C`, followed by any valid keypress to use it as a delimiter:
```c
extern uint16_t leader_sequence[];
extern uint8_t  leader_sequence_size;

// The Leader key also records layer keys (e.g. Fn for a delimiter on the Fn layer)
// Remove them so the delimiter is read from the right place
static void strip_layer_keys(void) {
    uint8_t kept = 0;
    for (uint8_t i = 0; i < leader_sequence_size; i++) {
        uint16_t kc = leader_sequence[i];
        if (!(IS_QK_TAP_DANCE(kc) || IS_QK_MOMENTARY(kc) || IS_QK_TOGGLE_LAYER(kc) ||
              IS_QK_ONE_SHOT_LAYER(kc) || IS_QK_LAYER_MOD(kc) || IS_QK_LAYER_TAP_TOGGLE(kc) ||
              IS_QK_TO(kc) || IS_QK_DEF_LAYER(kc) || IS_QK_PERSISTENT_DEF_LAYER(kc))) {
            leader_sequence[kept++] = kc;
        }
    }
    for (uint8_t i = kept; i < leader_sequence_size; i++) {
        leader_sequence[i] = KC_NO;
    }
    leader_sequence_size = kept;
}

void leader_end_user(void) {
    strip_layer_keys();

    if ( // dynamic delimiters
        leader_sequence[0] == KC_X &&
        leader_sequence[1] == KC_C) {

        // Get the next keycode in the sequence
        uint16_t third_key = leader_sequence[2];
        uint16_t delimiter;
        switch (third_key) {
            case KC_LSFT:  // if shift is the third key,
            case KC_RSFT:  // do not allow it to trigger xcase directly
            case OS_LSFT:  // that would just enable camelCase
            case OS_RSFT:  // we want the shifted version of the fourth key
            case SC_SENT:  // NOT shift itself
                delimiter = LSFT(leader_sequence[3]);  // the shifted fourth key is the intended delimiter
                break;
            default:
                delimiter = third_key;
                break;
        }
        enable_xcase_with(delimiter);  // enable xcase with the dynamic delimiter
    }
}
```

For macOS, Opt and Opt+Shift also produce fun characters like em-dashes that could also be used as delimiters. To allow for this, use:
```c
extern uint16_t leader_sequence[];
void leader_end_user(void) {
    strip_layer_keys();  // from the example above

    if (leader_sequence[0] == KC_X && leader_sequence[1] == KC_C) {

        // Check for Leader + x + c
        uint8_t index = 2;  // Start looking at the 3rd key
        uint16_t mods = 0;  // Store modifiers found in the sequence

        // Loop to consume up to 2 modifiers (Shift and/or Alt/Opt)
        // We limit to 2 iterations to prevent running off the end of the buffer
        for (uint8_t i = 0; i < 2; i++) {
            uint16_t key = leader_sequence[index];

            if (key == KC_LSFT || key == KC_RSFT || key == OS_LSFT || key == OS_RSFT) {
                mods |= QK_LSFT;
                index++;
            }
            else if (key == KC_LALT || key == KC_RALT || key == KC_LOPT || key == KC_ROPT) {
                mods |= QK_LALT;
                index++;
            }
            else {
                break;  // Found a non-modifier key, stop looking
            }
        }

        // The key at the current index is our base delimiter (e.g., KC_K)
        uint16_t raw_delimiter = leader_sequence[index];

        // Ensure we actually have a key (and didn't just type "LEADER X C Shift")
        if (raw_delimiter != KC_NO) {
            // Combine the base key with the accumulated modifiers
            // e.g., KC_K | QK_LSFT | QK_LALT -> Shift+Opt+K ()
            enable_xcase_with(raw_delimiter | mods);
        }
    }
}
```


### Exiting xcase
The mode will terminate in one of these ways:
1. Press any key that is not on the "excluded" list. The excluded keys are:
    - Alphanumeric (A-Z, 0-9)
    - Modifiers
    - Layering keys
    - Backspace or Delete
    - Arrow keys
    - Common delimiters (`_`, `-`)
    - The delimiter itself (if not listed above), including its base key typed with Shift held
    - Any keycodes specifically "excluded" by the user (see [Adding Excluded Keys](#adding-excluded-keys))
2. Press the spacebar twice. xcase will automatically delete the last trailing delimiter it added (e.g., `my_var_` followed by a space becomes `my_var `), and xcase is exited. In camelCase the pending shift is dropped instead, and with Caps Lock as the delimiter the last toggle is undone.
3. Stop typing, if `XCASE_IDLE_TIMEOUT` is set (see [Configuration](#configuration)). xcase turns off after that many milliseconds without a keypress.

Two kinds of keypress are passed through without replacing anything or ending the mode:
- Space with Ctrl, Alt/Opt or GUI/Cmd held, so shortcuts like Cmd+Space still work.
- A mod-tap or layer-tap key that is held rather than tapped.

### Adding Excluded Keys
To add keys to the list of keys that won't trigger the end of xcase, use the `add_xcase_exclusion_keycode` function. For example, to prevent `.` from ending xcase, use:

```c
add_xcase_exclusion_keycode(KC_DOT);  // this is the normal . key
add_xcase_exclusion_keycode(KC_PDOT);  // this is the numpad . key
```


## Configuration
Both options are optional and go in your `config.h`:

| Option | Default | Meaning |
| --- | --- | --- |
| `XCASE_IDLE_TIMEOUT` | `0` (off) | Turn xcase off after this many milliseconds without a keypress, e.g. `5000`. |
| `XCASE_MAX_EXCLUSION_KEYCODES` | `16` | How many keycodes `add_xcase_exclusion_keycode` can hold (up to 255). Each costs two bytes of RAM. |


## Functions
These functions are automatically made available to your `keymap.c`.

### enable_xcase_with
```c
void enable_xcase_with(uint16_t delimiter);
```
Enables the xcase feature using the provided keycode as a delimiter.

### disable_xcase
```c
void disable_xcase(void);
```
Disables xcase. This is called automatically whenever a non-accepted keycode is intercepted, or when the user presses space twice.

### is_xcase_active
```c
bool is_xcase_active(void);
```
Returns true when xcase is active.

### add_xcase_exclusion_keycode
```c
void add_xcase_exclusion_keycode(uint16_t keycode);
```
Adds the keycode to the list of keys that won't disable xcase. Accepts up to 16 entries, or `XCASE_MAX_EXCLUSION_KEYCODES` if you set it.

### remove_xcase_exclusion_keycode
```c
void remove_xcase_exclusion_keycode(uint16_t keycode);
```
Removes a keycode from the list of keys that won't disable xcase. Note that this can only be used to remove keycodes added by `add_xcase_exclusion_keycode`; it will not remove the hardcoded keys listed in [Exiting xcase](#exiting-xcase).

### is_xcase_exclusion_keycode
```c
bool is_xcase_exclusion_keycode(uint16_t keycode);
```
Returns true if the keycode will allow xcase to continue.

### xcase_set_user
```c
void xcase_set_user(bool active);
```
Called by xcase whenever the mode turns on or off. Define it in your `keymap.c` to react to the change, for example to light an LED:

```c
void xcase_set_user(bool active) {
    if (active) {
        // xcase just turned on: light an LED, play a tone...
    } else {
        // xcase just turned off
    }
}
```
