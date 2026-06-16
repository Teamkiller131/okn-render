#pragma once

// Minimal software rasterizer for the 2D sprite path: barycentric triangle fill
// with per-vertex color, optional nearest-sampled texture, and straight-alpha
// blending. It proves the whole CPU pipeline (math -> camera -> batch -> pixels)
// end-to-end with no GPU. The GPU backend (sokol_gfx) replaces only this stage.

#include <functional>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <okn/render/sprite2d/sprite_batch.hpp>
#include <okn/render/sprite2d/camera2d.hpp>
#include <okn/render/sprite2d/image.hpp>
#include <okn/math/algebra/vec4.hpp>

namespace okn::render::sprite2d {

// Resolves a texture_id to a CPU texture (or nullptr for an untextured draw).
using TextureLookup = std::function<const Image*(u32)>;

class SoftwareRenderer {
public:
    static void render(Image& target, const Camera2D& cam,
                       const std::vector<DrawGroup>& groups,
                       const TextureLookup& textures = {}) {
        const Mat4 vp = cam.view_projection();
        for (const auto& g : groups) {
            const Image* tex = (textures && g.texture_id != 0) ? textures(g.texture_id) : nullptr;
            for (std::size_t i = 0; i + 3 <= g.indices.size(); i += 3) {
                draw_triangle(target, vp,
                              g.vertices[g.indices[i + 0]],
                              g.vertices[g.indices[i + 1]],
                              g.vertices[g.indices[i + 2]], tex);
            }
        }
    }

private:
    struct ScreenV {
        f32 x = 0.0f;
        f32 y = 0.0f;
        Vec2 uv;
        Rgba8 color;
    };

    static auto to_screen(const Mat4& vp, const Vertex& v, int w, int h) -> ScreenV {
        const okn::math::Vec4 clip = vp * okn::math::Vec4{v.pos.x, v.pos.y, 0.0f, 1.0f};
        const f32 iw = (clip.w != 0.0f) ? 1.0f / clip.w : 0.0f;
        const f32 ndc_x = clip.x * iw;
        const f32 ndc_y = clip.y * iw;
        ScreenV s;
        s.x = (ndc_x * 0.5f + 0.5f) * static_cast<f32>(w);
        s.y = (1.0f - (ndc_y * 0.5f + 0.5f)) * static_cast<f32>(h);  // +Y world is up
        s.uv = v.uv;
        s.color = v.color;
        return s;
    }

    static auto edge(const ScreenV& a, const ScreenV& b, f32 px, f32 py) -> f32 {
        return (px - a.x) * (b.y - a.y) - (py - a.y) * (b.x - a.x);
    }

    static auto u8_lerp(std::uint8_t c0, std::uint8_t c1, std::uint8_t c2,
                        f32 w0, f32 w1, f32 w2) -> std::uint8_t {
        const f32 v = w0 * static_cast<f32>(c0) + w1 * static_cast<f32>(c1)
                    + w2 * static_cast<f32>(c2);
        return static_cast<std::uint8_t>(std::clamp(v, 0.0f, 255.0f) + 0.5f);
    }

    static auto sample(const Image& tex, f32 u, f32 v) -> Rgba8 {
        const int tx = std::clamp(static_cast<int>(u * static_cast<f32>(tex.width())),
                                  0, tex.width() - 1);
        const int ty = std::clamp(static_cast<int>(v * static_cast<f32>(tex.height())),
                                  0, tex.height() - 1);
        return tex.at(tx, ty);
    }

    static auto modulate(Rgba8 a, Rgba8 b) -> Rgba8 {
        auto mul = [](std::uint8_t x, std::uint8_t y) {
            return static_cast<std::uint8_t>((static_cast<int>(x) * static_cast<int>(y)) / 255);
        };
        return {mul(a.r, b.r), mul(a.g, b.g), mul(a.b, b.b), mul(a.a, b.a)};
    }

    static void blend(Image& img, int x, int y, Rgba8 src) {
        if (src.a == 255) { img.set(x, y, src); return; }
        if (src.a == 0) { return; }
        const Rgba8 dst = img.at(x, y);
        const f32 af = static_cast<f32>(src.a) / 255.0f;
        auto over = [&](std::uint8_t s, std::uint8_t d) {
            return static_cast<std::uint8_t>(
                static_cast<f32>(s) * af + static_cast<f32>(d) * (1.0f - af) + 0.5f);
        };
        img.set(x, y, {over(src.r, dst.r), over(src.g, dst.g), over(src.b, dst.b), 255});
    }

    static void draw_triangle(Image& img, const Mat4& vp,
                              const Vertex& a, const Vertex& b, const Vertex& c,
                              const Image* tex) {
        const int w = img.width();
        const int h = img.height();
        const ScreenV s0 = to_screen(vp, a, w, h);
        const ScreenV s1 = to_screen(vp, b, w, h);
        const ScreenV s2 = to_screen(vp, c, w, h);

        const int min_x = std::max(0, static_cast<int>(std::floor(std::min({s0.x, s1.x, s2.x}))));
        const int max_x = std::min(w - 1, static_cast<int>(std::ceil(std::max({s0.x, s1.x, s2.x}))));
        const int min_y = std::max(0, static_cast<int>(std::floor(std::min({s0.y, s1.y, s2.y}))));
        const int max_y = std::min(h - 1, static_cast<int>(std::ceil(std::max({s0.y, s1.y, s2.y}))));

        const f32 area = edge(s0, s1, s2.x, s2.y);
        if (std::fabs(area) < 1e-6f) { return; }
        const f32 inv_area = 1.0f / area;  // signed: cancels winding in the ratios

        for (int y = min_y; y <= max_y; ++y) {
            for (int x = min_x; x <= max_x; ++x) {
                const f32 px = static_cast<f32>(x) + 0.5f;
                const f32 py = static_cast<f32>(y) + 0.5f;
                const f32 w0 = edge(s1, s2, px, py) * inv_area;
                const f32 w1 = edge(s2, s0, px, py) * inv_area;
                const f32 w2 = edge(s0, s1, px, py) * inv_area;
                if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) { continue; }

                Rgba8 col{
                    u8_lerp(s0.color.r, s1.color.r, s2.color.r, w0, w1, w2),
                    u8_lerp(s0.color.g, s1.color.g, s2.color.g, w0, w1, w2),
                    u8_lerp(s0.color.b, s1.color.b, s2.color.b, w0, w1, w2),
                    u8_lerp(s0.color.a, s1.color.a, s2.color.a, w0, w1, w2),
                };
                if (tex != nullptr) {
                    const f32 u = w0 * s0.uv.x + w1 * s1.uv.x + w2 * s2.uv.x;
                    const f32 v = w0 * s0.uv.y + w1 * s1.uv.y + w2 * s2.uv.y;
                    col = modulate(col, sample(*tex, u, v));
                }
                blend(img, x, y, col);
            }
        }
    }
};

} // namespace okn::render::sprite2d
