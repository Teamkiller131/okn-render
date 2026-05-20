#include <okn/render/queue/queue.hpp>
#include <okn/render/cmd/command_buffer.hpp>
#include <okn/render/device/device.hpp>

namespace okn::render {

D3D12CommandQueue::D3D12CommandQueue() = default;

D3D12CommandQueue::D3D12CommandQueue(D3D12Device& device) {
    D3D12_COMMAND_QUEUE_DESC desc{};
    desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    desc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    device.get_device()->CreateCommandQueue(&desc, IID_PPV_ARGS(&queue_));
    if (queue_) {
        device.get_device()->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_));
        fence_event_ = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    }
}

D3D12CommandQueue::~D3D12CommandQueue() {
    if (fence_event_) { CloseHandle(fence_event_); fence_event_ = nullptr; }
    if (fence_) { fence_->Release(); fence_ = nullptr; }
    if (queue_) { queue_->Release(); queue_ = nullptr; }
}

void D3D12CommandQueue::execute() {
    fence_value_++;
    if (queue_ && fence_) queue_->Signal(fence_, fence_value_);
}

void D3D12CommandQueue::wait_idle() {
    if (fence_ && fence_event_) {
        fence_->SetEventOnCompletion(fence_value_, fence_event_);
        WaitForSingleObject(fence_event_, INFINITE);
    }
}

auto D3D12CommandQueue::get_queue() -> ID3D12CommandQueue* { return queue_; }
auto D3D12CommandQueue::get_fence() -> ID3D12Fence* { return fence_; }
auto D3D12CommandQueue::signal() -> u64 { execute(); return fence_value_; }
void D3D12CommandQueue::wait_for_fence(u64 value) {
    if (fence_ && fence_event_) {
        fence_->SetEventOnCompletion(value, fence_event_);
        WaitForSingleObject(fence_event_, INFINITE);
    }
}

D3D12CommandList::D3D12CommandList() = default;

D3D12CommandList::D3D12CommandList(D3D12Device& device) {
    device.get_device()->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator_));
    if (allocator_) {
        device.get_device()->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator_, nullptr, IID_PPV_ARGS(&list_));
        if (list_) list_->Close();
    }
}

D3D12CommandList::~D3D12CommandList() {
    if (list_) { list_->Release(); list_ = nullptr; }
    if (allocator_) { allocator_->Release(); allocator_ = nullptr; }
}

auto D3D12CommandList::reset(ID3D12PipelineState* pso) -> void {
    if (allocator_) allocator_->Reset();
    if (list_) list_->Reset(allocator_, pso);
}

auto D3D12CommandList::close() -> void { if (list_) list_->Close(); }
auto D3D12CommandList::get_list() -> ID3D12GraphicsCommandList* { return list_; }
void D3D12CommandList::transition(ID3D12Resource* res, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after) {
    if (!list_ || !res) return;
    D3D12_RESOURCE_BARRIER bar{};
    bar.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    bar.Transition.pResource = res;
    bar.Transition.StateBefore = before;
    bar.Transition.StateAfter = after;
    bar.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    list_->ResourceBarrier(1, &bar);
}
void D3D12CommandList::clear_rtv(D3D12_CPU_DESCRIPTOR_HANDLE rtv, const f32 color[4]) {
    if (list_) list_->ClearRenderTargetView(rtv, color, 0, nullptr);
}
void D3D12CommandList::set_viewport(const Viewport& vp) {
    if (!list_) return;
    D3D12_VIEWPORT dvp{vp.x, vp.y, vp.w, vp.h, vp.min_depth, vp.max_depth};
    list_->RSSetViewports(1, &dvp);
}
void D3D12CommandList::set_scissor(const ScissorRect& sr) {
    if (!list_) return;
    D3D12_RECT dr{(LONG)sr.left, (LONG)sr.top, (LONG)sr.right, (LONG)sr.bottom};
    list_->RSSetScissorRects(1, &dr);
}

} // namespace okn::render
