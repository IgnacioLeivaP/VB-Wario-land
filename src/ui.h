#pragma once
#include <stdbool.h>

bool ui_init(int screen_w, int screen_h);
void ui_shutdown(void);

/* Call at start/end of every frame where UI is drawn */
void ui_begin(void);
void ui_end(void);

/* Draw a filled rectangle. Colors in 0.0-1.0 range. */
void ui_rect(float x, float y, float w, float h, float r, float g, float b, float a);

/* Draw text at pixel position. scale=1 → 8px tall characters */
void ui_text(float x, float y, float scale, const char *str, float r, float g, float b);
