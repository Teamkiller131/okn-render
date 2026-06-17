#pragma once

// Minimal 3D mesh renderer on sokol_gfx: depth-tested, directionally-lit colored
// boxes under a perspective Camera3D. The engine's first working 3D GPU path (the
// native D3D12/Vulkan backends are dead stubs). All sokol usage is confined to the
// .cpp (no third-party headers here). The host must have called sg_setup() with a
// depth-buffer-backed default pass (sokol_app provides one) before init().

#include <memory>

#include <okn/math/algebra/vec3.hpp>
#include <okn/math/algebra/quat.hpp>
#include <okn/render/mesh3d/camera3d.hpp>
#include <okn/render/sprite2d/image.hpp>   // Rgba8

namespace okn::render::mesh3d {

using okn::math::Vec3;
using okn::math::Quat;
using okn::render::sprite2d::Rgba8;

class MeshRenderer {
public:
    MeshRenderer();
    ~MeshRenderer();
    MeshRenderer(const MeshRenderer&) = delete;
    MeshRenderer& operator=(const MeshRenderer&) = delete;

    void init();        // shader + pipeline (depth on) + a shared unit-cube mesh
    void shutdown();
    [[nodiscard]] auto ready() const noexcept -> bool;

    void set_light(const Vec3& dir);   // directional light (world space)

    // Within a live default pass: begin() applies the pipeline + cube bindings and
    // caches the camera's view-projection; draw_box() issues one lit cube scaled to
    // [center +/- half_extents] tinted by color.
    void begin(const Camera3D& cam);
    // One lit cube scaled to [center +/- half_extents], optionally yaw-rotated about
    // Y (radians), tinted by color.
    void draw_box(const Vec3& center, const Vec3& half_extents, Rgba8 color, float yaw = 0.0f);
    // Full-orientation variant (for tilted/sagging bodies — bridge planks, etc.).
    void draw_box(const Vec3& center, const Vec3& half_extents, Rgba8 color, const Quat& rot);

private:
    void draw_model(const okn::math::Mat4& model, Rgba8 color);   // upload + draw the cube
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace okn::render::mesh3d
