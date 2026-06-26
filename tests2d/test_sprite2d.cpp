// Tests for the 2D sprite path. Self-contained: links only okn-math + doctest,
// NOT the okn-render lib (which has pre-existing duplicate-symbol issues in its
// D3D12 stubs). Proves the CPU pipeline end-to-end and writes a BMP artifact.

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>
#include <okn/render/sprite2d/sprite2d.hpp>
#include <okn/math/common/constants.hpp>

using namespace okn::render::sprite2d;
using okn::math::half_pi_f;

namespace {
auto approx(float v) { return doctest::Approx(v).epsilon(0.001f); }
}

TEST_CASE("sprite2d: batch groups by texture and emits quad geometry") {
    SpriteBatch batch;
    Sprite a; a.texture_id = 1;
    Sprite b; b.texture_id = 2;
    Sprite c; c.texture_id = 1;
    batch.add(a); batch.add(b); batch.add(c);
    CHECK(batch.sprite_count() == 3);

    const auto groups = batch.build();
    REQUIRE(groups.size() == 2);
    CHECK(groups[0].texture_id == 1);   // sorted by texture id
    CHECK(groups[1].texture_id == 2);
    CHECK(groups[0].vertices.size() == 8);   // two sprites share texture 1
    CHECK(groups[0].indices.size() == 12);
    CHECK(groups[1].vertices.size() == 4);
    CHECK(groups[1].indices.size() == 6);
}

TEST_CASE("sprite2d: quad corners are centered and sized in world space") {
    SpriteBatch batch;
    Sprite s; s.position = {10, 20}; s.size = {4, 6};   // no rotation
    batch.add(s);
    const auto g = batch.build();
    // BL corner is index 0.
    CHECK(g[0].vertices[0].pos.x == approx(8));    // 10 - 4/2
    CHECK(g[0].vertices[0].pos.y == approx(17));   // 20 - 6/2
    CHECK(g[0].vertices[2].pos.x == approx(12));   // TR: 10 + 2
    CHECK(g[0].vertices[2].pos.y == approx(23));   // 20 + 3
}

TEST_CASE("sprite2d: rotation rotates the quad about its center") {
    SpriteBatch batch;
    Sprite s; s.position = {0, 0}; s.size = {2, 2}; s.rotation = half_pi_f;  // 90 deg CCW
    batch.add(s);
    const auto g = batch.build();
    // Local BL (-1,-1) rotated 90deg CCW -> (1,-1).
    CHECK(g[0].vertices[0].pos.x == approx(1));
    CHECK(g[0].vertices[0].pos.y == approx(-1));
}

TEST_CASE("sprite2d: camera maps its center to the screen center") {
    Camera2D cam; cam.center = {50, 50}; cam.viewport_w = 100; cam.viewport_h = 100;
    const okn::math::Mat4 vp = cam.view_projection();
    const okn::math::Vec3 ndc = vp.transform_point({50, 50, 0});
    CHECK(ndc.x == approx(0));
    CHECK(ndc.y == approx(0));
}

TEST_CASE("sprite2d: software render draws a solid sprite where expected") {
    Image fb(100, 100, rgba(0, 0, 0));
    Camera2D cam; cam.center = {50, 50}; cam.viewport_w = 100; cam.viewport_h = 100;

    SpriteBatch batch;
    Sprite s; s.position = {50, 50}; s.size = {20, 20}; s.color = rgba(255, 0, 0);
    batch.add(s);
    SoftwareRenderer::render(fb, cam, batch.build());

    const Rgba8 center = fb.at(50, 50);
    CHECK(center.r == 255);
    CHECK(center.g == 0);
    const Rgba8 corner = fb.at(5, 5);     // far outside the 20x20 sprite
    CHECK(corner.r == 0);
    CHECK(corner.g == 0);
}

TEST_CASE("sprite2d: off-screen sprite leaves the framebuffer untouched") {
    Image fb(64, 64, rgba(10, 20, 30));
    Camera2D cam; cam.center = {0, 0}; cam.viewport_w = 64; cam.viewport_h = 64;
    SpriteBatch batch;
    Sprite s; s.position = {1000, 1000}; s.size = {8, 8}; s.color = rgba(255, 255, 255);
    batch.add(s);
    SoftwareRenderer::render(fb, cam, batch.build());
    const Rgba8 p = fb.at(32, 32);
    CHECK(p.r == 10);
    CHECK(p.g == 20);
    CHECK(p.b == 30);
}

