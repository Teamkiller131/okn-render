#pragma once

// The vertical-slice world: ties okn-ecs (entities/components) to okn-physics
// (Jolt) and the okn-render sprite path. Entities own a physics body; each
// update() steps physics and syncs body transforms back into the ECS, from
// which a SpriteBatch is built. Header-only; depends on okn-ecs + okn-physics +
// okn-math + the sprite2d headers (the consuming target links those libs).

#include <functional>
#include <memory>
#include <vector>

#include <okn/ecs/world.hpp>
#include <okn/ecs/serialization/serialize.hpp>
#include <okn/math/algebra/quat.hpp>
#include <okn/physics/impl/physics_factory.hpp>
#include <okn/physics/api/physics_world.hpp>
#include <okn/physics/dynamics/body.hpp>
#include <okn/physics/shapes/box.hpp>

#include <okn/render/sprite2d/sprite_batch.hpp>
#include <okn/render/slice/slice_components.hpp>

namespace okn::render::slice {

using okn::ecs::World;
using okn::ecs::Entity;
using okn::math::Vec3;
using okn::physics::IPhysicsWorld;
using okn::physics::RigidBody;
using okn::physics::Box;
using okn::physics::BodyType;
using okn::render::sprite2d::SpriteBatch;
using okn::render::sprite2d::Sprite;

class SliceWorld {
public:
    SliceWorld() : phys_(okn::physics::make_jolt_physics_world()) {
        phys_->set_gravity({0.0f, -20.0f, 0.0f});   // snappier than -9.81 for play feel
    }

    [[nodiscard]] auto ecs() -> World& { return ecs_; }
    [[nodiscard]] auto physics() -> IPhysicsWorld& { return *phys_; }

    auto spawn_box(Vec2 center, Vec2 size, Rgba8 color, bool dynamic,
                   bool is_player = false, u32 texture_id = 0) -> Entity {
        // The slice is 2D, but physics is 3D: give the boxes real depth in Z so
        // contacts between the (otherwise paper-thin, z-aligned) slabs are robust.
        constexpr float kHalfDepth = 5.0f;
        auto shape = std::make_unique<Box>(Vec3{size.x * 0.5f, size.y * 0.5f, kHalfDepth});
        RigidBody desc;
        desc.type = dynamic ? BodyType::kDynamic : BodyType::kStatic;
        desc.position = {center.x, center.y, 0.0f};
        if (!dynamic) { desc.inv_mass = 0.0f; }
        desc.material.friction = 0.4f;
        desc.ccd_enabled = dynamic;   // fast falls shouldn't tunnel
        desc.set_shape(shape.get());
        const u32 bid = phys_->create_body(desc);
        shapes_.push_back(std::move(shape));   // keep the okn shape alive

        const Entity e = ecs_.create_entity();
        ecs_.add_component(e, Transform2D{center, 0.0f, size});
        ecs_.add_component(e, SpriteComp{color, texture_id});
        ecs_.add_component(e, BodyComp{bid, dynamic ? 1u : 0u});
        if (is_player) {
            ecs_.add_component(e, PlayerTag{true});
            player_ = e;
            player_body_ = bid;
        }
        return e;
    }

    // ── EKO1 scene authoring: the ECS World IS the scene document ──
    // save writes the World's EKO1 bytes (okn-ecs Serializer). load fills THIS
    // (intended: freshly constructed) SliceWorld from EKO1 bytes and REBUILDS the
    // physics bodies from Transform2D + BodyComp.kind — body_id is a live handle
    // that dangles across a save, so the loader rewrites it. PlayerTag re-wires
    // the player. Same-build data (host-endian), like every EKO1 stream.
    auto save_scene_eko(const std::string& path) -> bool {
        return okn::ecs::Serializer(ecs_).save_to_file(path);
    }
    auto load_scene_eko_bytes(const std::vector<okn::ecs::u8>& bytes) -> bool {
        okn::ecs::Deserializer d(ecs_);
        if (!d.deserialize(bytes)) { return false; }
        rebuild_physics_from_components();
        return true;
    }
    auto load_scene_eko(const std::string& path) -> bool {
        okn::ecs::Serializer s(ecs_);
        if (!s.load_from_file(path)) { return false; }
        rebuild_physics_from_components();
        return true;
    }

    auto spawn_ground(Vec2 center, Vec2 size, Rgba8 color) -> Entity {
        return spawn_box(center, size, color, /*dynamic=*/false);
    }
    auto spawn_dynamic(Vec2 center, Vec2 size, Rgba8 color, u32 tex = 0) -> Entity {
        return spawn_box(center, size, color, /*dynamic=*/true, /*player=*/false, tex);
    }
    auto spawn_player(Vec2 center, Vec2 size, Rgba8 color, u32 tex = 0) -> Entity {
        return spawn_box(center, size, color, /*dynamic=*/true, /*player=*/true, tex);
    }

