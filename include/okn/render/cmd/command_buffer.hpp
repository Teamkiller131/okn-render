#pragma once
#include <okn/render/render_types.hpp>
#include <d3d12.h>
namespace okn::render {
class D3D12Device;
class D3D12CommandList {
public:
    D3D12CommandList();
    explicit D3D12CommandList(D3D12Device& device);
    ~D3D12CommandList();
    auto reset(ID3D12PipelineState* pso = nullptr) -> void;
    auto close() -> void;
    auto get_list() -> ID3D12GraphicsCommandList*;
    void transition(ID3D12Resource* res, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after);
    void clear_rtv(D3D12_CPU_DESCRIPTOR_HANDLE rtv, const f32 color[4]);
    void set_viewport(const Viewport& vp);
    void set_scissor(const ScissorRect& sr);
private:
    ID3D12CommandAllocator* allocator_ = nullptr;
    ID3D12GraphicsCommandList* list_ = nullptr;
};

} // namespace okn::render