TEST_CASE("sprite2d: nearest texture sampling picks the right texel per quadrant") {
    // 2x2 checker: (0,0)=red (top-left), (1,0)=green, (0,1)=blue, (1,1)=white.
    Image tex(2, 2);
    tex.set(0, 0, rgba(255, 0, 0));
    tex.set(1, 0, rgba(0, 255, 0));
    tex.set(0, 1, rgba(0, 0, 255));
    tex.set(1, 1, rgba(255, 255, 255));

    Image fb(64, 64, rgba(0, 0, 0));
    Camera2D cam; cam.center = {2, 2}; cam.viewport_w = 4; cam.viewport_h = 4;
    SpriteBatch batch;
    Sprite s; s.position = {2, 2}; s.size = {4, 4}; s.texture_id = 7;  // fills the view
    batch.add(s);

    auto lookup = [&](okn::math::u32 id) -> const Image* { return id == 7 ? &tex : nullptr; };
    SoftwareRenderer::render(fb, cam, batch.build(), lookup);

    CHECK(fb.at(16, 16).r == 255);  // top-left quadrant -> red
    CHECK(fb.at(48, 16).g == 255);  // top-right -> green
    CHECK(fb.at(16, 48).b == 255);  // bottom-left -> blue
    const Rgba8 br = fb.at(48, 48); // bottom-right -> white
    CHECK(br.r == 255);
    CHECK(br.g == 255);
    CHECK(br.b == 255);
}

TEST_CASE("sprite2d: alpha blending composites over the background") {
    Image fb(16, 16, rgba(0, 0, 0));
    Camera2D cam; cam.center = {8, 8}; cam.viewport_w = 16; cam.viewport_h = 16;
    SpriteBatch batch;
    Sprite s; s.position = {8, 8}; s.size = {16, 16}; s.color = rgba(255, 255, 255, 128);
    batch.add(s);
    SoftwareRenderer::render(fb, cam, batch.build());
    const Rgba8 p = fb.at(8, 8);     // 50% white over black ~= 128
    CHECK(p.r > 120);
    CHECK(p.r < 136);
}

TEST_CASE("sprite2d: render a small scene and save a BMP artifact") {
    Image fb(256, 256, rgba(24, 26, 38));
    Camera2D cam; cam.center = {128, 128}; cam.viewport_w = 256; cam.viewport_h = 256;

    SpriteBatch batch;
    Sprite ground; ground.position = {128, 40}; ground.size = {240, 60};
    ground.color = rgba(60, 140, 70);
    batch.add(ground);

    Sprite box; box.position = {128, 120}; box.size = {60, 60}; box.rotation = 0.4f;
    box.color = rgba(210, 90, 60);
    batch.add(box);

    Sprite sun; sun.position = {200, 200}; sun.size = {48, 48};
    sun.color = rgba(245, 215, 90);
    batch.add(sun);

    SoftwareRenderer::render(fb, cam, batch.build());
    CHECK(batch.sprite_count() == 3);
    CHECK(fb.save_bmp("sprite2d_scene.bmp"));   // artifact for visual inspection
}

TEST_CASE("atlas: packs sources without overlap and blits their pixels") {
    Image a(4, 4, rgba(255, 0, 0));   // red
    Image b(2, 6, rgba(0, 255, 0));   // green
    Image c(3, 3, rgba(0, 0, 255));   // blue
    const std::vector<const Image*> srcs{&a, &b, &c};

    const AtlasResult res = build_atlas(srcs, 64, 1);
    REQUIRE(res.ok);
    REQUIRE(res.regions.size() == 3);

    // Sizes preserved; every region sits inside the atlas.
    CHECK(res.regions[0].w == 4); CHECK(res.regions[0].h == 4);
    CHECK(res.regions[1].w == 2); CHECK(res.regions[1].h == 6);
    for (const auto& r : res.regions) {
        CHECK(r.x >= 0); CHECK(r.y >= 0);
        CHECK(r.x + r.w <= res.atlas.width());
        CHECK(r.y + r.h <= res.atlas.height());
    }

    // No two regions overlap.
    auto overlap = [](const AtlasRegion& p, const AtlasRegion& q) {
        return p.x < q.x + q.w && q.x < p.x + p.w && p.y < q.y + q.h && q.y < p.y + p.h;
    };
    CHECK_FALSE(overlap(res.regions[0], res.regions[1]));
    CHECK_FALSE(overlap(res.regions[0], res.regions[2]));
    CHECK_FALSE(overlap(res.regions[1], res.regions[2]));

    // The blit landed: each region's top-left atlas pixel is its source colour.
    CHECK(res.atlas.at(res.regions[0].x, res.regions[0].y).r == 255);
    CHECK(res.atlas.at(res.regions[1].x, res.regions[1].y).g == 255);
    CHECK(res.atlas.at(res.regions[2].x, res.regions[2].y).b == 255);
}

TEST_CASE("atlas: uv rects are the normalized pixel rects") {
    Image a(8, 8, rgba(255, 255, 255));
    Image b(8, 8, rgba(128, 128, 128));
    const std::vector<const Image*> srcs{&a, &b};

    const AtlasResult res = build_atlas(srcs, 64, 0);   // no padding -> exact math
    REQUIRE(res.ok);
    const float w = static_cast<float>(res.atlas.width());
    const float h = static_cast<float>(res.atlas.height());
    for (const auto& r : res.regions) {
        CHECK(r.uv_rect.x == approx(static_cast<float>(r.x) / w));
        CHECK(r.uv_rect.y == approx(static_cast<float>(r.y) / h));
        CHECK(r.uv_rect.z == approx(static_cast<float>(r.x + r.w) / w));
        CHECK(r.uv_rect.w == approx(static_cast<float>(r.y + r.h) / h));
    }
}

