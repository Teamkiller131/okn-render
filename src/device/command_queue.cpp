#include <okn/render/queue/queue.hpp>
#include <okn/render/device/device.hpp>
#pragma comment(lib, "d3d12.lib")
namespace okn::render {
D3D12CommandQueue::D3D12CommandQueue() = default;
D3D12CommandQueue::D3D12CommandQueue(D3D12Device& device) {
    D3D12_COMMAND_QUEUE_DESC desc{};
    desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    desc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    device.get_device()->CreateCommandQueue(&desc, IID_PPV_ARGS(&queue_));
    device.get_device()->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_));
    fence_event_ = CreateEventEx(nullptr, nullptr, 0, EVENT_ALL_ACCESS);
}
D3D12CommandQueue::~D3D12CommandQueue() {
    wait_idle();
    if (fence_event_) { CloseHandle(fence_event_); fence_event_ = nullptr; }
    if (fence_) { fence_->Release(); fence_ = nullptr; }
    if (queue_) { queue_->Release(); queue_ = nullptr; }
}
void D3D12CommandQueue::execute() {}
void D3D12CommandQueue::wait_idle() { signal(); wait_for_fence(fence_value_); }
auto D3D12CommandQueue::signal() -> u64 { ++fence_value_; queue_->Signal(fence_, fence_value_); return fence_value_; }
void D3D12CommandQueue::wait_for_fence(u64 value) {
    if (fence_->GetCompletedValue() < value) { fence_->SetEventOnCompletion(value, fence_event_); WaitForSingleObject(fence_event_, INFINITE); }
}
auto D3D12CommandQueue::get_queue() -> ID3D12CommandQueue* { return queue_; }
auto D3D12CommandQueue::get_fence() -> ID3D12Fence* { return fence_; }
} // namespace okn::render
