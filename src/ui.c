#include "ui.h"
#include "gl.h"
#include "font8x8.h"
#include <string.h>
#include <stdio.h>

/* Fullscreen-quad shaders — same gl_VertexID trick as renderer.c, no VBO */
static const char *VS =
    "#version 330 core\n"
    "out vec2 v_uv;\n"
    "void main(){\n"
    "  const vec2 pos[4]=vec2[](vec2(-1,-1),vec2(-1,1),vec2(1,-1),vec2(1,1));\n"
    "  const vec2 uv[4] =vec2[](vec2(0,1),  vec2(0,0), vec2(1,1), vec2(1,0));\n"
    "  gl_Position=vec4(pos[gl_VertexID],0,1);\n"
    "  v_uv=uv[gl_VertexID];\n"
    "}\n";

static const char *FS =
    "#version 330 core\n"
    "in vec2 v_uv;\n"
    "out vec4 frag;\n"
    "uniform sampler2D u_tex;\n"
    "void main(){ frag=texture(u_tex,v_uv); }\n";

/* GL objects */
static GLuint s_prog, s_vao, s_tex;
static int    s_sw, s_sh;

/* CPU canvas: RGBA8 per pixel, 1152×672 max */
#define CANVAS_W 1152
#define CANVAS_H  672
static unsigned char s_canvas[CANVAS_H * CANVAS_W * 4];

static GLuint compile_shader(GLenum type, const char *src) {
    GLuint s = gl_CreateShader(type);
    gl_ShaderSource(s, 1, &src, NULL);
    gl_CompileShader(s);
    GLint ok; gl_GetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512]; gl_GetShaderInfoLog(s, sizeof(log), NULL, log);
        fprintf(stderr, "ui shader error: %s\n", log);
    }
    return s;
}

bool ui_init(int sw, int sh) {
    s_sw = sw; s_sh = sh;

    GLuint vs = compile_shader(GL_VERTEX_SHADER, VS);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, FS);
    s_prog = gl_CreateProgram();
    gl_AttachShader(s_prog, vs);
    gl_AttachShader(s_prog, fs);
    gl_LinkProgram(s_prog);
    gl_DeleteShader(vs); gl_DeleteShader(fs);

    GLint ok = 0;
    gl_GetProgramiv(s_prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512]; gl_GetProgramInfoLog(s_prog, sizeof(log), NULL, log);
        fprintf(stderr, "ui: link error: %s\n", log);
        return false;
    }

    gl_UseProgram(s_prog);
    GLint loc = gl_GetUniformLocation(s_prog, "u_tex");
    if (loc >= 0) gl_Uniform1i(loc, 0);

    /* Empty VAO — Core Profile requires one bound for draw calls */
    gl_GenVertexArrays(1, &s_vao);

    /* Overlay texture: RGBA8, full screen size — initialized transparent */
    glGenTextures(1, &s_tex);
    glBindTexture(GL_TEXTURE_2D, s_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, sw, sh, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, s_canvas);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    fprintf(stderr, "ui: canvas-based overlay ready prog=%u vao=%u tex=%u\n",
            s_prog, s_vao, s_tex);
    return true;
}

void ui_shutdown(void) {
    if (s_prog) { gl_DeleteProgram(s_prog); s_prog = 0; }
    if (s_vao)  { gl_DeleteVertexArrays(1, &s_vao); s_vao = 0; }
    if (s_tex)  { glDeleteTextures(1, &s_tex); s_tex = 0; }
}

void ui_begin(void) {
    memset(s_canvas, 0, (size_t)(s_sw * s_sh * 4));
}

void ui_end(void) {
    /* Upload canvas to GPU texture */
    glBindTexture(GL_TEXTURE_2D, s_tex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, s_sw, s_sh,
                    GL_RGBA, GL_UNSIGNED_BYTE, s_canvas);
    glBindTexture(GL_TEXTURE_2D, 0);

    /* Draw fullscreen quad with alpha blending */
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    gl_UseProgram(s_prog);
    gl_ActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, s_tex);
    gl_BindVertexArray(s_vao);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    gl_BindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_BLEND);
}

static inline void put_pixel(int x, int y,
                              unsigned char r, unsigned char g,
                              unsigned char b, unsigned char a) {
    if ((unsigned)x >= (unsigned)s_sw || (unsigned)y >= (unsigned)s_sh) return;
    unsigned char *p = s_canvas + (y * s_sw + x) * 4;
    p[0] = r; p[1] = g; p[2] = b; p[3] = a;
}

void ui_rect(float x, float y, float w, float h,
             float r, float g, float b, float a) {
    unsigned char cr = (unsigned char)(r * 255.0f + 0.5f);
    unsigned char cg = (unsigned char)(g * 255.0f + 0.5f);
    unsigned char cb = (unsigned char)(b * 255.0f + 0.5f);
    unsigned char ca = (unsigned char)(a * 255.0f + 0.5f);
    int x0 = (int)x,       y0 = (int)y;
    int x1 = (int)(x + w), y1 = (int)(y + h);
    for (int py = y0; py < y1; py++)
        for (int px = x0; px < x1; px++)
            put_pixel(px, py, cr, cg, cb, ca);
}

void ui_text(float x, float y, float scale, const char *str,
             float r, float g, float b) {
    unsigned char cr = (unsigned char)(r * 255.0f + 0.5f);
    unsigned char cg = (unsigned char)(g * 255.0f + 0.5f);
    unsigned char cb = (unsigned char)(b * 255.0f + 0.5f);
    int sc = (int)(scale + 0.5f);
    if (sc < 1) sc = 1;
    float cx = x;
    while (*str) {
        unsigned char c = (unsigned char)*str++;
        if (c >= 128) c = '?';
        if (c == '\n') { cx = x; y += 8.0f * scale; continue; }
        for (int fy = 0; fy < 8; fy++) {
            unsigned char byte = font8x8[c][fy];
            for (int fx = 0; fx < 8; fx++) {
                if (byte & (1 << fx)) {
                    for (int sy = 0; sy < sc; sy++)
                        for (int sx = 0; sx < sc; sx++)
                            put_pixel((int)cx + fx*sc + sx,
                                      (int)y  + fy*sc + sy,
                                      cr, cg, cb, 255);
                }
            }
        }
        cx += 8.0f * scale;
    }
}
