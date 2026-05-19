#include <okn/render/backend/backend_null.hpp>

namespace okn::render {

auto NullBackendFactory::create_device(const BackendCreateInfo& info) -> std::unique_ptr<IDevice> {
    (void)info;
    return std::make_unique<NullDevice>();
}

auto NullBackendFactory::create_queue(IDevice* device) -> std::unique_ptr<ICommandQueue> {
    (void)device;
    return std::make_unique<NullCommandQueue>();
}

auto NullBackendFactory::create_swapchain(IDevice* device, ICommandQueue* queue, const BackendCreateInfo& info) -> std::unique_ptr<ISwapChain> {
    (void)device;
    (void)queue;
    auto sc = std::make_unique<NullSwapChain>();
    sc->resize(info.width, info.height);
    return sc;
}

} // namespace okn::render
