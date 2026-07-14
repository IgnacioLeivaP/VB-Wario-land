#include "gl.h"
#include <SDL2/SDL.h>
#include <stdio.h>

PFN_CreateShader            gl_CreateShader;
PFN_ShaderSource            gl_ShaderSource;
PFN_CompileShader           gl_CompileShader;
PFN_GetShaderiv             gl_GetShaderiv;
PFN_GetShaderInfoLog        gl_GetShaderInfoLog;
PFN_CreateProgram           gl_CreateProgram;
PFN_AttachShader            gl_AttachShader;
PFN_LinkProgram             gl_LinkProgram;
PFN_UseProgram              gl_UseProgram;
PFN_GetProgramiv            gl_GetProgramiv;
PFN_GetProgramInfoLog       gl_GetProgramInfoLog;
PFN_DeleteShader            gl_DeleteShader;
PFN_DeleteProgram           gl_DeleteProgram;
PFN_GetUniformLocation      gl_GetUniformLocation;
PFN_Uniform1f               gl_Uniform1f;
PFN_Uniform2f               gl_Uniform2f;
PFN_Uniform1fv              gl_Uniform1fv;
PFN_Uniform3fv              gl_Uniform3fv;
PFN_Uniform1i               gl_Uniform1i;
PFN_BufferSubData           gl_BufferSubData;
PFN_GenVertexArrays         gl_GenVertexArrays;
PFN_BindVertexArray         gl_BindVertexArray;
PFN_DeleteVertexArrays      gl_DeleteVertexArrays;
PFN_GenBuffers              gl_GenBuffers;
PFN_BindBuffer              gl_BindBuffer;
PFN_BufferData              gl_BufferData;
PFN_DeleteBuffers           gl_DeleteBuffers;
PFN_VertexAttribPointer     gl_VertexAttribPointer;
PFN_EnableVertexAttribArray gl_EnableVertexAttribArray;
PFN_ActiveTexture           gl_ActiveTexture;

#define LOAD(T, var, name)                                                  \
    do {                                                                    \
        void *_p = SDL_GL_GetProcAddress(name);                             \
        if (!_p) { fprintf(stderr, "GL: missing %s\n", name); ok = 0; }    \
        else     { var = (T)_p; }                                           \
    } while (0)

int gl_load(void) {
    int ok = 1;
    LOAD(PFN_CreateShader,            gl_CreateShader,            "glCreateShader");
    LOAD(PFN_ShaderSource,            gl_ShaderSource,            "glShaderSource");
    LOAD(PFN_CompileShader,           gl_CompileShader,           "glCompileShader");
    LOAD(PFN_GetShaderiv,             gl_GetShaderiv,             "glGetShaderiv");
    LOAD(PFN_GetShaderInfoLog,        gl_GetShaderInfoLog,        "glGetShaderInfoLog");
    LOAD(PFN_CreateProgram,           gl_CreateProgram,           "glCreateProgram");
    LOAD(PFN_AttachShader,            gl_AttachShader,            "glAttachShader");
    LOAD(PFN_LinkProgram,             gl_LinkProgram,             "glLinkProgram");
    LOAD(PFN_UseProgram,              gl_UseProgram,              "glUseProgram");
    LOAD(PFN_GetProgramiv,            gl_GetProgramiv,            "glGetProgramiv");
    LOAD(PFN_GetProgramInfoLog,       gl_GetProgramInfoLog,       "glGetProgramInfoLog");
    LOAD(PFN_DeleteShader,            gl_DeleteShader,            "glDeleteShader");
    LOAD(PFN_DeleteProgram,           gl_DeleteProgram,           "glDeleteProgram");
    LOAD(PFN_GetUniformLocation,      gl_GetUniformLocation,      "glGetUniformLocation");
    LOAD(PFN_Uniform1f,               gl_Uniform1f,               "glUniform1f");
    LOAD(PFN_Uniform2f,               gl_Uniform2f,               "glUniform2f");
    LOAD(PFN_Uniform1fv,              gl_Uniform1fv,              "glUniform1fv");
    LOAD(PFN_Uniform3fv,              gl_Uniform3fv,              "glUniform3fv");
    LOAD(PFN_Uniform1i,               gl_Uniform1i,               "glUniform1i");
    LOAD(PFN_BufferSubData,           gl_BufferSubData,           "glBufferSubData");
    LOAD(PFN_GenVertexArrays,         gl_GenVertexArrays,         "glGenVertexArrays");
    LOAD(PFN_BindVertexArray,         gl_BindVertexArray,         "glBindVertexArray");
    LOAD(PFN_DeleteVertexArrays,      gl_DeleteVertexArrays,      "glDeleteVertexArrays");
    LOAD(PFN_GenBuffers,              gl_GenBuffers,              "glGenBuffers");
    LOAD(PFN_BindBuffer,              gl_BindBuffer,              "glBindBuffer");
    LOAD(PFN_BufferData,              gl_BufferData,              "glBufferData");
    LOAD(PFN_DeleteBuffers,           gl_DeleteBuffers,           "glDeleteBuffers");
    LOAD(PFN_VertexAttribPointer,     gl_VertexAttribPointer,     "glVertexAttribPointer");
    LOAD(PFN_EnableVertexAttribArray, gl_EnableVertexAttribArray, "glEnableVertexAttribArray");
    LOAD(PFN_ActiveTexture,           gl_ActiveTexture,           "glActiveTexture");
    return ok;
}
