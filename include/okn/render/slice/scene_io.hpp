#pragma once

// Native binary scene serialization for the SliceWorld (P5/P8). Saves the spawn
// DESCRIPTORS (position/size/rotation/color/texture/static-or-dynamic/is-player),
// so load rebuilds both the ECS entities AND their Jolt bodies — unlike a raw
// okn-ecs byte snapshot, whose BodyComp.body_id would be stale (no physics body).
// Host-endian; intended for same-build editor scenes / save-games.

#include <cstring>
#include <vector>

#include <okn/render/slice/slice_world.hpp>

namespace okn::render::slice {

using okn::math::u8;

namespace scene_detail {
template <class T>
inline void put(std::vector<u8>& b, const T& v) {
    const auto* p = reinterpret_cast<const u8*>(&v);
    b.insert(b.end(), p, p + sizeof(T));
}
template <class T>
inline bool get(const u8*& p, const u8* end, T& out) {
    if (p + sizeof(T) > end) { return false; }
    std::memcpy(&out, p, sizeof(T));
    p += sizeof(T);
    return true;
}
constexpr u32 kMagic = 0x314E4B4Fu;  // 'O','K','N','1'
constexpr u32 kVersion = 1u;
} // namespace scene_detail

// Serialize every entity's spawn descriptor (current transform + look + body kind).
[[nodiscard]] inline auto save_scene(SliceWorld& world) -> std::vector<u8> {
    using namespace scene_detail;
    std::vector<u8> buf;
    put(buf, kMagic);
    put(buf, kVersion);

    auto& ecs = world.ecs();
    auto& phys = world.physics();
    std::vector<u8> body;
    u32 count = 0;
    for (auto [e, t, s, bc] : ecs.query<Transform2D, SpriteComp, BodyComp>()) {
        u8 dynamic = 0;
        if (auto* rb = phys.get_body(bc->body_id)) {
            dynamic = (rb->type == okn::physics::BodyType::kDynamic) ? 1 : 0;
        }
        const u8 is_player = ecs.has_component<PlayerTag>(e) ? 1 : 0;
        put(body, t->position);     // Vec2
        put(body, t->size);         // Vec2
        put(body, t->rotation);     // float
        put(body, s->color);        // Rgba8
        put(body, s->texture_id);   // u32
        put(body, dynamic);         // u8
        put(body, is_player);       // u8
        ++count;
    }
    put(buf, count);
    buf.insert(buf.end(), body.begin(), body.end());
    return buf;
}

// Rebuild the scene into a FRESH SliceWorld (spawns ECS entities + Jolt bodies).
inline auto load_scene(SliceWorld& world, const std::vector<u8>& data) -> bool {
    using namespace scene_detail;
    const u8* p = data.data();
    const u8* const end = p + data.size();

    u32 magic = 0, version = 0, count = 0;
    if (!get(p, end, magic) || magic != kMagic) { return false; }
    if (!get(p, end, version) || version != kVersion) { return false; }
    if (!get(p, end, count)) { return false; }

    for (u32 i = 0; i < count; ++i) {
        Vec2 pos{}, size{1, 1};
        float rotation = 0.0f;
        Rgba8 color{};
        u32 texture_id = 0;
        u8 dynamic = 0, is_player = 0;
        if (!get(p, end, pos) || !get(p, end, size) || !get(p, end, rotation) ||
            !get(p, end, color) || !get(p, end, texture_id) ||
            !get(p, end, dynamic) || !get(p, end, is_player)) {
            return false;
        }
        world.spawn_box(pos, size, color, dynamic != 0, is_player != 0, texture_id);
    }
    return true;
}

} // namespace okn::render::slice