    // Remove an entity and its physics body — the inverse of spawn_*. (The okn
    // collision shape stays in shapes_, which is cheap and bounded.)
    void despawn(Entity e) {
        if (auto* bc = ecs_.get_component<BodyComp>(e)) {
            if (bc->body_id != 0) {
                phys_->destroy_body(bc->body_id);
                if (bc->body_id == player_body_) { player_body_ = 0; player_ = Entity{}; }
            }
        }
        ecs_.destroy_entity(e);
    }

    // Set the player's horizontal speed (keeps vertical velocity from physics).
    void move_player(float vx) {
        if (player_body_ == 0) { return; }
        if (auto* b = phys_->get_body(player_body_)) {
            phys_->set_linear_velocity(player_body_, {vx, b->linear_velocity.y, 0.0f});
        }
    }
    // Jump only when grounded (avoids mid-air double jumps).
    void jump_player(float vy = 10.0f) {
        if (player_body_ == 0 || airborne_) { return; }
        if (auto* b = phys_->get_body(player_body_)) {
            phys_->set_linear_velocity(player_body_, {b->linear_velocity.x, vy, 0.0f});
        }
    }

    void update(float dt) {
        phys_->step(dt);

        for (auto [e, t, body] : ecs_.query<Transform2D, BodyComp>()) {
            if (auto* rb = phys_->get_body(body->body_id)) {
                t->position = {rb->position.x, rb->position.y};
                t->rotation = rb->rotation.angle_z();
            }
        }

        if (player_body_ != 0) {
            if (auto* pb = phys_->get_body(player_body_)) {
                const float vy = pb->linear_velocity.y;
                if (airborne_ && prev_vy_ < -1.5f && vy > -0.4f) {   // fast-fall -> stop = landed
                    airborne_ = false;
                    ++land_count_;
                    if (on_land_) { on_land_(); }
                }
                if (vy < -1.5f) { airborne_ = true; }
                prev_vy_ = vy;
            }
        }
    }

    [[nodiscard]] auto build_sprites() const -> SpriteBatch {
        SpriteBatch batch;
        World& w = const_cast<World&>(ecs_);
        for (auto [e, t, s] : w.query<Transform2D, SpriteComp>()) {
            Sprite sp;
            sp.position = t->position;
            sp.size = t->size;
            sp.rotation = t->rotation;
            sp.color = s->color;
            sp.texture_id = s->texture_id;
            batch.add(sp);
        }
        return batch;
    }

    void set_on_land(std::function<void()> cb) { on_land_ = std::move(cb); }

    [[nodiscard]] auto player() const -> Entity { return player_; }
    [[nodiscard]] auto land_count() const -> int { return land_count_; }
    [[nodiscard]] auto airborne() const -> bool { return airborne_; }

private:
    // The load half of the EKO1 round-trip: every entity with Transform2D +
    // BodyComp gets a fresh physics body (static/dynamic by kind, rotated to the
    // transform), and BodyComp.body_id is rewritten to the live handle.
    void rebuild_physics_from_components() {
        constexpr float kHalfDepth = 5.0f;
        for (auto [e, t] : ecs_.query<Transform2D>()) {
            auto* bc = ecs_.get_component<BodyComp>(e);
            if (bc == nullptr) { continue; }
            const bool dynamic = bc->kind == 1;
            auto shape = std::make_unique<Box>(
                Vec3{t->size.x * 0.5f, t->size.y * 0.5f, kHalfDepth});
            RigidBody desc;
            desc.type = dynamic ? BodyType::kDynamic : BodyType::kStatic;
            desc.position = {t->position.x, t->position.y, 0.0f};
            if (!dynamic) { desc.inv_mass = 0.0f; }
            desc.material.friction = 0.4f;
            desc.ccd_enabled = dynamic;
            desc.set_shape(shape.get());
            const u32 bid = phys_->create_body(desc);
            shapes_.push_back(std::move(shape));
            if (t->rotation != 0.0f) {
                phys_->set_transform(bid, desc.position,
                                     okn::math::Quat::from_axis_angle({0, 0, 1}, t->rotation));
            }
            bc->body_id = bid;
            if (ecs_.get_component<PlayerTag>(e) != nullptr) {
                player_ = e;
                player_body_ = bid;
            }
        }
    }

    std::unique_ptr<IPhysicsWorld> phys_;
    World ecs_;
    std::vector<std::unique_ptr<Box>> shapes_;
    Entity player_{};
    u32 player_body_ = 0;
    bool airborne_ = false;
    float prev_vy_ = 0.0f;
    int land_count_ = 0;
    std::function<void()> on_land_;
};

} // namespace okn::render::slice
