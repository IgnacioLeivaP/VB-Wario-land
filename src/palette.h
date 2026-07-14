#pragma once

typedef struct {
    char  name[64];
    float thresh[3];      /* THRESH_0 / THRESH_1 / THRESH_2 */
    float colors[4][3];   /* C0..C3, each [R, G, B] in 0..1 */
} Palette;

/* Parse a .slangp file. Returns 1 on success, 0 on failure. */
int palette_load(Palette *p, const char *path);

/* Upload palette values as GLSL uniforms to the active shader program. */
void palette_apply(const Palette *p, unsigned prog);
