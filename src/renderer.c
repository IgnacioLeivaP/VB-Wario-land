#include "renderer.h"
#include "gl.h"
#include "libretro.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ── Embedded shaders ────────────────────────────────────────────── */
static const char *s_vert_src =
    "#version 330 core\n"
    "out vec2 v_uv;\n"
    "void main() {\n"
    "    vec2 vertices[4] = vec2[](\n"
    "        vec2(-1.0, -1.0),\n"
    "        vec2(-1.0,  1.0),\n"
    "        vec2( 1.0, -1.0),\n"
    "        vec2( 1.0,  1.0)\n"
    "    );\n"
    "    vec2 uvs[4] = vec2[](\n"
    "        vec2(0.0, 1.0),\n"
    "        vec2(0.0, 0.0),\n"
    "        vec2(1.0, 1.0),\n"
    "        vec2(1.0, 0.0)\n"
    "    );\n"
    "    gl_Position = vec4(vertices[gl_VertexID], 0.0, 1.0);\n"
    "    v_uv = uvs[gl_VertexID];\n"
    "}\n";

static const char *s_frag_src =
    "#version 330 core\n"
    "in vec2 v_uv;\n"
    "out vec4 frag_color;\n"
    "uniform sampler2D u_tex;\n"
    "uniform float u_thresh[3];\n"
    "uniform vec3  u_color[4];\n"
    "void main() {\n"
    "    float gray = texture(u_tex, v_uv).b;\n"
    "    float s0 = step(u_thresh[0], gray);\n"
    "    float s1 = step(u_thresh[1], gray);\n"
    "    float s2 = step(u_thresh[2], gray);\n"
    "    vec3 c = u_color[3];\n"
    "    c = mix(c, u_color[2], s2);\n"
    "    c = mix(c, u_color[1], s1);\n"
    "    c = mix(c, u_color[0], s0);\n"
    "    frag_color = vec4(c, 1.0);\n"
    "}\n";

/* ── Fullscreen quad: (x, y, u, v) × 4 vertices (TRIANGLE_STRIP) ── */
static const float s_quad[] = {
    -1.0f,  1.0f,  0.0f, 0.0f,  /* top-left     */
    -1.0f, -1.0f,  0.0f, 1.0f,  /* bottom-left  */
     1.0f,  1.0f,  1.0f, 0.0f,  /* top-right    */
     1.0f, -1.0f,  1.0f, 1.0f,  /* bottom-right */
};

/* ── State ───────────────────────────────────────────────────────── */
static GLuint s_prog;
static GLuint s_vao;
static GLuint s_vbo;
static GLuint s_tex;

static unsigned s_tex_w = 0;
static unsigned s_tex_h = 0;

/* ── Helpers ─────────────────────────────────────────────────────── */
static GLuint compile_shader(GLenum type, const char *src) {
    GLuint sh = gl_CreateShader(type);
    gl_ShaderSource(sh, 1, &src, NULL);
    gl_CompileShader(sh);
    GLint ok = 0;
    gl_GetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        gl_GetShaderInfoLog(sh, sizeof(log), NULL, log);
        fprintf(stderr, "shader compile error:\n%s\n", log);
        gl_DeleteShader(sh);
        return 0;
    }
    return sh;
}

/* ── Public API ──────────────────────────────────────────────────── */
int renderer_init(void) {
    /* Compile and link shader program */
    GLuint vs = compile_shader(GL_VERTEX_SHADER,   s_vert_src);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, s_frag_src);
    if (!vs || !fs) return 0;

    s_prog = gl_CreateProgram();
    gl_AttachShader(s_prog, vs);
    gl_AttachShader(s_prog, fs);
    gl_LinkProgram(s_prog);
    gl_DeleteShader(vs);
    gl_DeleteShader(fs);

    GLint ok = 0;
    gl_GetProgramiv(s_prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512];
        gl_GetProgramInfoLog(s_prog, sizeof(log), NULL, log);
        fprintf(stderr, "shader link error:\n%s\n", log);
        return 0;
    }

    /* Set texture sampler uniform once */
    gl_UseProgram(s_prog);
    GLint loc = gl_GetUniformLocation(s_prog, "u_tex");
    if (loc >= 0) gl_Uniform1i(loc, 0);

    /* Initialize with default palette to avoid uninitialized uniforms */
    static const float default_thresh[3] = { 0.882f, 0.627f, 0.373f };
    static const float default_colors[12] = {
        1.0f, 0.557f, 0.502f,  /* C0 */
        0.788f, 0.259f, 0.0f,  /* C1 */
        0.42f, 0.102f, 0.102f, /* C2 */
        0.102f, 0.063f, 0.031f /* C3 */
    };
    loc = gl_GetUniformLocation(s_prog, "u_thresh");
    if (loc >= 0) gl_Uniform1fv(loc, 3, default_thresh);
    loc = gl_GetUniformLocation(s_prog, "u_color");
    if (loc >= 0) gl_Uniform3fv(loc, 4, default_colors);

    /* VAO + VBO for the fullscreen quad */
    gl_GenVertexArrays(1, &s_vao);
    gl_BindVertexArray(s_vao);

    gl_GenBuffers(1, &s_vbo);
    gl_BindBuffer(GL_ARRAY_BUFFER, s_vbo);
    gl_BufferData(GL_ARRAY_BUFFER, sizeof(s_quad), s_quad, GL_STATIC_DRAW);

    gl_VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                           4 * sizeof(float), (void *)0);
    gl_EnableVertexAttribArray(0);

    gl_VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
                           4 * sizeof(float), (void *)(2 * sizeof(float)));
    gl_EnableVertexAttribArray(1);

    gl_BindVertexArray(0);

    /* Texture (allocated on first frame) */
    glGenTextures(1, &s_tex);
    glBindTexture(GL_TEXTURE_2D, s_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    return 1;
}

void renderer_set_frame(const void *data, unsigned width, unsigned height,
                        size_t pitch, int pixel_fmt) {
    if (!data) return;

    glBindTexture(GL_TEXTURE_2D, s_tex);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, (GLint)(pitch / 4));
    /* XRGB8888: upload as RGBA, will read .b for grayscale (Red channel in VB) */
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                 (GLsizei)width, (GLsizei)height,
                 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    s_tex_w = width;
    s_tex_h = height;
    glBindTexture(GL_TEXTURE_2D, 0);
}

void renderer_set_palette(const Palette *p) {
    gl_UseProgram(s_prog);
    palette_apply(p, s_prog);
}

void renderer_draw(void) {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    gl_UseProgram(s_prog);
    gl_ActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, s_tex);
    gl_BindVertexArray(s_vao);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    gl_BindVertexArray(0);
}

void renderer_shutdown(void) {
    if (s_prog) { gl_DeleteProgram(s_prog); s_prog = 0; }
    if (s_vao)  { gl_DeleteVertexArrays(1, &s_vao); s_vao = 0; }
    if (s_vbo)  { gl_DeleteBuffers(1, &s_vbo); s_vbo = 0; }
    if (s_tex)  { glDeleteTextures(1, &s_tex); s_tex = 0; }
}
