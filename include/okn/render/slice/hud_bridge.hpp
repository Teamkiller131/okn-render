#pragma once

// The okn-ui -> okn-render link. okn-ui widgets emit a flat list of DrawCommands
// (rect/text/image/line/clip in screen space); this bridge turns the rect/image
// commands into sprite quads so the existing sprite/GPU path draws the HUD. It
// consumes okn::ui::DrawCommand (the okn-ui render contract) directly — no okn-ui
// lib code is required to render what okn-ui produced.

#include <vector>

#include <okn/ui/ui_types.hpp>
#include <okn/render/sprite2d/sprite_batch.hpp>
#include <okn/render/sprite2d/camera2d.hpp>

namespace okn::render::slice {

using okn::render::sprite2d::SpriteBatch;
using okn::render::sprite2d::Sprite;
using okn::render::sprite2d::Rgba8;
using okn::render::sprite2d::Camera2D;

[[nodiscard]] inline auto to_rgba8(const okn::math::Color& c) -> Rgba8 {
    return {c.to_u8_r(), c.to_u8_g(), c.to_u8_b(), c.to_u8_a()};
}

// Screen-space overlay camera: maps pixel coords to the screen, +Y up to match
// the sprite renderer. (UI is top-left/y-down, so append_hud flips y.)
[[nodiscard]] inline auto hud_camera(float w, float h) -> Camera2D {
    Camera2D c;
    c.center = {w * 0.5f, h * 0.5f};
    c.viewport_w = w;
    c.viewport_h = h;
    return c;
}

// Append okn-ui rect/image DrawCommands as sprites. screen_h is used to flip the
// y axis from UI (top-left, down) to world (bottom-left, up). text/line/clip are
// skipped (no text rasterizer yet).
inline void append_hud(SpriteBatch& batch,
                       const std::vector<okn::ui::DrawCommand>& commands,
                       float screen_h) {
    for (const auto& c : commands) {
        if (c.type != okn::ui::DrawCommand::Type::kRect &&
            c.type != okn::ui::DrawCommand::Type::kImage) {
            continue;
        }
        Sprite s;
        s.size = {c.rect.w, c.rect.h};
        s.position = {c.rect.x + c.rect.w * 0.5f,
                      screen_h - (c.rect.y + c.rect.h * 0.5f)};
        s.color = to_rgba8(c.color);
        s.texture_id = c.texture_id;
        batch.add(s);
    }
}

} // namespace okn::render::slice
