#include "gl/gl_api.h"

#include <cstdio>

GlApi gl;

template <typename F>
static bool load(F& function, const char* name) {
    function = reinterpret_cast<F>(SDL_GL_GetProcAddress(name));
    if (!function) std::fprintf(stderr, "OpenGL function not available: %s\n", name);
    return function != nullptr;
}

bool loadGlApi() {
    bool ok = true;
#define LOAD(name) ok = load(gl.name, "gl" #name) && ok
    LOAD(CreateShader);
    LOAD(ShaderSource);
    LOAD(CompileShader);
    LOAD(GetShaderiv);
    LOAD(GetShaderInfoLog);
    LOAD(DeleteShader);
    LOAD(CreateProgram);
    LOAD(AttachShader);
    LOAD(LinkProgram);
    LOAD(GetProgramiv);
    LOAD(GetProgramInfoLog);
    LOAD(UseProgram);
    LOAD(GetUniformLocation);
    LOAD(Uniform1i);
    LOAD(Uniform1f);
    LOAD(Uniform3f);
    LOAD(UniformMatrix4fv);
    LOAD(ActiveTexture);
    LOAD(GenerateMipmap);
    LOAD(GenFramebuffers);
    LOAD(BindFramebuffer);
    LOAD(GenRenderbuffers);
    LOAD(BindRenderbuffer);
    LOAD(RenderbufferStorage);
    LOAD(FramebufferRenderbuffer);
    LOAD(CheckFramebufferStatus);
#undef LOAD
    return ok;
}
