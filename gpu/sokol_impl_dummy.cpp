// sokol_gfx implementation TU, DUMMY backend (headless). This is the single
// translation unit that compiles the sokol_gfx implementation for the test
// target, so resource creation / draw calls run (and are validated) with no GPU.

#define SOKOL_IMPL
#define SOKOL_DUMMY_BACKEND

#if defined(_MSC_VER)
#pragma warning(push, 0)
#endif
#include <sokol_gfx.h>
#include <sokol_log.h>
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
