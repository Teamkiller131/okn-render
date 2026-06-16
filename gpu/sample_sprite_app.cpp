// Windowed D3D11 sample: an animated, textured, rotating sprite orbiting the
// screen center at the display refresh rate, rendered via the sokol_gfx-backed
// GpuSpriteRenderer. Run the produced okn-sprite2d_app.exe to see it live.
//
// This cannot be verified headlessly (it needs a display); it is the artifact a
// human runs to confirm the live 60fps sprite that closes Phase 1.

#include <okn/render/sprite2d/sprite2d.hpp>
#include <okn/render/sprite2d/gpu_sprite_renderer.hpp>

#include <cmath>
#include <memory>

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

using namespace okn::render::sprite2d;

namespace {

std::unique_ptr<GpuSpriteRenderer> g_renderer;
float g_time = 0.0f;

Image make_checker() {
    Image img(8, 8);
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            const bool on = ((x ^ y) & 1) != 0;
            img.set(x, y, on ? rgba(240, 230, 120) : rgba(200, 80, 60));
        }
    }
    return img;
}

void on_init() {
    sg_desc d{};
    d.context = sapp_sgcontext();
    d.logger.func = slog_func;
    sg_setup(&d);

    g_renderer = std::make_unique<GpuSpriteRenderer>();
    g_renderer->init();
    g_renderer->upload_texture(1, make_checker());
}

void on_frame() {
    g_time += static_cast<float>(sapp_frame_duration());
    const float w = static_cast<float>(sapp_width());
    const float h = static_cast<float>(sapp_height());

    Camera2D cam;
    cam.center = {0.0f, 0.0f};
    cam.viewport_w = w;
    cam.viewport_h = h;

    SpriteBatch batch;

    Sprite bg;                                   // dark full-screen backdrop (texture 0)
    bg.position = {0.0f, 0.0f};
    bg.size = {w, h};
    bg.color = rgba(28, 30, 44);
    batch.add(bg);

    Sprite box;                                  // orbiting, spinning, textured box
    box.texture_id = 1;
    box.size = {140.0f, 140.0f};
    box.rotation = g_time;
    box.position = {std::cos(g_time) * 160.0f, std::sin(g_time) * 110.0f};
    batch.add(box);

    sg_pass_action pa{};
    pa.colors[0].load_action = SG_LOADACTION_CLEAR;
    pa.colors[0].clear_value = {0.08f, 0.09f, 0.13f, 1.0f};
    sg_begin_default_pass(&pa, sapp_width(), sapp_height());
    g_renderer->draw(cam, batch.build());
    sg_end_pass();
    sg_commit();
}

void on_cleanup() {
    if (g_renderer) {
        g_renderer->shutdown();
        g_renderer.reset();
    }
    sg_shutdown();
}

} // namespace

sapp_desc sokol_main(int /*argc*/, char* /*argv*/[]) {
    sapp_desc d{};
    d.init_cb = on_init;
    d.frame_cb = on_frame;
    d.cleanup_cb = on_cleanup;
    d.width = 800;
    d.height = 600;
    d.high_dpi = true;   // native-res framebuffer; the PerMonitorV2 manifest keeps viewport==window on HiDPI
    d.window_title = "OmniKillerNexus - 2D sprite (sokol_gfx / D3D11)";
    d.logger.func = slog_func;
    return d;
}
