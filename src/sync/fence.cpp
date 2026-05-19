#include <okn/render/sync/fence.hpp>
#include <okn/render/queue/queue.hpp>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3d12.h>
#endif
namespace okn::render {
FrameSync::FrameSync() = default;
FrameSync::~FrameSync() { shutdown(); }
FrameSync::FrameSync(FrameSync&& o) noexcept : fence_(o.fence_), fence_value_(o.fence_value_), frame_index_(o.frame_index_) { for(int i=0;i<4;++i) fence_values_[i]=o.fence_values_[i]; o.fence_=nullptr; }
FrameSync& FrameSync::operator=(FrameSync&& o) noexcept { if(this!=&o){shutdown();fence_=o.fence_;fence_value_=o.fence_value_;frame_index_=o.frame_index_;for(int i=0;i<4;++i)fence_values_[i]=o.fence_values_[i];o.fence_=nullptr;}return*this;}
auto FrameSync::initialize(ID3D12Device5* device, u32) -> bool { return SUCCEEDED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_))); }
void FrameSync::shutdown() { if(fence_){fence_->Release();fence_=nullptr;} }
auto FrameSync::is_valid() const noexcept -> bool { return fence_ != nullptr; }
void FrameSync::begin_frame([[maybe_unused]] D3D12CommandQueue& queue) {
    u32 idx = frame_index_ % 4;
    if (fence_values_[idx] != 0 && fence_->GetCompletedValue() < fence_values_[idx]) { fence_->SetEventOnCompletion(fence_values_[idx], nullptr); }
}
void FrameSync::end_frame(D3D12CommandQueue& queue) {
    ++fence_value_; queue.get_queue()->Signal(fence_, fence_value_);
    fence_values_[frame_index_ % 4] = fence_value_; ++frame_index_;
}
auto FrameSync::frame_index() const -> u64 { return frame_index_; }
auto FrameSync::get_fence() const -> ID3D12Fence* { return fence_; }
} // namespace okn::render