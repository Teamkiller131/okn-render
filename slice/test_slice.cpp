// Headless verification of the 2D vertical slice: ECS-driven entities + Jolt
// physics + sprite batching + the okn-ui->sprite HUD bridge + a contact->audio
// hook. Links okn-ecs + okn-physics + okn-audio + okn-math (NOT the okn-render
// lib). Renders the scene + HUD to a BMP with the software rasterizer as proof.

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <okn/render/slice/slice_world.hpp>
#include <okn/render/slice/scene_io.hpp>
#include <okn/render/slice/hud_bridge.hpp>
#include <okn/render/sprite2d/software_renderer.hpp>
#include <okn/audio/decode/wav_decoder.hpp>
#include <okn/ui/ui_types.hpp>

#include <vector>
#include <cstdio>
#include <cstring>

using namespace okn::render::slice;
using okn::render::sprite2d::Image;
using okn::render::sprite2d::SpriteBatch;
using okn::render::sprite2d::SoftwareRenderer;
using okn::render::sprite2d::rgba;

namespace {

auto approx(float v) { return doctest::Approx(v).epsilon(0.05f); }

// A tiny valid 16-bit mono WAV (silence), for the contact->audio hook.
std::vector<okn::audio::u8> make_blip() {
    using okn::audio::u8;
    auto u16le = [](std::vector<u8>& b, unsigned v) {
        b.push_back(u8(v & 0xFF)); b.push_back(u8((v >> 8) & 0xFF)); };
    auto u32le = [](std::vector<u8>& b, unsigned v) {
        b.push_back(u8(v & 0xFF)); b.push_back(u8((v >> 8) & 0xFF));
        b.push_back(u8((v >> 16) & 0xFF)); b.push_back(u8((v >> 24) & 0xFF)); };
    auto tag = [](std::vector<u8>& b, const char* t) {
        for (int i = 0; i < 4; ++i) { b.push_back(u8(t[i])); } };

    const unsigned data_bytes = 8;   // 4 mono 16-bit frames
    std::vector<u8> w;
    tag(w, "RIFF"); u32le(w, 36 + data_bytes); tag(w, "WAVE");
    tag(w, "fmt "); u32le(w, 16);
    u16le(w, 1); u16le(w, 1); u32le(w, 22050); u32le(w, 22050 * 2);
    u16le(w, 2); u16le(w, 16);
    tag(w, "data"); u32le(w, data_bytes);
    for (unsigned i = 0; i < data_bytes; ++i) { w.push_back(0); }
    return w;
}

} // namespace

TEST_CASE("slice: player falls, lands on the ground, fires a contact sound") {
    // Decode a sound once; "play" it on contact (no audio device needed here).
    const auto wav = make_blip();
    okn::audio::WavDecoder decoder;
    okn::audio::AudioBuffer blip = decoder.decode(wav.data(), wav.size());
    REQUIRE(blip.data != nullptr);

    SliceWorld world;
    world.spawn_ground({0.0f, -10.0f}, {200.0f, 20.0f}, rgba(60, 140, 70));
    const okn::ecs::Entity player =
        world.spawn_player({0.0f, 30.0f}, {10.0f, 10.0f}, rgba(70, 130, 220));

    int sounds_played = 0;
    world.set_on_land([&] { ++sounds_played; });  // contact -> audio trigger

    for (int i = 0; i < 400; ++i) { world.update(1.0f / 60.0f); }

    // Physics drove the ECS transform: ground top is y=0, player half-height 5,
    // so it rests near y=5.
    auto* t = world.ecs().get_component<Transform2D>(player);
    REQUIRE(t != nullptr);
    CHECK_MESSAGE(t->position.y == approx(5.0f), "player rest y=", t->position.y);
    CHECK(world.land_count() >= 1);
    CHECK(sounds_played >= 1);          // a sound fired on contact

    delete[] blip.data;
}

TEST_CASE("slice: keyboard move drives the player horizontally") {
    SliceWorld world;
    world.spawn_ground({0.0f, -10.0f}, {200.0f, 20.0f}, rgba(60, 140, 70));
    const auto player = world.spawn_player({0.0f, 6.0f}, {10.0f, 10.0f}, rgba(70, 130, 220));

    for (int i = 0; i < 60; ++i) {
        world.move_player(15.0f);       // hold "right"
        world.update(1.0f / 60.0f);
    }
    auto* t = world.ecs().get_component<Transform2D>(player);
    REQUIRE(t != nullptr);
    CHECK_MESSAGE(t->position.x > 5.0f, "player did not move right: x=", t->position.x);
}

