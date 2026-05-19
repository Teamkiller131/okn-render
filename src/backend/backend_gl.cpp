#include <okn/render/backend/backend_gl.hpp>

namespace okn::render {

void OpenGLCommandQueue::execute() {}
void OpenGLCommandQueue::wait_idle() {}

void OpenGLSwapChain::present() {}
void OpenGLSwapChain::resize(u32 w, u32 h) { width_ = w; height_ = h; }

auto OpenGLBackendFactory::create_device(const BackendCreateInfo& info) -> std::unique_ptr<IDevice> {
    (void)info;
    return std::make_unique<OpenGLDevice>();
}

auto OpenGLBackendFactory::create_queue(IDevice* device) -> std::unique_ptr<ICommandQueue> {
    (void)device;
    return std::make_unique<OpenGLCommandQueue>();
}

auto OpenGLBackendFactory::create_swapchain(IDevice* device, ICommandQueue* queue, const BackendCreateInfo& info) -> std::unique_ptr<ISwapChain> {
    (void)device;
    (void)queue;
    auto sc = std::make_unique<OpenGLSwapChain>();
    sc->resize(info.width, info.height);
    return sc;
}

} // namespace okn::render
