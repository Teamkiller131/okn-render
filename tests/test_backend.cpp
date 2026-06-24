#include <doctest/doctest.h>
#include <okn/render/backend/backend.hpp>
#include <okn/render/backend/backend_d3d12.hpp>
#include <okn/render/backend/backend_vulkan.hpp>
#include <okn/render/backend/backend_metal.hpp>
#include <okn/render/backend/backend_null.hpp>
#include <okn/render/backend/backend_gl.hpp>

#include <cstdlib>
#include <vector>

namespace okn::render {
namespace {

TEST_CASE("BackendSelector - detect_preferred") {
    auto backend = BackendSelector::detect_preferred();
#ifdef _WIN32
    CHECK(backend == Backend::kD3D12);
#elif defined(__APPLE__)
    CHECK(backend == Backend::kMetal);
#elif defined(__linux__)
    CHECK(backend == Backend::kVulkan);
#else
    CHECK(backend == Backend::kNull);
#endif
}

TEST_CASE("BackendSelector - is_available") {
    CHECK(BackendSelector::is_available(Backend::kNull));
#ifdef _WIN32
    CHECK(BackendSelector::is_available(Backend::kD3D12));
#else
    CHECK_FALSE(BackendSelector::is_available(Backend::kD3D12));
#endif
}

TEST_CASE("BackendSelector - name") {
    auto d3d_name = BackendSelector::name(Backend::kD3D12);
    CHECK(d3d_name != nullptr);
    CHECK(d3d_name == std::string("D3D12"));

    auto vk_name = BackendSelector::name(Backend::kVulkan);
    CHECK(vk_name != nullptr);
    CHECK(vk_name == std::string("Vulkan"));

    auto mtl_name = BackendSelector::name(Backend::kMetal);
    CHECK(mtl_name != nullptr);
    CHECK(mtl_name == std::string("Metal"));

    auto gl_name = BackendSelector::name(Backend::kOpenGL);
    CHECK(gl_name != nullptr);
    CHECK(gl_name == std::string("OpenGL"));

    auto null_name = BackendSelector::name(Backend::kNull);
    CHECK(null_name != nullptr);
    CHECK(null_name == std::string("Null"));
}

TEST_CASE("BackendSelector - create_factory null") {
    auto factory = BackendSelector::create_factory(Backend::kNull);
    REQUIRE(factory != nullptr);
    CHECK(factory->backend_type() == Backend::kNull);

    auto device = factory->create_device({});
    REQUIRE(device != nullptr);
    CHECK(device->is_valid());

    auto queue = factory->create_queue(device.get());
    REQUIRE(queue != nullptr);

    auto swapchain = factory->create_swapchain(device.get(), queue.get(), {});
    REQUIRE(swapchain != nullptr);
    CHECK(swapchain->width() == 1920);
    CHECK(swapchain->height() == 1080);
}

TEST_CASE("BackendSelector - create_factory d3d12") {
#ifdef _WIN32
    auto factory = BackendSelector::create_factory(Backend::kD3D12);
    REQUIRE(factory != nullptr);
    CHECK(factory->backend_type() == Backend::kD3D12);
#else
    auto factory = BackendSelector::create_factory(Backend::kD3D12);
    CHECK(factory == nullptr);
#endif
}

TEST_CASE("BackendSelector - create_factory vulkan") {
#if defined(OKN_RENDER_ENABLE_VULKAN)
    auto factory = BackendSelector::create_factory(Backend::kVulkan);
    REQUIRE(factory != nullptr);
    CHECK(factory->backend_type() == Backend::kVulkan);

    auto device = factory->create_device({});
    REQUIRE(device != nullptr);

    auto queue = factory->create_queue(device.get());
    REQUIRE(queue != nullptr);

    auto swapchain = factory->create_swapchain(device.get(), queue.get(), {.width = 800, .height = 600});
    REQUIRE(swapchain != nullptr);
    CHECK(swapchain->width() == 800);
    CHECK(swapchain->height() == 600);
#else
    auto factory = BackendSelector::create_factory(Backend::kVulkan);
    CHECK(factory == nullptr);
#endif
}

TEST_CASE("BackendSelector - create_factory metal") {
#if defined(__APPLE__) && defined(OKN_RENDER_ENABLE_METAL)
    auto factory = BackendSelector::create_factory(Backend::kMetal);
    REQUIRE(factory != nullptr);
    CHECK(factory->backend_type() == Backend::kMetal);
#else
    auto factory = BackendSelector::create_factory(Backend::kMetal);
    CHECK(factory == nullptr);
#endif
}

TEST_CASE("BackendSelector - create_factory opengl") {
#if defined(OKN_RENDER_ENABLE_GL)
    auto factory = BackendSelector::create_factory(Backend::kOpenGL);
    REQUIRE(factory != nullptr);
    CHECK(factory->backend_type() == Backend::kOpenGL);
#else
    auto factory = BackendSelector::create_factory(Backend::kOpenGL);
    CHECK(factory == nullptr);
#endif
}

TEST_CASE("D3D12BackendFactory - device creation") {
#ifdef _WIN32
    D3D12BackendFactory factory;
    CHECK(factory.backend_type() == Backend::kD3D12);

    BackendCreateInfo info{};
    info.enable_debug = true;
    auto device = factory.create_device(info);
    if (device) {
        CHECK(device->is_valid());
        auto queue = factory.create_queue(device.get());
        if (queue) {
            queue->wait_idle();
        }
    } else {
        MESSAGE("D3D12 device creation failed (no GPU available) — skipping queue test");
    }
#endif
}

TEST_CASE("D3D12BackendDevice - offscreen clear renders to readback") {
#ifdef _WIN32
    D3D12BackendFactory factory;
    BackendCreateInfo info{};
    info.enable_debug = false;
    auto device = factory.create_device(info);
    if (!device) {
        MESSAGE("no D3D12 device (headless/no GPU) — skipping offscreen-clear render test");
        return;
    }
    auto* d3d = dynamic_cast<D3D12BackendDevice*>(device.get());
    REQUIRE(d3d != nullptr);

    // Render a known clear color to an 8x8 offscreen target and read it back.
    std::vector<u8> px;
    const bool ok = d3d->render_clear_readback(1.0f, 0.5f, 0.25f, 1.0f, 8, 8, px);
    REQUIRE(ok);                            // real GPU command list executed
    REQUIRE(px.size() == 8u * 8u * 4u);

    // R8G8B8A8_UNORM: 1.0->255, 0.5->~128, 0.25->~64, 1.0->255 (±2 for rounding).
    CHECK(std::abs(static_cast<int>(px[0]) - 255) <= 2);
    CHECK(std::abs(static_cast<int>(px[1]) - 128) <= 2);
    CHECK(std::abs(static_cast<int>(px[2]) - 64) <= 2);
    CHECK(px[3] == 255);

    // The whole target is the uniform clear color.
    bool uniform = true;
    for (std::size_t i = 0; i < 64; ++i) {
        if (px[i * 4 + 0] != px[0] || px[i * 4 + 1] != px[1] ||
            px[i * 4 + 2] != px[2] || px[i * 4 + 3] != px[3]) {
            uniform = false;
            break;
        }
    }
    CHECK(uniform);
#endif
}

TEST_CASE("D3D12BackendDevice - draws a triangle (rasterized geometry, readback)") {
#ifdef _WIN32
    D3D12BackendFactory factory;
    BackendCreateInfo info{};
    info.enable_debug = false;
    auto device = factory.create_device(info);
    if (!device) {
        MESSAGE("no D3D12 device (headless/no GPU) — skipping triangle draw test");
        return;
    }
    auto* d3d = dynamic_cast<D3D12BackendDevice*>(device.get());
    REQUIRE(d3d != nullptr);

    constexpr u32 W = 64;
    constexpr u32 H = 64;
    std::vector<u8> px;
    // Draw a (1.0,0.5,0.25) triangle covering the center over a black background.
    const bool ok = d3d->render_triangle_readback(1.0f, 0.5f, 0.25f, 1.0f, W, H, px);
    REQUIRE(ok);                                       // full draw pipeline executed
    REQUIRE(px.size() == static_cast<std::size_t>(W) * H * 4);

    auto at = [&](u32 x, u32 y) -> const u8* {
        return &px[(static_cast<std::size_t>(y) * W + x) * 4];
    };

    // Center is inside the triangle -> the triangle color.
    const u8* c = at(W / 2, H / 2);
    CHECK(std::abs(static_cast<int>(c[0]) - 255) <= 2);
    CHECK(std::abs(static_cast<int>(c[1]) - 128) <= 2);
    CHECK(std::abs(static_cast<int>(c[2]) - 64) <= 2);
    CHECK(c[3] == 255);

    // Top corners are outside the (center-apex) triangle -> black background.
    const u8* tl = at(0, 0);
    const u8* tr = at(W - 1, 0);
    CHECK((tl[0] == 0 && tl[1] == 0 && tl[2] == 0));
    CHECK((tr[0] == 0 && tr[1] == 0 && tr[2] == 0));

    // The image contains BOTH triangle and background — geometry was actually drawn,
    // not a uniform fill.
    bool has_tri = false;
    bool has_bg = false;
    for (std::size_t i = 0; i < px.size(); i += 4) {
        if (px[i] > 200) { has_tri = true; }
        if (px[i] == 0 && px[i + 1] == 0 && px[i + 2] == 0) { has_bg = true; }
    }
    CHECK(has_tri);
    CHECK(has_bg);
#endif
}

TEST_CASE("VulkanBackendFactory - device creation") {
#if defined(OKN_RENDER_ENABLE_VULKAN)
    VulkanBackendFactory factory;
    CHECK(factory.backend_type() == Backend::kVulkan);

    auto device = factory.create_device({.enable_debug = true});
    REQUIRE(device != nullptr);

    auto queue = factory.create_queue(device.get());
    REQUIRE(queue != nullptr);
#endif
}

TEST_CASE("NullBackendFactory - full creation chain") {
    NullBackendFactory factory;
    CHECK(factory.backend_type() == Backend::kNull);

    auto device = factory.create_device({});
    REQUIRE(device != nullptr);
    CHECK(device->is_valid());

    auto queue = factory.create_queue(device.get());
    REQUIRE(queue != nullptr);
    queue->execute();
    queue->wait_idle();

    BackendCreateInfo info{};
    info.width = 1280;
    info.height = 720;
    info.buffer_count = 3;
    auto swapchain = factory.create_swapchain(device.get(), queue.get(), info);
    REQUIRE(swapchain != nullptr);
    CHECK(swapchain->width() == 1280);
    CHECK(swapchain->height() == 720);
    CHECK(swapchain->current_back_buffer_index() == 0);
    swapchain->present();
}

TEST_CASE("OpenGLBackendFactory - basic operations") {
    OpenGLBackendFactory factory;
    CHECK(factory.backend_type() == Backend::kOpenGL);

    auto device = factory.create_device({});
    REQUIRE(device != nullptr);

    auto queue = factory.create_queue(device.get());
    REQUIRE(queue != nullptr);
    queue->execute();
    queue->wait_idle();

    auto swapchain = factory.create_swapchain(device.get(), queue.get(), {.width = 640, .height = 480});
    REQUIRE(swapchain != nullptr);
    swapchain->resize(1024, 768);
    CHECK(swapchain->width() == 1024);
    CHECK(swapchain->height() == 768);
}

TEST_CASE("BackendCreateInfo - default values") {
    BackendCreateInfo info{};
    CHECK(info.window_handle == nullptr);
    CHECK(info.width == 1920);
    CHECK(info.height == 1080);
    CHECK(info.buffer_count == 2);
    CHECK(info.enable_debug == true);
}

TEST_CASE("BackendCreateInfo - designated initializers") {
    BackendCreateInfo info{.width = 800, .height = 600, .buffer_count = 3, .enable_debug = false};
    CHECK(info.width == 800);
    CHECK(info.height == 600);
    CHECK(info.buffer_count == 3);
    CHECK(info.enable_debug == false);
    CHECK(info.window_handle == nullptr);
}

} // anonymous namespace
} // namespace okn::render
