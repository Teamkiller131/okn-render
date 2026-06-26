#pragma once

// A NAMED texture atlas — the usable layer over build_atlas(). Add named source images,
// build() packs them into one atlas Image with a name->region map, and uv_of() /
// make_sprite() hand back atlased sprites that all share the atlas's single texture_id,
// so the batcher draws them in one call instead of one-per-texture. CPU-only +
// deterministic (headless-testable); callers load PNGs into Image themselves (this layer
// stays image-decoder-free).
//
// REQUIRED ORDER: add() each sprite image -> build() -> upload atlas() to the GPU ->
// set_texture_id(the uploaded id) -> make_sprite() by name. make_sprite() BEFORE
// set_texture_id() is a bug: texture_id 0 is the engine's "untextured / flat color"
// sentinel (sprite.hpp), so such a sprite would batch with untextured quads and render
// as a flat color (uv ignored). An unknown/typo'd name makes a sprite that samples the
// WHOLE atlas (uv 0..1). Both are asserted in make_sprite(); region() returns null for an
// unknown name so callers can detect a miss explicitly.

#include <okn/render/sprite2d/atlas.hpp>
#include <okn/render/sprite2d/sprite.hpp>

#include <cassert>
#include <string>
#include <unordered_map>
#include <vector>

namespace okn::render::sprite2d {

class TextureAtlas {
public:
    // Add a named source image (copied in). False on a duplicate name or after build().
    bool add(const std::string& name, const Image& src) {
        if (built_ || index_.count(name) != 0) { return false; }
        index_.emplace(name, static_cast<int>(sources_.size()));
        sources_.push_back(src);
        return true;
    }

    // Pack every added source into one atlas. False if a source can't fit (see
    // build_atlas) or there is nothing to pack.
    bool build(int max_width = 1024, int padding = 1) {
        if (sources_.empty()) { return false; }
        std::vector<const Image*> ptrs;
        ptrs.reserve(sources_.size());
        for (const Image& s : sources_) { ptrs.push_back(&s); }
        result_ = build_atlas(ptrs, max_width, padding);
        built_ = result_.ok;
        return built_;
    }

    [[nodiscard]] bool built() const { return built_; }
    [[nodiscard]] const Image& atlas() const { return result_.atlas; }
    [[nodiscard]] std::size_t count() const { return sources_.size(); }

    // The caller uploads atlas() to the GPU and records the resulting texture id here;
    // make_sprite() then stamps it onto every atlased sprite.
    void set_texture_id(u32 id) { texture_id_ = id; }
    [[nodiscard]] u32 texture_id() const { return texture_id_; }

    // The packed region (pixel rect + normalized uv) for a named source; null if the
    // name is unknown or build() hasn't run.
    [[nodiscard]] const AtlasRegion* region(const std::string& name) const {
        if (!built_) { return nullptr; }
        auto it = index_.find(name);
        return (it == index_.end()) ? nullptr : &result_.regions[static_cast<std::size_t>(it->second)];
    }

    // The uv rect for a named source. An unknown name (or before build()) falls back to
    // the whole texture (0..1) — region() returns null instead, for explicit miss checks.
    [[nodiscard]] Vec4 uv_of(const std::string& name) const {
        const AtlasRegion* r = region(name);
        return (r != nullptr) ? r->uv_rect : Vec4{0.0f, 0.0f, 1.0f, 1.0f};
    }

    // A sprite for the named region: the atlas texture_id + the region's uv_rect. Requires
    // set_texture_id() first (texture_id 0 is the untextured sentinel) and a known name;
    // both are asserted (in release, an unknown name yields a whole-atlas uv — see above).
    [[nodiscard]] Sprite make_sprite(const std::string& name, Vec2 position, Vec2 size,
                                     Rgba8 color = Rgba8{255, 255, 255, 255}) const {
        const AtlasRegion* r = region(name);
        assert(texture_id_ != 0 &&
               "TextureAtlas::make_sprite before set_texture_id(): texture_id 0 is the "
               "untextured sentinel — upload atlas() and set_texture_id() first");
        assert(r != nullptr && "TextureAtlas::make_sprite: unknown region name");
        Sprite s;
        s.position = position;
        s.size = size;
        s.color = color;
        s.texture_id = texture_id_;
        s.uv_rect = (r != nullptr) ? r->uv_rect : Vec4{0.0f, 0.0f, 1.0f, 1.0f};
        return s;
    }

private:
    std::vector<Image> sources_;
    std::unordered_map<std::string, int> index_;   // name -> index into sources_/regions_
    AtlasResult result_;
    u32 texture_id_ = 0;
    bool built_ = false;
};

}  // namespace okn::render::sprite2d
