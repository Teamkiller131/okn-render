#pragma once

#include <okn/render/render_types.hpp>
#include <memory>

namespace okn::render {

enum class Backend : u32 {
    kD3D12 = 0,
    kVulkan = 1,
    kMetal = 2,
    kOpenGL = 3,
    kNull = 4,
};

struct BackendCreateInfo {
    void* window_handle = nullptr;
    u32 width = 1920;
    u32 height = 1080;
    u32 buffer_count = 2;
    bool enable_debug = true;
};

class IBackendFactory {
public:
    virtual ~IBackendFactory() = default;

    [[nodiscard]] virtual auto create_device(const BackendCreateInfo& info) -> std::unique_ptr<IDevice> = 0;
    [[nodiscard]] virtual auto create_queue(IDevice* device) -> std::unique_ptr<ICommandQueue> = 0;
    [[nodiscard]] virtual auto create_swapchain(IDevice* device, ICommandQueue* queue, const BackendCreateInfo& info) -> std::unique_ptr<ISwapChain> = 0;

    [[nodiscard]] virtual auto backend_type() const noexcept -> Backend = 0;
};

class BackendSelector {
public:
    [[nodiscard]] static auto detect_preferred() -> Backend;
    [[nodiscard]] static auto is_available(Backend backend) -> bool;
    [[nodiscard]] static auto create_factory(Backend backend) -> std::unique_ptr<IBackendFactory>;
    [[nodiscard]] static auto name(Backend backend) -> const char*;
};

} // namespace okn::render
