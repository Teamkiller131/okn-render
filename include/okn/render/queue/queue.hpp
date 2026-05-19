#pragma once
#include <okn/render/render_types.hpp>
#include <d3d12.h>
#include <windows.h>
namespace okn::render {
class D3D12Device;
class D3D12CommandQueue : public ICommandQueue {
public:
    D3D12CommandQueue();
    explicit D3D12CommandQueue(D3D12Device& device);
    ~D3D12CommandQueue() override;
    void execute() override;
    void wait_idle() override;
    auto get_queue() -> ID3D12CommandQueue*;
    auto get_fence() -> ID3D12Fence*;
    auto signal() -> u64;
    void wait_for_fence(u64 value);
private:
    ID3D12CommandQueue* queue_ = nullptr;
    ID3D12Fence* fence_ = nullptr;
    u64 fence_value_ = 0;
    HANDLE fence_event_ = nullptr;
};

} // namespace okn::render