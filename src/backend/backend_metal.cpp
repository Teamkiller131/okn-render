#include <okn/render/backend/backend_metal.hpp>

#if defined(__APPLE__) && defined(OKN_RENDER_ENABLE_METAL)

#ifdef __OBJC__
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#endif // __OBJC__

namespace okn::render {

#ifdef __OBJC__

struct MetalDevice::Impl {
    id<MTLDevice> device = nil;
    bool valid = false;
};

MetalDevice::MetalDevice() : pimpl_(std::make_unique<Impl>()) {}
MetalDevice::~MetalDevice() {
    if (pimpl_->device) {
        [pimpl_->device release];
    }
}

auto MetalDevice::is_valid() const noexcept -> bool {
    return pimpl_->valid && pimpl_->device != nil;
}

struct MetalCommandQueue::Impl {
    id<MTLCommandQueue> queue = nil;
    bool valid = false;
};

MetalCommandQueue::MetalCommandQueue() : pimpl_(std::make_unique<Impl>()) {}
MetalCommandQueue::~MetalCommandQueue() {
    if (pimpl_->queue) {
        [pimpl_->queue release];
    }
}

void MetalCommandQueue::execute() {}
void MetalCommandQueue::wait_idle() {}

struct MetalSwapChain::Impl {
    CAMetalLayer* layer = nil;
    id<MTLDevice> device = nil;
    id<MTLCommandQueue> queue = nil;
    u32 width = 0;
    u32 height = 0;
    bool valid = false;
};

MetalSwapChain::MetalSwapChain() : pimpl_(std::make_unique<Impl>()) {}
MetalSwapChain::~MetalSwapChain() {
    if (pimpl_->layer) {
        [pimpl_->layer release];
    }
}

auto MetalSwapChain::current_back_buffer_index() const -> u32 { return 0; }
void MetalSwapChain::present() {}
void MetalSwapChain::resize(u32 w, u32 h) { pimpl_->width = w; pimpl_->height = h; }
auto MetalSwapChain::width() const -> u32 { return pimpl_->width; }
auto MetalSwapChain::height() const -> u32 { return pimpl_->height; }

struct MetalBackendFactory::FactoryImpl {};

MetalBackendFactory::MetalBackendFactory() : factory_impl_(std::make_unique<FactoryImpl>()) {}
MetalBackendFactory::~MetalBackendFactory() = default;

auto MetalBackendFactory::create_device(const BackendCreateInfo& info) -> std::unique_ptr<IDevice> {
    (void)info;
    auto dev = std::make_unique<MetalDevice>();
    dev->pimpl_->device = MTLCreateSystemDefaultDevice();
    dev->pimpl_->valid = dev->pimpl_->device != nil;
    if (!dev->pimpl_->valid) return nullptr;
    return dev;
}

auto MetalBackendFactory::create_queue(IDevice* device) -> std::unique_ptr<ICommandQueue> {
    auto* mtl_dev = dynamic_cast<MetalDevice*>(device);
    if (!mtl_dev || !mtl_dev->is_valid()) return nullptr;

    auto q = std::make_unique<MetalCommandQueue>();
    q->pimpl_->queue = [mtl_dev->pimpl_->device newCommandQueue];
    q->pimpl_->valid = q->pimpl_->queue != nil;
    if (!q->pimpl_->valid) return nullptr;
    return q;
}

auto MetalBackendFactory::create_swapchain(IDevice* device, ICommandQueue* queue, const BackendCreateInfo& info) -> std::unique_ptr<ISwapChain> {
    auto* mtl_dev = dynamic_cast<MetalDevice*>(device);
    auto* mtl_q = dynamic_cast<MetalCommandQueue*>(queue);
    if (!mtl_dev || !mtl_q) return nullptr;

    auto sc = std::make_unique<MetalSwapChain>();
    sc->pimpl_->device = mtl_dev->pimpl_->device;
    sc->pimpl_->queue = mtl_q->pimpl_->queue;
    sc->pimpl_->width = info.width;
    sc->pimpl_->height = info.height;
    sc->pimpl_->valid = true;
    return sc;
}

auto MetalBackendFactory::backend_type() const noexcept -> Backend { return Backend::kMetal; }

#else // !__OBJC__

struct MetalDevice::Impl { bool valid = false; };

MetalDevice::MetalDevice() : pimpl_(std::make_unique<Impl>()) {}
MetalDevice::~MetalDevice() = default;
auto MetalDevice::is_valid() const noexcept -> bool { return false; }

struct MetalCommandQueue::Impl { bool valid = false; };

MetalCommandQueue::MetalCommandQueue() : pimpl_(std::make_unique<Impl>()) {}
MetalCommandQueue::~MetalCommandQueue() = default;
void MetalCommandQueue::execute() {}
void MetalCommandQueue::wait_idle() {}

struct MetalSwapChain::Impl { u32 width = 0; u32 height = 0; bool valid = false; };

MetalSwapChain::MetalSwapChain() : pimpl_(std::make_unique<Impl>()) {}
MetalSwapChain::~MetalSwapChain() = default;
auto MetalSwapChain::current_back_buffer_index() const -> u32 { return 0; }
void MetalSwapChain::present() {}
void MetalSwapChain::resize(u32 w, u32 h) { pimpl_->width = w; pimpl_->height = h; }
auto MetalSwapChain::width() const -> u32 { return pimpl_->width; }
auto MetalSwapChain::height() const -> u32 { return pimpl_->height; }

struct MetalBackendFactory::FactoryImpl {};

MetalBackendFactory::MetalBackendFactory() : factory_impl_(std::make_unique<FactoryImpl>()) {}
MetalBackendFactory::~MetalBackendFactory() = default;

auto MetalBackendFactory::create_device(const BackendCreateInfo& info) -> std::unique_ptr<IDevice> {
    (void)info;
    return std::make_unique<MetalDevice>();
}

auto MetalBackendFactory::create_queue(IDevice* device) -> std::unique_ptr<ICommandQueue> {
    (void)device;
    return std::make_unique<MetalCommandQueue>();
}

auto MetalBackendFactory::create_swapchain(IDevice* device, ICommandQueue* queue, const BackendCreateInfo& info) -> std::unique_ptr<ISwapChain> {
    (void)device;
    (void)queue;
    auto sc = std::make_unique<MetalSwapChain>();
    sc->resize(info.width, info.height);
    return sc;
}

auto MetalBackendFactory::backend_type() const noexcept -> Backend { return Backend::kMetal; }

#endif // __OBJC__

} // namespace okn::render

#endif // __APPLE__ && OKN_RENDER_ENABLE_METAL
