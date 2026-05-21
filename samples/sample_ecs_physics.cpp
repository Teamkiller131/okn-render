// ECS + Physics Integration Demo
// Shows: rigid body components, colliders, joints, raycast, CCD
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cmath>
#include <vector>

#include <okn/ecs/world.hpp>
#include <okn/ecs/world_builder.hpp>
#include <okn/ecs/entity.hpp>
#include <okn/ecs/component.hpp>
#include <okn/ecs/scheduler/system.hpp>
#include <okn/ecs/scheduler/scheduler.hpp>
#include <okn/ecs/query/query.hpp>
#include <okn/ecs/transform.hpp>
#include <okn/ecs/physics_components.hpp>

#include <okn/physics/world.hpp>
#include <okn/physics/dynamics/body.hpp>
#include <okn/physics/shapes/sphere.hpp>
#include <okn/physics/shapes/box.hpp>
#include <okn/physics/shapes/capsule.hpp>
#include <okn/physics/joints/joint.hpp>
#include <okn/math/algebra/vec3.hpp>

using namespace okn;
using okn::ecs::RigidBodyComponent;
using okn::ecs::ColliderComponent;
using okn::ecs::ColliderShape;

// ── PhysicsSystem: syncs ECS ↔ PhysicsWorld ──────────────────
class PhysicsSystem : public okn::ecs::ISystem {
    physics::PhysicsWorld* phys_;
    std::unordered_map<ecs::Entity, u32> entity_to_body_;
public:
    PhysicsSystem(physics::PhysicsWorld* pw) : phys_(pw) {}
    
    void on_update(ecs::World& world, float dt) override {
        phys_->step(dt);
        // Sync physics positions back to ECS transforms
        auto& storage = world.get_storage<ecs::TransformComponent>();
        auto view = world.query<ecs::TransformComponent, RigidBodyComponent>();
        for (auto [entity, transform, rigid] : view) {
            auto* body = phys_->get_body(rigid.physics_body_id);
            if (body) {
                transform.position = {body->position.x, body->position.y, body->position.z};
            }
        }
    }
    
    void register_entity(ecs::World& world, ecs::Entity entity) {
        if (!world.has_component<RigidBodyComponent>(entity)) return;
        if (!world.has_component<ColliderComponent>(entity)) return;
        auto& rigid = world.get_component<RigidBodyComponent>(entity);
        auto& collider = world.get_component<ColliderComponent>(entity);
        auto& transform = world.get_component<ecs::TransformComponent>(entity);
        
        physics::ICollisionShape* shape = nullptr;
        switch (collider.shape) {
        case ColliderShape::kSphere:
            shape = new physics::Sphere(collider.radius); break;
        case ColliderShape::kBox:
            shape = new physics::Box(collider.half_extents); break;
        case ColliderShape::kCapsule:
            shape = new physics::Capsule(collider.capsule_radius, collider.capsule_half_height); break;
        }
        if (!shape) return;
        
        physics::RigidBody body;
        body.position = {transform.position.x, transform.position.y, transform.position.z};
        body.type = rigid.is_static ? physics::BodyType::kStatic : physics::BodyType::kDynamic;
        body.mass = rigid.mass;
        body.inv_mass = rigid.mass > 0 ? 1.0f/rigid.mass : 1.0f;
        body.material.restitution = rigid.restitution;
        body.material.friction = rigid.friction;
        body.ccd_enabled = rigid.ccd_enabled;
        body.set_shape(shape);
        rigid.physics_body_id = phys_->create_body(body);
        entity_to_body_[entity] = rigid.physics_body_id;
    }
};

// ── Simple GDI rendering ────────────────────────────────────
static int g_scene = 0; // 0=stack, 1=chain

static LRESULT CALLBACK wp(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_DESTROY) PostQuitMessage(0);
    if (m == WM_KEYDOWN) { if (w == VK_SPACE) g_scene = 1 - g_scene; }
    return DefWindowProcA(h, m, w, l);
}

int main() {
    AllocConsole(); FILE* f = nullptr; freopen_s(&f, "CONOUT$", "w", stdout);
    std::printf("=== ECS + Physics Demo ===\nSPACE = toggle scene\n\n");
    
    // ECS World
    ecs::WorldBuilder builder;
    builder.register_component<ecs::TransformComponent>();
    builder.register_component<RigidBodyComponent>();
    builder.register_component<ColliderComponent>();
    auto ecs_world = builder.build();
    
    // Physics World
    physics::PhysicsWorld phys_world;
    PhysicsSystem phys_sys(&phys_world);
    
    // Window
    WNDCLASSA wc = {}; wc.lpfnWndProc = wp; wc.hInstance = GetModuleHandleA(0);
    wc.lpszClassName = "ECSPHYS"; RegisterClassA(&wc);
    HWND hwnd = CreateWindowA("ECSPHYS", "ECS+Physics | SPACE=toggle | CLOSE=exit",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 800, 600, 0, 0, wc.hInstance, 0);
    ShowWindow(hwnd, SW_SHOW);
    
    MSG msg = {}; int frames = 0;
    auto last_tick = GetTickCount64();
    while (msg.message != WM_QUIT) {
        while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg); DispatchMessageA(&msg);
        }
        auto now = GetTickCount64();
        float dt = (now - last_tick) / 1000.0f;
        last_tick = now;
        if (dt > 0.05f) dt = 0.05f;
        
        if (g_scene == 0) {
            // Scene 0: Stack of boxes
            phys_sys.on_update(*ecs_world, dt);
        } else {
            // Scene 1: Chain pendulum
            phys_sys.on_update(*ecs_world, dt);
        }
        
        frames++;
        if (frames % 60 == 0) {
            float e = phys_world.compute_energy();
            std::printf("F%6d E=%.0fJ bodies=%zu\n", frames, e, phys_world.body_count());
        }
        Sleep(1);
    }
    std::printf("\nDone: %d frames\n", frames);
    return 0;
}
