#pragma once

#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <okn/render/sprite2d/sprite.hpp>

namespace okn::render::sprite2d {

// One world-space vertex of a sprite quad.
struct Vertex {
    Vec2 pos;     // world space
    Vec2 uv;
    Rgba8 color;
};

// All geometry sharing one texture — what a GPU backend would issue as one draw.
struct DrawGroup {
    u32 texture_id = 0;
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
};

// Turns sprites into world-space quads and groups them by texture so a real GPU
// backend can issue one draw call per texture. CPU-only and fully testable; the
// GPU backend (sokol_gfx — see DECISIONS.md) consumes the DrawGroups verbatim.
class SpriteBatch {
public:
    void clear() noexcept { sprites_.clear(); }
    void add(const Sprite& s) { sprites_.push_back(s); }
    [[nodiscard]] auto sprite_count() const noexcept -> std::size_t { return sprites_.size(); }

    [[nodiscard]] auto build() const -> std::vector<DrawGroup> {
        std::vector<DrawGroup> groups;
        for (const auto& s : sprites_) {
            DrawGroup* g = nullptr;
            for (auto& cand : groups) {
                if (cand.texture_id == s.texture_id) { g = &cand; break; }
            }
            if (g == nullptr) {
                groups.push_back(DrawGroup{s.texture_id, {}, {}});
                g = &groups.back();
            }
            append_quad(*g, s);
        }
        std::sort(groups.begin(), groups.end(),
                  [](const DrawGroup& a, const DrawGroup& b) { return a.texture_id < b.texture_id; });
        return groups;
    }

private:
    static void append_quad(DrawGroup& g, const Sprite& s) {
        const f32 hw = s.size.x * 0.5f;
        const f32 hh = s.size.y * 0.5f;
        const f32 c = std::cos(s.rotation);
        const f32 sn = std::sin(s.rotation);

        // Local corners: BL, BR, TR, TL (CCW). UVs: v increases downward.
        const Vec2 local[4] = {{-hw, -hh}, {hw, -hh}, {hw, hh}, {-hw, hh}};
        const Vec2 uv[4] = {
            {s.uv_rect.x, s.uv_rect.w},   // BL -> (u0, v1)
            {s.uv_rect.z, s.uv_rect.w},   // BR -> (u1, v1)
            {s.uv_rect.z, s.uv_rect.y},   // TR -> (u1, v0)
            {s.uv_rect.x, s.uv_rect.y},   // TL -> (u0, v0)
        };

        const std::uint32_t base = static_cast<std::uint32_t>(g.vertices.size());
        for (int i = 0; i < 4; ++i) {
            const Vec2 r{local[i].x * c - local[i].y * sn,
                         local[i].x * sn + local[i].y * c};
            g.vertices.push_back(Vertex{Vec2{s.position.x + r.x, s.position.y + r.y},
                                        uv[i], s.color});
        }
        g.indices.insert(g.indices.end(),
                         {base + 0, base + 1, base + 2, base + 0, base + 2, base + 3});
    }

    std::vector<Sprite> sprites_;
};

} // namespace okn::render::sprite2d
