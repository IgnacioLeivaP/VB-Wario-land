#include "controls.h"
#include "libretro.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>

#define CONTROLS_FILE "controls.txt"

typedef struct {
    const char *name;      /* display / file name */
    int         retro_id;  /* RETRO_DEVICE_ID_JOYPAD_* */
    int         def_key;   /* default SDL keycode */
    int         key;       /* current SDL keycode */
} Binding;

/* Order shown in the menu / written to controls.txt. Defaults match the
 * original hardcoded mapping. */
static Binding s_bind[CONTROLS_COUNT] = {
    { "UP",     RETRO_DEVICE_ID_JOYPAD_UP,     SDLK_UP,        0 },
    { "DOWN",   RETRO_DEVICE_ID_JOYPAD_DOWN,   SDLK_DOWN,      0 },
    { "LEFT",   RETRO_DEVICE_ID_JOYPAD_LEFT,   SDLK_LEFT,      0 },
    { "RIGHT",  RETRO_DEVICE_ID_JOYPAD_RIGHT,  SDLK_RIGHT,     0 },
    { "B",      RETRO_DEVICE_ID_JOYPAD_B,      SDLK_z,         0 },
    { "A",      RETRO_DEVICE_ID_JOYPAD_A,      SDLK_x,         0 },
    { "START",  RETRO_DEVICE_ID_JOYPAD_START,  SDLK_RETURN,    0 },
    { "SELECT", RETRO_DEVICE_ID_JOYPAD_SELECT, SDLK_BACKSPACE, 0 },
    { "L",      RETRO_DEVICE_ID_JOYPAD_L,      SDLK_q,         0 },
    { "R",      RETRO_DEVICE_ID_JOYPAD_R,      SDLK_e,         0 },
    { "X",      RETRO_DEVICE_ID_JOYPAD_X,      SDLK_w,         0 },
    { "Y",      RETRO_DEVICE_ID_JOYPAD_Y,      SDLK_s,         0 },
    { "L2",     RETRO_DEVICE_ID_JOYPAD_L2,     SDLK_a,         0 },
    { "R2",     RETRO_DEVICE_ID_JOYPAD_R2,     SDLK_d,         0 },
};

void controls_reset_defaults(void) {
    for (int i = 0; i < CONTROLS_COUNT; i++)
        s_bind[i].key = s_bind[i].def_key;
}

void controls_save(void) {
    FILE *f = fopen(CONTROLS_FILE, "w");
    if (!f) return;
    fputs("# VB Wario Land - control mapping\n"
          "# Edit in-game (TAB menu > Controls) or here.\n"
          "# Key names follow SDL (e.g. Up, Return, Backspace, Left Shift, Space).\n",
          f);
    for (int i = 0; i < CONTROLS_COUNT; i++)
        fprintf(f, "%s = %s\n", s_bind[i].name, SDL_GetKeyName(s_bind[i].key));
    fclose(f);
}

static void trim(char *s) {
    char *p = s;
    while (*p == ' ' || *p == '\t') p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    size_t n = strlen(s);
    while (n > 0 && (s[n-1] == ' ' || s[n-1] == '\t' ||
                     s[n-1] == '\r' || s[n-1] == '\n'))
        s[--n] = '\0';
}

void controls_load(void) {
    controls_reset_defaults();

    FILE *f = fopen(CONTROLS_FILE, "r");
    if (!f) {
        /* First run: write defaults so the user has a file to edit. */
        controls_save();
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char name[64], val[128];
        snprintf(name, sizeof(name), "%s", line);
        snprintf(val, sizeof(val), "%s", eq + 1);
        trim(name);
        trim(val);

        int key = (int)SDL_GetKeyFromName(val);
        if (key == SDLK_UNKNOWN) continue;
        for (int i = 0; i < CONTROLS_COUNT; i++) {
            if (strcmp(s_bind[i].name, name) == 0) {
                s_bind[i].key = key;
                break;
            }
        }
    }
    fclose(f);
}

int controls_count(void)          { return CONTROLS_COUNT; }
const char *controls_name(int i)  { return s_bind[i].name; }
int controls_retro_id(int i)      { return s_bind[i].retro_id; }
int controls_key(int i)           { return s_bind[i].key; }

const char *controls_key_name(int i) {
    return SDL_GetKeyName(s_bind[i].key);
}

void controls_set_key(int i, int key) {
    if (i >= 0 && i < CONTROLS_COUNT)
        s_bind[i].key = key;
}
