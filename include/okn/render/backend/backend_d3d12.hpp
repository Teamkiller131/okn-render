#pragma once

#include <okn/render/backend/backend.hpp>
#include <memory>

#ifdef _WIN32

namespace okn::render {

class D3D12BackendDevice : public IDevice {
public:
    D3D12BackendDevice();
    ~D3D12BackendDevice() override;
    D3D12BackendDevice(const D3D12BackendDevice&) = delete;
    D3D12BackendDevice& operator=(const D3D12BackendDevice&) = delete;

    [[nodiscard]] auto is_valid() const noexcept -> bool override;

private:
    friend class D3D12BackendFactory;
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

class D3D12BackendQueue : public ICommandQueue {
public:
    D3D12BackendQueue();
    ~D3D12BackendQueue() override;
    D3D12BackendQueue(const D3D12BackendQueue&) = delete;
    D3D12BackendQueue& operator=(const D3D12BackendQueue&) = delete;

    void execute() override;
    void wait_idle() override;

private:
    friend class D3D12BackendFactory;
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

class D3D12BackendSwapChain : public ISwapChain {
public:
    D3D12BackendSwapChain();
    ~D3D12BackendSwapChain() override;
    D3D12BackendSwapChain(const D3D12BackendSwapChain&) = delete;
    D3D12BackendSwapChain& operator=(const D3D12BackendSwapChain&) = delete;

    [[nodiscard]] auto current_back_buffer_index() const -> u32 override;
    void present() override;
    void resize(u32 w, u32 h) override;
    [[nodiscard]] auto width() const -> u32 override;
    [[nodiscard]] auto height() const -> u32 override;

private:
    friend class D3D12BackendFactory;
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

class D3D12BackendFactory : public IBackendFactory {
public:
    D3D12BackendFactory();
    ~D3D12BackendFactory() override;

    [[nodiscard]] auto create_device(const BackendCreateInfo& info) -> std::unique_ptr<IDevice> override;
    [[nodiscard]] auto create_queue(IDevice* device) -> std::unique_ptr<ICommandQueue> override;
    [[nodiscard]] auto create_swapchain(IDevice* device, ICommandQueue* queue, const BackendCreateInfo& info) -> std::unique_ptr<ISwapChain> override;
    [[nodiscard]] auto backend_type() const noexcept -> Backend override;
};

} // namespace okn::render

#endif // _WIN32