TEST_CASE("slice: build_sprites reflects every drawable entity") {
    SliceWorld world;
    world.spawn_ground({0.0f, -10.0f}, {200.0f, 20.0f}, rgba(60, 140, 70));
    world.spawn_player({0.0f, 6.0f}, {10.0f, 10.0f}, rgba(70, 130, 220));
    world.spawn_dynamic({20.0f, 40.0f}, {8.0f, 8.0f}, rgba(220, 120, 60));

    const SpriteBatch batch = world.build_sprites();
    CHECK(batch.sprite_count() == 3);
}

TEST_CASE("slice: EKO1 scene round-trip — save, load into a fresh world, physics rebuilt") {
    // The ECS World is the scene document: Transform2D/SpriteComp/BodyComp.kind/
    // PlayerTag are the whole scene; the loader rebuilds the Jolt bodies from them.
    SliceWorld a;
    a.spawn_ground({0.0f, -10.0f}, {100.0f, 20.0f}, rgba(60, 140, 70));
    a.spawn_player({-20.0f, 30.0f}, {12.0f, 12.0f}, rgba(70, 130, 220));
    a.spawn_dynamic({18.0f, 40.0f}, {10.0f, 10.0f}, rgba(220, 120, 60));
    const char* path = "test_scene.eko";
    REQUIRE(a.save_scene_eko(path));

    SliceWorld b;
    REQUIRE(b.load_scene_eko(path));
    CHECK(b.ecs().entity_count() == 3);
    REQUIRE(b.player().is_valid());
    auto* pt = b.ecs().get_component<Transform2D>(b.player());
    REQUIRE(pt != nullptr);
    CHECK(pt->position.x == approx(-20.0f));   // transforms survived the bytes
    CHECK(pt->position.y == approx(30.0f));

    // The physics is genuinely REBUILT, not just component data: stepping the
    // loaded world drops the player from y=30 onto the static ground (a landing),
    // which only happens if both bodies exist and collide.
    for (int i = 0; i < 240; ++i) { b.update(1.0f / 60.0f); }
    CHECK(b.land_count() >= 1);
    CHECK(pt->position.y < 10.0f);             // fell from 30 and rests low
    std::remove(path);
}

TEST_CASE("slice: HUD bridge turns okn-ui DrawCommands into sprites (y-flipped)") {
    using okn::ui::DrawCommand;
    using okn::math::Color;
    std::vector<DrawCommand> cmds;
    DrawCommand panel; panel.type = DrawCommand::Type::kRect;
    panel.rect = {8.0f, 8.0f, 120.0f, 24.0f}; panel.color = Color(0.1f, 0.1f, 0.12f, 1.0f);
    DrawCommand bar; bar.type = DrawCommand::Type::kRect;
    bar.rect = {12.0f, 12.0f, 80.0f, 12.0f}; bar.color = Color(0.85f, 0.2f, 0.2f, 1.0f);
    DrawCommand label; label.type = DrawCommand::Type::kText; label.text = "HP";
    label.rect = {12.0f, 30.0f, 40.0f, 10.0f}; label.color = Color(1.0f, 1.0f, 1.0f, 1.0f);
    cmds = {panel, bar, label};

    SpriteBatch hud;
    append_hud(hud, cmds, /*screen_h=*/256.0f);
    // 2 rects + the label via the engine bitmap font: "HP" = 11 ('H') + 10 ('P')
    // filled glyph cells = 21 text quads.
    CHECK(hud.sprite_count() == 2 + 21);

    const auto groups = hud.build();
    REQUIRE(groups.size() == 1);
    // First sprite (panel): center x = 8 + 60 = 68; y flipped = 256 - (8 + 12) = 236.
    const auto& v0 = groups[0].vertices[0];     // BL corner of the panel quad
    // BL corner = center - half = (68-60, 236-12) = (8, 224)
    CHECK(v0.pos.x == approx(8.0f));
    CHECK(v0.pos.y == approx(224.0f));
}

