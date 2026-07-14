#include "mapping.h"

static const char *s_level_palettes[14] = {
    "Cave with lava",     /* Stage  1 */
    "SGB- 1A",            /* Stage  2 */
    "Sunny Beach Day",    /* Stage  3 */
    "Ice",                /* Stage  4 */
    "SGB- 1E",            /* Stage  5 */
    "SGB- 4D",            /* Stage  6 */
    "sun desert",         /* Stage  7 */
    "Cave with lava",     /* Stage  8 */
    "SGB- 4B",            /* Stage  9 */
    "Night in the woods", /* Stage 10 */
    "castle",             /* Stage 11 */
    "SGB- 2E",            /* Stage 12 */
    "SGB- 1F",            /* Stage 13 */
    "SGB- 2B",            /* Stage 14 */
};

const char *mapping_get_palette(uint8_t room_id, uint8_t level, uint8_t music) {
    /* Ending sequence */
    if (music == 0x43) return "SGB- 1A";

    /* Special screens identified by Room ID */
    switch (room_id) {
        case 0x01: case 0x02: return "SGB- 1A";  /* warning / press start */
        case 0x04: case 0x16: return "SGB- 4F";  /* save select / collection menu */
        case 0x1a: case 0x1c: return "SGB- 2B";  /* bonus minigames */
        case 0x1e:            return "wario";     /* shop */
    }

    /* In-game: use level index (0-based) */
    if (level < 14) return s_level_palettes[level];

    return "Wario Land"; /* fallback */
}
