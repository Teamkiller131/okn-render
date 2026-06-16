#pragma once

// GPU sprite renderer backed by sokol_gfx. It consumes the SAME DrawGroups the
// SpriteBatch produces — the GPU backend is a drop-in for the software one.
//
// All sokol headers are confined to the .cpp (per the no-third-party-in-headers
// rule). The host must have called sg_setup() with a valid context BEFORE init()
// — a windowed app via sokol_app, or the headless dummy backend in tests.

#include <vector>
#include <memory>
#include <okn/render/sprite2d/sprite_batch.hpp>
#include <okn/render/sprite2d/camera2d.hpp>
#include <okn/render/sprite2d/image.hpp>

namespace okn::render::sprite2d {

class GpuSpriteRenderer {
public:
    GpuSpriteRenderer();
    ~GpuSpriteRenderer();
    GpuSpriteRenderer(const GpuSpriteRenderer&) = delete;
    GpuSpriteRenderer& operator=(const GpuSpriteRenderer&) = delete;

    void init();                                   // create shader/pipeline/buffers/sampler
    void shutdown();                               // destroy GPU resources (before sg_shutdown)
    [[nodiscard]] auto ready() const noexcept -> bool;

    // Register/replace a CPU texture as a GPU texture under texture_id (id 0 is
    // a built-in 1x1 white texture, used for untextured sprites).
    void upload_texture(u32 texture_id, const Image& img);

    // Issue draws for the batch within the CURRENT pass (caller already called
    // sg_begin_*_pass). MVP comes from cam.view_projection(); one draw per group.
    void draw(const Camera2D& cam, const std::vector<DrawGroup>& groups);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace okn::render::sprite2d
