#pragma once

// Perspective 3D camera for the mesh renderer. Builds a right-handed view (via
// okn-math look_at) and a D3D-style projection with depth range [0,1] (sokol's
// D3D11 backend clips Z to [0,1], unlike okn-math::Mat4::perspective which is the
// GL [-1,1] convention). Column-major to match the GPU/HLSL mul(mvp, v) path.

#include <cmath>

#include <okn/math/algebra/vec3.hpp>
#include <okn/math/algebra/mat4.hpp>

namespace okn::render::mesh3d {

using okn::math::Vec3;
using okn::math::Mat4;
using okn::math::f32;

struct Camera3D {
    Vec3 position{0.0f, 4.0f, 10.0f};
    Vec3 target{0.0f, 0.0f, 0.0f};
    Vec3 up{0.0f, 1.0f, 0.0f};
    f32 fov_y = 1.05f;    // ~60 degrees
    f32 aspect = 1.7778f;
    f32 near_z = 0.1f;
    f32 far_z = 300.0f;

    [[nodiscard]] auto view_proj() const -> Mat4 {
        const Mat4 view = Mat4::look_at(position, target, up);

        Mat4 p{};
        for (float& e : p.data) { e = 0.0f; }
        const f32 t = std::tan(fov_y * 0.5f);
        p.data[0]  = 1.0f / (aspect * t);          // col0,row0
        p.data[5]  = 1.0f / t;                      // col1,row1
        p.data[10] = far_z / (near_z - far_z);      // col2,row2
        p.data[11] = -1.0f;                         // col2,row3
        p.data[14] = (near_z * far_z) / (near_z - far_z);  // col3,row2

        return p * view;
    }
};

} // namespace okn::render::mesh3d
