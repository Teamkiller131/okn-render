#pragma once

// ECS components for the 2D vertical slice. Plain trivially-copyable structs
// (okn-ecs stores components by memcpy).

#include <okn/math/algebra/vec2.hpp>
#include <okn/render/sprite2d/image.hpp>   // Rgba8

namespace okn::render::slice {

using okn::math::Vec2;
using okn::math::u32;
using okn::render::sprite2d::Rgba8;

// World-space 2D transform, driven by the physics body each frame.
struct Transform2D {
    Vec2 position{};
    float rotation = 0.0f;
    Vec2 size{1.0f, 1.0f};
};

// How the entity draws.
struct SpriteComp {
    Rgba8 color{255, 255, 255, 255};
    u32 texture_id = 0;
};

// Link to the physics body that owns this entity's motion. `kind` (0 = static,
// 1 = dynamic) makes the ECS bytes a COMPLETE scene document: an EKO1 load can
// rebuild the physics body from Transform2D + kind alone. `body_id` is a LIVE
// handle — it dangles across a save/load and is rewritten by the loader.
struct BodyComp {
    u32 body_id = 0;
    u32 kind = 0;
};

// Tag for the keyboard-controlled entity.
struct PlayerTag {
    bool active = true;
};

} // namespace okn::render::slice
