#pragma once
#include <stdint.h>

/*
 * Returns the palette filename stem (no path, no extension) for the current
 * game state. Uses room_id first (special screens), then level, then music.
 * Never returns NULL.
 */
const char *mapping_get_palette(uint8_t room_id, uint8_t level, uint8_t music);
