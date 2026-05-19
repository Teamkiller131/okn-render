#pragma once

#include <okn/render/backend/backend.hpp>
#include <memory>

#if defined(__APPLE__) && defined(OKN_RENDER_ENABLE_METAL)

namespace okn::render {

class MetalDevice : public IDevice {
public:
    MetalDevice();
    ~MetalDevice() override;
    MetalDevice(const MetalDevice&) = delete;
    MetalDevice& operator=(const MetalDevice&) = delete;

    [[nodiscard]] auto is_valid() const noexcept -> bool override;

private:
    friend class MetalBackendFactory;
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

class MetalCommandQueue : public ICommandQueue {
public:
    MetalCommandQueue();
    ~MetalCommandQueue() override;
    MetalCommandQueue(const MetalCommandQueue&) = delete;
    MetalCommandQueue& operator=(const MetalCommandQueue&) = delete;

    void execute() override;
    void wait_idle() override;

private:
    friend class MetalBackendFactory;
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

class MetalSwapChain : public ISwapChain {
public:
    MetalSwapChain();
    ~MetalSwapChain() override;
    MetalSwapChain(const MetalSwapChain&) = delete;
    MetalSwapChain& operator=(const MetalSwapChain&) = delete;

    [[nodiscard]] auto current_back_buffer_index() const -> u32 override;
    void present() override;
    void resize(u32 w, u32 h) override;
    [[nodiscard]] auto width() const -> u32 override;
    [[nodiscard]] auto height() const -> u32 override;

private:
    friend class MetalBackendFactory;
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

class MetalBackendFactory : public IBackendFactory {
public:
    MetalBackendFactory();
    ~MetalBackendFactory() override;

    [[nodiscard]] auto create_device(const BackendCreateInfo& info) -> std::unique_ptr<IDevice> override;
    [[nodiscard]] auto create_queue(IDevice* device) -> std::unique_ptr<ICommandQueue> override;
    [[nodiscard]] auto create_swapchain(IDevice* device, ICommandQueue* queue, const BackendCreateInfo& info) -> std::unique_ptr<ISwapChain> override;
    [[nodiscard]] auto backend_type() const noexcept -> Backend override;

private:
    class FactoryImpl;
    std::unique_ptr<FactoryImpl> factory_impl_;
};

} // namespace okn::render

#endif // __APPLE__ && OKN_RENDER_ENABLE_METAL
