#pragma once
#include <okn/render/render_types.hpp>
#include <okn/render/device/device.hpp>
#include <okn/render/queue/queue.hpp>
#include <okn/render/cmd/command_buffer.hpp>
#include <okn/render/swapchain/swapchain.hpp>
#include <okn/render/sync/fence.hpp>
namespace okn::render {
class Renderer {
public:
    Renderer();
    ~Renderer();
    auto initialize(void* hwnd, u32 width = 1920, u32 height = 1080) -> bool;
    void shutdown();
    void render(float delta_time);
    [[nodiscard]] auto get_device() -> D3D12Device*;
private:
    D3D12Device device_;
    D3D12CommandQueue queue_;
    D3D12SwapChain swapchain_;
    D3D12CommandList cmd_list_;
    FrameSync frame_sync_;
    u32 width_ = 0;
    u32 height_ = 0;
};

} // namespace okn::render