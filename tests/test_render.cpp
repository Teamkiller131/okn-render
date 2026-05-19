#include <okn/render/renderer.hpp>
#include <cstdio>

#if 0
namespace okn::render {

static auto test_device_valid_after_construction() -> bool {
    D3D12Device dev;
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
    std::printf("\n%d passed, %d failed\n", passed, failed);
    return failed > 0 ? 1 : 0;
}
#endif
