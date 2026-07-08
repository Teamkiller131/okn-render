// sokol implementation TU for the desktop-OpenGL backend (GLCORE33): the P10
// cross-platform prep — the same TU compiles on Windows (WGL) today and on
// Linux (GLX/EGL) once a runner exists, and the GLSL it exercises is the same
// source the GLES3/WebGL2 (emscripten) build will consume. One TU only; games
// pick their backend by compiling THIS file instead of sokol_impl_app.cpp.

#define SOKOL_IMPL
#define SOKOL_GLCORE33

#if defined(_MSC_VER)
#pragma warning(push, 0)
#endif
#include <sokol_app.h>
#include <sokol_gfx.h>
#include <sokol_glue.h>
#include <sokol_log.h>
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
