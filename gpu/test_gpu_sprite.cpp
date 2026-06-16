// Headless verification of the sokol_gfx GPU sprite path via the dummy backend.
// sokol's validation layer checks every desc and binding; reaching sg_commit()
// with sg_isvalid() still true means the GPU plumbing (shader/pipeline/buffers/
// image/sampler/bindings/draw) is well-formed. No display or GPU required.

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>
#include <okn/render/sprite2d/sprite2d.hpp>
#include <okn/render/sprite2d/gpu_sprite_renderer.hpp>

#if defined(_MSC_VER)
#pragma warning(push, 0)
#endif
#include <sokol_gfx.h>
#include <sokol_log.h>
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

using namespace okn::render::sprite2d;

TEST_CASE("gpu sprite: full sokol_gfx pipeline runs on the dummy backend") {
    sg_desc desc{};
    desc.logger.func = slog_func;
    sg_setup(&desc);
    REQUIRE(sg_isvalid());
    CHECK(sg_query_backend() == SG_BACKEND_DUMMY);

    {
        GpuSpriteRenderer renderer;
        renderer.init();
        CHECK(renderer.ready());

        // A 2x2 checker texture uploaded to the GPU.
        Image tex(2, 2);
        tex.set(0, 0, rgba(255, 0, 0));
        tex.set(1, 0, rgba(0, 255, 0));
        tex.set(0, 1, rgba(0, 0, 255));
        tex.set(1, 1, rgba(255, 255, 255));
        renderer.upload_texture(7, tex);

        // Two sprites: one untextured, one textured -> two draw groups.
        SpriteBatch batch;
        Sprite a; a.position = {50, 50}; a.size = {20, 20}; a.color = rgba(255, 80, 40);
        Sprite b; b.position = {70, 60}; b.size = {16, 16}; b.texture_id = 7; b.rotation = 0.5f;
        batch.add(a);
        batch.add(b);
        const auto groups = batch.build();
        REQUIRE(groups.size() == 2);

        Camera2D cam; cam.center = {50, 50}; cam.viewport_w = 100; cam.viewport_h = 100;

        sg_pass_action pass_action{};
        pass_action.colors[0].load_action = SG_LOADACTION_CLEAR;
        pass_action.colors[0].clear_value = {0.1f, 0.1f, 0.12f, 1.0f};

        // Render a few frames to exercise the per-frame buffer update path.
        for (int frame = 0; frame < 3; ++frame) {
            sg_begin_default_pass(&pass_action, 256, 256);
            renderer.draw(cam, groups);
            sg_end_pass();
            sg_commit();
            REQUIRE(sg_isvalid());   // validation layer never tripped
        }

        renderer.shutdown();
        CHECK_FALSE(renderer.ready());
    }

    sg_shutdown();
    CHECK_FALSE(sg_isvalid());
}

TEST_CASE("gpu sprite: drawing an empty batch is a no-op and stays valid") {
    sg_desc desc{};
    desc.logger.func = slog_func;
    sg_setup(&desc);
    REQUIRE(sg_isvalid());
    {
        GpuSpriteRenderer renderer;
        renderer.init();
        Camera2D cam; cam.viewport_w = 64; cam.viewport_h = 64;
        sg_pass_action pa{};
        sg_begin_default_pass(&pa, 64, 64);
        renderer.draw(cam, {});           // nothing to draw
        sg_end_pass();
        sg_commit();
        CHECK(sg_isvalid());
        renderer.shutdown();
    }
    sg_shutdown();
}
