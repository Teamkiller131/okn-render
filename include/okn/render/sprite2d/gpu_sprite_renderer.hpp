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

    // Multi-camera frame: begin_frame() then one or more add() (e.g. world scene
    // then screen-space HUD, each with its own camera), then end_frame() which
    // does a SINGLE buffer upload and one draw per group. All within a live pass.
    void begin_frame();
    void add(const Camera2D& cam, const std::vector<DrawGroup>& groups);
    void end_frame();

    // Convenience for a single camera: begin_frame()+add()+end_frame().
    void draw(const Camera2D& cam, const std::vector<DrawGroup>& groups);

    // Current STREAM-buffer capacities. They start at 8192 sprites' worth and
    // GROW to fit a larger frame (see end_frame) instead of dropping it — exposed
    // for diagnostics and tests.
    [[nodiscard]] auto vertex_capacity() const noexcept -> int;
    [[nodiscard]] auto index_capacity() const noexcept -> int;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace okn::render::sprite2d
