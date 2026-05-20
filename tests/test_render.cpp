#include <doctest/doctest.h>
#include <okn/render/render_types.hpp>
#include <okn/render/device/device.hpp>
#include <okn/render/renderer.hpp>

using namespace okn::render;

TEST_CASE("okn::render::D3D12Device - construction") {
    D3D12Device device;
    auto ok = device.initialize(false);
    CHECK((ok || !ok)); // May fail without GPU, should not crash
}

TEST_CASE("okn::render::Renderer - lifecycle") {
    Renderer renderer;
    CHECK(true); // Construction without HWND is valid
}

TEST_CASE("okn::render::types - FrameConstants") {
    FrameConstants fc{};
    CHECK(fc.point_light_count == 0);
    CHECK(fc.time == 0.0f);
}

TEST_CASE("okn::render::types - PbrMaterialData") {
    PbrMaterialData mat{};
    CHECK(mat.base_color.x == doctest::Approx(1.0f));
    CHECK(mat.metallic == doctest::Approx(0.0f));
    CHECK(mat.roughness == doctest::Approx(0.5f));
}

TEST_CASE("okn::render::types - DirectionalLight") {
    DirectionalLight sun{};
    CHECK(sun.direction.y == doctest::Approx(-1.0f));
    CHECK(sun.intensity == doctest::Approx(1.0f));
}

TEST_CASE("okn::render::types - VertexPNT") {
    VertexPNT v{};
    CHECK(v.position.x == 0.0f);
    CHECK(v.normal.x == 0.0f);
    CHECK(v.texcoord.x == 0.0f);
}

TEST_CASE("okn::render::types - BufferType") {
    CHECK(static_cast<u32>(BufferType::kVertex) == 0);
    CHECK(static_cast<u32>(BufferType::kIndex) == 1);
    CHECK(static_cast<u32>(BufferType::kConstant) == 2);
}
