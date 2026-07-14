#pragma once

#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#endif
#include <GL/gl.h>
#include <stddef.h>

/* Types missing from base GL 1.1 */
typedef char      GLchar;
typedef ptrdiff_t GLintptr;
typedef ptrdiff_t GLsizeiptr;

/* Constants not in base GL 1.1 */
#define GL_FRAGMENT_SHADER        0x8B30
#define GL_VERTEX_SHADER          0x8B31
#define GL_COMPILE_STATUS         0x8B81
#define GL_LINK_STATUS            0x8B82
#define GL_INFO_LOG_LENGTH        0x8B84
#define GL_ARRAY_BUFFER           0x8892
#define GL_STATIC_DRAW            0x88B4
#define GL_DYNAMIC_DRAW           0x88B8
#define GL_TEXTURE0               0x84C0
#define GL_BGRA                   0x80E1
#define GL_CLAMP_TO_EDGE          0x812F
#define GL_R8                     0x8229
#define GL_RED                    0x1903

/* ── Function pointer types ──────────────────────────────────────── */
typedef GLuint (*PFN_CreateShader)(GLenum);
typedef void   (*PFN_ShaderSource)(GLuint, GLsizei, const GLchar **, const GLint *);
typedef void   (*PFN_CompileShader)(GLuint);
typedef void   (*PFN_GetShaderiv)(GLuint, GLenum, GLint *);
typedef void   (*PFN_GetShaderInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *);
typedef GLuint (*PFN_CreateProgram)(void);
typedef void   (*PFN_AttachShader)(GLuint, GLuint);
typedef void   (*PFN_LinkProgram)(GLuint);
typedef void   (*PFN_UseProgram)(GLuint);
typedef void   (*PFN_GetProgramiv)(GLuint, GLenum, GLint *);
typedef void   (*PFN_GetProgramInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *);
typedef void   (*PFN_DeleteShader)(GLuint);
typedef void   (*PFN_DeleteProgram)(GLuint);
typedef GLint  (*PFN_GetUniformLocation)(GLuint, const GLchar *);
typedef void   (*PFN_Uniform1f)(GLint, GLfloat);
typedef void   (*PFN_Uniform2f)(GLint, GLfloat, GLfloat);
typedef void   (*PFN_Uniform1fv)(GLint, GLsizei, const GLfloat *);
typedef void   (*PFN_Uniform3fv)(GLint, GLsizei, const GLfloat *);
typedef void   (*PFN_Uniform1i)(GLint, GLint);
typedef void   (*PFN_BufferSubData)(GLenum, GLintptr, GLsizeiptr, const void *);
typedef void   (*PFN_GenVertexArrays)(GLsizei, GLuint *);
typedef void   (*PFN_BindVertexArray)(GLuint);
typedef void   (*PFN_DeleteVertexArrays)(GLsizei, const GLuint *);
typedef void   (*PFN_GenBuffers)(GLsizei, GLuint *);
typedef void   (*PFN_BindBuffer)(GLenum, GLuint);
typedef void   (*PFN_BufferData)(GLenum, GLsizeiptr, const void *, GLenum);
typedef void   (*PFN_DeleteBuffers)(GLsizei, const GLuint *);
typedef void   (*PFN_VertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
typedef void   (*PFN_EnableVertexAttribArray)(GLuint);
typedef void   (*PFN_ActiveTexture)(GLenum);

/* ── Global function pointers ────────────────────────────────────── */
extern PFN_CreateShader           gl_CreateShader;
extern PFN_ShaderSource           gl_ShaderSource;
extern PFN_CompileShader          gl_CompileShader;
extern PFN_GetShaderiv            gl_GetShaderiv;
extern PFN_GetShaderInfoLog       gl_GetShaderInfoLog;
extern PFN_CreateProgram          gl_CreateProgram;
extern PFN_AttachShader           gl_AttachShader;
extern PFN_LinkProgram            gl_LinkProgram;
extern PFN_UseProgram             gl_UseProgram;
extern PFN_GetProgramiv           gl_GetProgramiv;
extern PFN_GetProgramInfoLog      gl_GetProgramInfoLog;
extern PFN_DeleteShader           gl_DeleteShader;
extern PFN_DeleteProgram          gl_DeleteProgram;
extern PFN_GetUniformLocation     gl_GetUniformLocation;
extern PFN_Uniform1f              gl_Uniform1f;
extern PFN_Uniform2f              gl_Uniform2f;
extern PFN_Uniform1fv             gl_Uniform1fv;
extern PFN_Uniform3fv             gl_Uniform3fv;
extern PFN_Uniform1i              gl_Uniform1i;
extern PFN_BufferSubData          gl_BufferSubData;
extern PFN_GenVertexArrays        gl_GenVertexArrays;
extern PFN_BindVertexArray        gl_BindVertexArray;
extern PFN_DeleteVertexArrays     gl_DeleteVertexArrays;
extern PFN_GenBuffers             gl_GenBuffers;
extern PFN_BindBuffer             gl_BindBuffer;
extern PFN_BufferData             gl_BufferData;
extern PFN_DeleteBuffers          gl_DeleteBuffers;
extern PFN_VertexAttribPointer    gl_VertexAttribPointer;
extern PFN_EnableVertexAttribArray gl_EnableVertexAttribArray;
extern PFN_ActiveTexture          gl_ActiveTexture;

/* Load all function pointers via SDL_GL_GetProcAddress. Returns 0 on failure. */
int gl_load(void);
