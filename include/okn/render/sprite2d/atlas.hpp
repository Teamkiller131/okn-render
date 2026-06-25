#pragma once

// Runtime texture atlas. Packs many small source images into ONE atlas image so the
// sprite batcher — which groups quads by texture_id — collapses N per-texture draw
// calls into a single one (loose disk PNGs otherwise defeat the batcher: one draw per
// texture). Shelf packing: sources are laid left-to-right on rows that grow downward,
// with a `padding` gutter to avoid bilinear bleed between neighbours. CPU-only and
// deterministic, so it is fully headless-testable. Build once at load time, upload the
// atlas, then give every atlased sprite the atlas's texture_id and its region uv_rect.

#include <okn/render/sprite2d/image.hpp>
#include <okn/math/algebra/vec4.hpp>

#include <vector>

namespace okn::render::sprite2d {

using okn::math::Vec4;

// Where one source image landed in the atlas: its pixel rect plus the normalized
// uv_rect (u0, v0, u1, v1) to drop straight into Sprite::uv_rect.
struct AtlasRegion {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    Vec4 uv_rect{0.0f, 0.0f, 1.0f, 1.0f};
};

struct AtlasResult {
    Image atlas;
    std::vector<AtlasRegion> regions;   // parallel to the input sources
    bool ok = false;                    // false if a source is wider than max_width
};

// Pack `sources` into a single atlas. `padding` pixels separate regions (and gutter
// the edges); `max_width` caps the atlas width. A source wider than `max_width` can
// never fit a shelf -> ok=false with an empty result. Order is preserved: regions[i]
// describes sources[i]. A null source entry is treated as 0x0 (empty region).
[[nodiscard]] inline auto build_atlas(const std::vector<const Image*>& sources,
                                      int max_width = 1024, int padding = 1) -> AtlasResult {
    AtlasResult out;
    std::vector<AtlasRegion> regs(sources.size());

    // Pass 1: shelf layout, tracking the used bounding box.
    int cursor_x = padding;
    int cursor_y = padding;
    int shelf_h = 0;
    int used_w = 0;
    int used_h = 0;
    for (std::size_t i = 0; i < sources.size(); ++i) {
        const Image* s = sources[i];
        const int w = (s != nullptr) ? s->width() : 0;
        const int h = (s != nullptr) ? s->height() : 0;
        if (w + 2 * padding > max_width) {
            return out;  // cannot ever fit -> ok stays false
        }
        if (cursor_x + w + padding > max_width) {   // wrap to the next shelf
            cursor_x = padding;
            cursor_y += shelf_h + padding;
            shelf_h = 0;
        }
        regs[i].x = cursor_x;
        regs[i].y = cursor_y;
        regs[i].w = w;
        regs[i].h = h;
        cursor_x += w + padding;
        if (h > shelf_h) { shelf_h = h; }
        if (cursor_x > used_w) { used_w = cursor_x; }
        const int bottom = cursor_y + shelf_h + padding;
        if (bottom > used_h) { used_h = bottom; }
    }

    const int atlas_w = (used_w > 0) ? used_w : 1;
    const int atlas_h = (used_h > 0) ? used_h : 1;
    out.atlas = Image(atlas_w, atlas_h, Rgba8{0, 0, 0, 0});
    const float fw = static_cast<float>(atlas_w);
    const float fh = static_cast<float>(atlas_h);

    // Pass 2: blit pixels in + record normalized uv rects.
    for (std::size_t i = 0; i < sources.size(); ++i) {
        const Image* s = sources[i];
        AtlasRegion& r = regs[i];
        if (s != nullptr) {
            for (int y = 0; y < r.h; ++y) {
                for (int x = 0; x < r.w; ++x) {
                    out.atlas.set(r.x + x, r.y + y, s->at(x, y));
                }
            }
        }
        r.uv_rect = Vec4{static_cast<float>(r.x) / fw,
                         static_cast<float>(r.y) / fh,
                         static_cast<float>(r.x + r.w) / fw,
                         static_cast<float>(r.y + r.h) / fh};
    }

    out.regions = std::move(regs);
    out.ok = true;
    return out;
}

}  // namespace okn::render::sprite2d
