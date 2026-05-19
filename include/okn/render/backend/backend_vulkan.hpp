#pragma once

#include <okn/render/backend/backend.hpp>
#include <memory>

#ifdef OKN_RENDER_ENABLE_VULKAN

namespace okn::render {

class VulkanDevice : public IDevice {
public:
    VulkanDevice();
    ~VulkanDevice() override;
    VulkanDevice(const VulkanDevice&) = delete;
    VulkanDevice& operator=(const VulkanDevice&) = delete;

    [[nodiscard]] auto is_valid() const noexcept -> bool override;

private:
    friend class VulkanBackendFactory;
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

class VulkanCommandQueue : public ICommandQueue {
public:
    VulkanCommandQueue();
    ~VulkanCommandQueue() override;
    VulkanCommandQueue(const VulkanCommandQueue&) = delete;
    VulkanCommandQueue& operator=(const VulkanCommandQueue&) = delete;

    void execute() override;
    void wait_idle() override;

private:
    friend class VulkanBackendFactory;
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

class VulkanSwapChain : public ISwapChain {
public:
    VulkanSwapChain();
    ~VulkanSwapChain() override;
    VulkanSwapChain(const VulkanSwapChain&) = delete;
    VulkanSwapChain& operator=(const VulkanSwapChain&) = delete;

    [[nodiscard]] auto current_back_buffer_index() const -> u32 override;
    void present() override;
    void resize(u32 w, u32 h) override;
    [[nodiscard]] auto width() const -> u32 override;
    [[nodiscard]] auto height() const -> u32 override;

private:
    friend class VulkanBackendFactory;
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

class VulkanBackendFactory : public IBackendFactory {
public:
    VulkanBackendFactory();
    ~VulkanBackendFactory() override;

    [[nodiscard]] auto create_device(const BackendCreateInfo& info) -> std::unique_ptr<IDevice> override;
    [[nodiscard]] auto create_queue(IDevice* device) -> std::unique_ptr<ICommandQueue> override;
    [[nodiscard]] auto create_swapchain(IDevice* device, ICommandQueue* queue, const BackendCreateInfo& info) -> std::unique_ptr<ISwapChain> override;
    [[nodiscard]] auto backend_type() const noexcept -> Backend override;

private:
    class FactoryImpl;
    std::unique_ptr<FactoryImpl> factory_impl_;
};

} // namespace okn::render

#endif // OKN_RENDER_ENABLE_VULKAN
