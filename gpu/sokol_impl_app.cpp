// sokol implementation TU for the windowed D3D11 sample: compiles sokol_app +
// sokol_gfx + sokol_glue + sokol_log for the real D3D11 backend. One TU only.

#define SOKOL_IMPL
#define SOKOL_D3D11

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
