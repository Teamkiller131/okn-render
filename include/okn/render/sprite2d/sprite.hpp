#pragma once

#include <okn/math/algebra/vec2.hpp>
#include <okn/math/algebra/vec4.hpp>
#include <okn/render/sprite2d/image.hpp>

namespace okn::render::sprite2d {

using okn::math::Vec2;
using okn::math::Vec4;
using okn::math::f32;
using okn::math::u32;

// A 2D sprite: an oriented, colored, optionally-textured quad in world space.
struct Sprite {
    Vec2 position{0.0f, 0.0f};            // center, world space
    Vec2 size{1.0f, 1.0f};                // width/height, world units
    f32 rotation = 0.0f;                  // radians, CCW
    Rgba8 color{255, 255, 255, 255};      // tint (modulates the texture)
    u32 texture_id = 0;                   // 0 = untextured (flat color)
    Vec4 uv_rect{0.0f, 0.0f, 1.0f, 1.0f}; // (u0, v0, u1, v1)
};

} // namespace okn::render::sprite2d
