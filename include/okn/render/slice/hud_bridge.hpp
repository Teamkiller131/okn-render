#pragma once

// The okn-ui -> okn-render link. okn-ui widgets emit a flat list of DrawCommands
// (rect/text/image/line/clip in screen space); this bridge turns the rect/image
// commands into sprite quads so the existing sprite/GPU path draws the HUD. It
// consumes okn::ui::DrawCommand (the okn-ui render contract) directly — no okn-ui
// lib code is required to render what okn-ui produced.

#include <vector>

#include <okn/ui/ui_types.hpp>
#include <okn/render/sprite2d/sprite_batch.hpp>
#include <okn/render/sprite2d/bitmap_text.hpp>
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

// Append okn-ui rect/image/text DrawCommands as sprites. screen_h is used to flip
// the y axis from UI (top-left, down) to world (bottom-left, up). Text renders via
// the engine's 3x5 bitmap font, centered in the command's rect (widgets emit their
// label with rect = the widget rect). line/clip are still skipped.
inline void append_hud(SpriteBatch& batch,
                       const std::vector<okn::ui::DrawCommand>& commands,
                       float screen_h) {
    using okn::render::sprite2d::draw_text;
    using okn::render::sprite2d::text_width;
    for (const auto& c : commands) {
        if (c.type == okn::ui::DrawCommand::Type::kText) {
            if (c.text.empty()) { continue; }
            const float px = c.rect.h * 0.6f / 5.0f;              // glyphs are 5 rows tall
            const float w = text_width(c.text.c_str(), px) - px;  // drop the trailing gap
            const float left = c.rect.x + (c.rect.w - w) * 0.5f;
            const float top_ui = c.rect.y + (c.rect.h - 5.0f * px) * 0.5f;
            draw_text(batch, c.text.c_str(), left, screen_h - top_ui, px, to_rgba8(c.color));
            continue;
        }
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
