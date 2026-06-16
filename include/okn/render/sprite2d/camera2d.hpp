#pragma once

#include <okn/math/algebra/vec2.hpp>
#include <okn/math/algebra/mat4.hpp>

namespace okn::render::sprite2d {

using okn::math::Vec2;
using okn::math::Mat4;
using okn::math::f32;

// Orthographic 2D camera. World units are arbitrary (commonly pixels); +Y is up.
// Shows a (viewport_w/zoom) x (viewport_h/zoom) world region centered on `center`.
struct Camera2D {
    Vec2 center{0.0f, 0.0f};
    f32 zoom = 1.0f;
    f32 viewport_w = 0.0f;
    f32 viewport_h = 0.0f;

    [[nodiscard]] auto view_projection() const noexcept -> Mat4 {
        const f32 z = (zoom <= 0.0f) ? 1.0f : zoom;
        const f32 hw = (viewport_w * 0.5f) / z;
        const f32 hh = (viewport_h * 0.5f) / z;
        return Mat4::ortho(center.x - hw, center.x + hw,
                           center.y - hh, center.y + hh, -1.0f, 1.0f);
    }
};

} // namespace okn::render::sprite2d
