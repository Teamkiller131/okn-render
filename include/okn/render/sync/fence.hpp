#pragma once
#include <okn/render/render_types.hpp>
struct ID3D12Fence; struct ID3D12Device5;
struct ID3D12CommandQueue; struct ID3D12GraphicsCommandList4;
struct IDXGISwapChain4;
namespace okn::render {
class D3D12CommandQueue;
class FrameSync {
public:
    FrameSync(); ~FrameSync();
    FrameSync(const FrameSync&) = delete;
    FrameSync& operator=(const FrameSync&) = delete;
    FrameSync(FrameSync&&) noexcept;
    FrameSync& operator=(FrameSync&&) noexcept;
    auto initialize(ID3D12Device5* device, u32 frame_count) -> bool;
    void shutdown();
    [[nodiscard]] auto is_valid() const noexcept -> bool;
    void begin_frame(D3D12CommandQueue& queue);
    void end_frame(D3D12CommandQueue& queue);
    [[nodiscard]] auto frame_index() const -> u64;
    [[nodiscard]] auto get_fence() const -> ID3D12Fence*;
private:
    ID3D12Fence* fence_ = nullptr;
    u64 fence_value_ = 0;
    u64 frame_index_ = 0;
    u64 fence_values_[4]{};
};
} // namespace okn::render