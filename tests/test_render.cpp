#include <okn/render/renderer.hpp>
#include <cstdio>

namespace okn::render {

static auto test_device_valid_after_construction() -> bool {
    D3D12Device dev;
    if (dev.is_valid()) return false;
    return true;
}

static auto test_device_renderer_ptr() -> bool {
    Renderer r;
    return r.get_device() != nullptr;
}

static auto test_device_shutdown_cycle() -> bool {
    D3D12Device dev;
    dev.initialize(false);
    dev.shutdown();
    if (dev.is_valid()) return false;
    return true;
}

} // namespace okn::render

int main() {
    int passed = 0, failed = 0;
    auto t = [&](const char* n, bool (*f)()) {
        if (f()) { std::printf("  PASS: %s\n", n); ++passed; }
        else { std::printf("  FAIL: %s\n", n); ++failed; }
    };
    std::printf("okn-render tests\n================\n");
    t("device invalid before init", okn::render::test_device_valid_after_construction);
    t("renderer get_device non-null", okn::render::test_device_renderer_ptr);
    t("device init/shutdown cycle", okn::render::test_device_shutdown_cycle);
    std::printf("\n%d passed, %d failed\n", passed, failed);
    return failed > 0 ? 1 : 0;
}