TEST_CASE("slice: software-render the scene + HUD to a BMP artifact") {
    SliceWorld world;
    world.spawn_ground({0.0f, -10.0f}, {110.0f, 20.0f}, rgba(60, 140, 70));
    world.spawn_player({-20.0f, 30.0f}, {12.0f, 12.0f}, rgba(70, 130, 220));
    world.spawn_dynamic({18.0f, 40.0f}, {10.0f, 10.0f}, rgba(220, 120, 60));
    for (int i = 0; i < 200; ++i) { world.update(1.0f / 60.0f); }

    Image fb(256, 256, rgba(24, 26, 38));

    // Scene camera: world region [-60,60]^2 centered on origin.
    okn::render::sprite2d::Camera2D cam;
    cam.center = {0.0f, 0.0f}; cam.viewport_w = 120.0f; cam.viewport_h = 120.0f;
    SoftwareRenderer::render(fb, cam, world.build_sprites().build());

    // Ground occupies the lower-middle of the frame -> greenish pixel there.
    const auto g = fb.at(128, 165);
    CHECK_MESSAGE(g.g > g.r, "ground not green at sample: r=", g.r, " g=", g.g);

    // HUD overlay (screen space) via the bridge.
    using okn::ui::DrawCommand;
    using okn::math::Color;
    std::vector<DrawCommand> cmds;
    // okn::math::Color::from_u8 / the static color constants are unimplemented in
    // okn-math (link-time stubs), so build colors from the inline float ctor.
    DrawCommand panel; panel.type = DrawCommand::Type::kRect;
    panel.rect = {8.0f, 8.0f, 130.0f, 26.0f};
    panel.color = Color(20.0f / 255, 22.0f / 255, 34.0f / 255, 1.0f);
    DrawCommand bar; bar.type = DrawCommand::Type::kRect;
    bar.rect = {12.0f, 12.0f, 90.0f, 14.0f};
    bar.color = Color(210.0f / 255, 70.0f / 255, 70.0f / 255, 1.0f);
    cmds = {panel, bar};
    SpriteBatch hud;
    append_hud(hud, cmds, 256.0f);
    SoftwareRenderer::render(fb, hud_camera(256, 256), hud.build());

    CHECK(fb.save_bmp("slice_scene.bmp"));
}

// ── P5/P8: native binary scene save/load ──────────────────────────────────────
TEST_CASE("slice scene_io: binary save/load round-trips entities + bodies") {
    SliceWorld a;
    a.spawn_ground({0.0f, -10.0f}, {200.0f, 20.0f}, rgba(100, 140, 90));
    a.spawn_player({-4.0f, 5.0f}, {16.0f, 16.0f}, rgba(240, 240, 255));
    a.spawn_dynamic({3.0f, 8.0f}, {14.0f, 14.0f}, rgba(220, 120, 60));

    const std::vector<okn::math::u8> bytes = save_scene(a);
    CHECK(bytes.size() > 8);

    SliceWorld b;
    CHECK(load_scene(b, bytes));

    int na = 0, nb = 0;
    for (auto [e, t, s] : a.ecs().query<Transform2D, SpriteComp>()) { (void)e; (void)t; (void)s; ++na; }
    for (auto [e, t, s] : b.ecs().query<Transform2D, SpriteComp>()) { (void)e; (void)t; (void)s; ++nb; }
    CHECK(na == 3);
    CHECK(nb == 3);

    int players = 0, dynamics = 0;
    auto& bp = b.physics();
    for (auto [e, t, bc] : b.ecs().query<Transform2D, BodyComp>()) {
        (void)t;
        if (b.ecs().has_component<PlayerTag>(e)) { ++players; }
        if (auto* rb = bp.get_body(bc->body_id)) {
            if (rb->type == okn::physics::BodyType::kDynamic) { ++dynamics; }
        }
    }
    CHECK(players == 1);
    CHECK(dynamics == 2);   // the player + the dynamic box (ground is static)

    bool found_player_size = false;
    for (auto [e, t, s] : b.ecs().query<Transform2D, SpriteComp>()) {
        (void)e; (void)s;
        if (t->size.x == approx(16.0f) && t->size.y == approx(16.0f)) { found_player_size = true; }
    }
    CHECK(found_player_size);
}

TEST_CASE("slice scene_io: rejects malformed data") {
    SliceWorld w;
    CHECK_FALSE(load_scene(w, {}));
    CHECK_FALSE(load_scene(w, std::vector<okn::math::u8>{1, 2, 3, 4, 5, 6, 7, 8}));
}
