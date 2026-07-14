#pragma once

/* User-configurable keyboard mapping, persisted to controls.txt.
 * Each binding maps a display name + libretro joypad id to an SDL keycode. */

#define CONTROLS_COUNT 14

/* Load bindings from controls.txt (in the working dir). If the file is
 * missing it is created with the default mapping. Call once after SDL_Init. */
void controls_load(void);

/* Persist the current bindings to controls.txt. */
void controls_save(void);

/* Reset every binding to its built-in default (does not save). */
void controls_reset_defaults(void);

/* Number of configurable bindings (== CONTROLS_COUNT). */
int controls_count(void);

/* Display name of binding i, e.g. "A", "START", "UP". */
const char *controls_name(int i);

/* libretro RETRO_DEVICE_ID_JOYPAD_* value for binding i. */
int controls_retro_id(int i);

/* SDL keycode currently assigned to binding i. */
int controls_key(int i);

/* Human-readable name of the key assigned to binding i (SDL_GetKeyName).
 * The returned pointer is only valid until the next controls_key_name call. */
const char *controls_key_name(int i);

/* Assign SDL keycode `key` to binding i. */
void controls_set_key(int i, int key);
