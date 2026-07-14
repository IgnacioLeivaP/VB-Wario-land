#include "palette.h"
#include "gl.h"
#include <stdio.h>
#include <string.h>

int palette_load(Palette *p, const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return 0;

    /* Default thresholds from the base VB Colorize shader */
    p->thresh[0] = 0.882f;
    p->thresh[1] = 0.627f;
    p->thresh[2] = 0.373f;

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char key[64];
        float val;
        if (sscanf(line, " %63[^ =\t\r\n] = \"%f\"", key, &val) != 2) continue;

        if      (!strcmp(key, "THRESH_0")) p->thresh[0]    = val;
        else if (!strcmp(key, "THRESH_1")) p->thresh[1]    = val;
        else if (!strcmp(key, "THRESH_2")) p->thresh[2]    = val;
        else if (!strcmp(key, "C0_R"))     p->colors[0][0] = val;
        else if (!strcmp(key, "C0_G"))     p->colors[0][1] = val;
        else if (!strcmp(key, "C0_B"))     p->colors[0][2] = val;
        else if (!strcmp(key, "C1_R"))     p->colors[1][0] = val;
        else if (!strcmp(key, "C1_G"))     p->colors[1][1] = val;
        else if (!strcmp(key, "C1_B"))     p->colors[1][2] = val;
        else if (!strcmp(key, "C2_R"))     p->colors[2][0] = val;
        else if (!strcmp(key, "C2_G"))     p->colors[2][1] = val;
        else if (!strcmp(key, "C2_B"))     p->colors[2][2] = val;
        else if (!strcmp(key, "C3_R"))     p->colors[3][0] = val;
        else if (!strcmp(key, "C3_G"))     p->colors[3][1] = val;
        else if (!strcmp(key, "C3_B"))     p->colors[3][2] = val;
    }
    fclose(f);
    return 1;
}

void palette_apply(const Palette *p, unsigned prog) {
    GLint loc;
    loc = gl_GetUniformLocation(prog, "u_thresh");
    if (loc >= 0) gl_Uniform1fv(loc, 3, p->thresh);
    loc = gl_GetUniformLocation(prog, "u_color");
    if (loc >= 0) gl_Uniform3fv(loc, 4, (const float *)p->colors);
}
