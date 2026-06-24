#pragma once

#include <okn/render/backend/backend.hpp>
#include <memory>
#include <vector>

#ifdef _WIN32

namespace okn::render {

class D3D12BackendDevice : public IDevice {
public:
    D3D12BackendDevice();
    ~D3D12BackendDevice() override;
    D3D12BackendDevice(const D3D12BackendDevice&) = delete;
    D3D12BackendDevice& operator=(const D3D12BackendDevice&) = delete;

    [[nodiscard]] auto is_valid() const noexcept -> bool override;

    // Minimal real render path: clear an offscreen R8G8B8A8_UNORM target to
    // (r,g,b,a), copy it to a CPU-readable buffer, and return the un-padded RGBA
    // pixels (width*height*4 bytes). Records and executes real GPU work (command
    // allocator/list, RTV, resource barriers, clear, copy, fence) with no window
    // — proof the native D3D12 backend can render. False if the device is invalid
    // or any D3D12 call fails.
    [[nodiscard]] auto render_clear_readback(f32 r, f32 g, f32 b, f32 a,
                                             u32 width, u32 height,
                                             std::vector<u8>& out_rgba) -> bool;

    // Rasterizes a solid-color triangle (covering the center) over a black-cleared
    // background to an offscreen target and reads the pixels back. Exercises the
    // full draw path — a root signature, a PSO built from runtime-compiled HLSL, a
    // vertex buffer and DrawInstanced — proving the native backend draws geometry,
    // not just clears. The triangle is (r,g,b,a). False on any failure.
    [[nodiscard]] auto render_triangle_readback(f32 r, f32 g, f32 b, f32 a,
                                                u32 width, u32 height,
                                                std::vector<u8>& out_rgba) -> bool;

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