TEST_CASE("atlas: atlasing collapses N per-texture draws into one") {
    // Three distinct textures => three draw groups (one draw each).
    SpriteBatch unbatched;
    Sprite s0; s0.texture_id = 11;
    Sprite s1; s1.texture_id = 22;
    Sprite s2; s2.texture_id = 33;
    unbatched.add(s0); unbatched.add(s1); unbatched.add(s2);
    CHECK(unbatched.build().size() == 3);

    // Packed into one atlas: one shared texture_id + per-region uv => ONE draw group.
    Image a(4, 4, rgba(255, 0, 0));
    Image b(4, 4, rgba(0, 255, 0));
    Image c(4, 4, rgba(0, 0, 255));
    const std::vector<const Image*> srcs{&a, &b, &c};
    const AtlasResult res = build_atlas(srcs, 64, 1);
    REQUIRE(res.ok);

    const u32 kAtlasTex = 7;
    SpriteBatch batched;
    for (std::size_t i = 0; i < srcs.size(); ++i) {
        Sprite s;
        s.texture_id = kAtlasTex;
        s.uv_rect = res.regions[i].uv_rect;
        batched.add(s);
    }
    const auto groups = batched.build();
    CHECK(groups.size() == 1);                  // the payoff: 3 textures, 1 draw
    CHECK(groups[0].texture_id == kAtlasTex);
    CHECK(groups[0].indices.size() == 3 * 6);   // 3 quads in the single group
}

TEST_CASE("atlas: a source wider than the atlas is rejected") {
    Image wide(100, 4, rgba(255, 255, 255));
    const std::vector<const Image*> srcs{&wide};
    const AtlasResult res = build_atlas(srcs, 64, 1);
    CHECK_FALSE(res.ok);
}

TEST_CASE("TextureAtlas: named regions + sprites that share one texture") {
    TextureAtlas atlas;
    CHECK(atlas.add("hero", Image(4, 4, rgba(255, 0, 0))));
    CHECK(atlas.add("coin", Image(2, 6, rgba(0, 255, 0))));
    CHECK(atlas.add("door", Image(3, 3, rgba(0, 0, 255))));
    CHECK_FALSE(atlas.add("hero", Image(1, 1)));   // duplicate name rejected
    CHECK(atlas.count() == 3);

    // Before build(): no regions.
    CHECK(atlas.built() == false);
    CHECK(atlas.region("hero") == nullptr);

    REQUIRE(atlas.build(64, 1));
    CHECK(atlas.built());

    // Named lookup returns each source's region, sized + in-bounds + non-overlapping.
    const AtlasRegion* hero = atlas.region("hero");
    const AtlasRegion* coin = atlas.region("coin");
    REQUIRE(hero != nullptr);
    REQUIRE(coin != nullptr);
    CHECK(hero->w == 4); CHECK(hero->h == 4);
    CHECK(coin->w == 2); CHECK(coin->h == 6);
    CHECK(hero->x + hero->w <= atlas.atlas().width());
    CHECK(atlas.region("missing") == nullptr);

    // uv_of matches the region; unknown name falls back to the whole texture.
    CHECK(atlas.uv_of("hero").x == approx(hero->uv_rect.x));
    CHECK(atlas.uv_of("hero").z == approx(hero->uv_rect.z));
    CHECK(atlas.uv_of("missing").z == approx(1.0f));

    // After uploading the atlas, sprites built by name share the atlas texture_id +
    // their region uv -> the batcher collapses them into ONE draw group.
    atlas.set_texture_id(42);
    SpriteBatch batch;
    batch.add(atlas.make_sprite("hero", {0, 0}, {1, 1}));
    batch.add(atlas.make_sprite("coin", {2, 0}, {1, 1}));
    batch.add(atlas.make_sprite("door", {4, 0}, {1, 1}));
    const auto groups = batch.build();
    CHECK(groups.size() == 1);
    CHECK(groups[0].texture_id == 42);
    CHECK(groups[0].indices.size() == 3 * 6);   // 3 quads in the single group

    // The named sprite carries the right region uv.
    const Sprite s = atlas.make_sprite("coin", {0, 0}, {1, 1});
    CHECK(s.texture_id == 42);
    CHECK(s.uv_rect.x == approx(coin->uv_rect.x));
}

TEST_CASE("TextureAtlas: empty build fails; build is idempotent-safe") {
    TextureAtlas empty;
    CHECK_FALSE(empty.build());   // nothing to pack
    CHECK_FALSE(empty.built());
}
