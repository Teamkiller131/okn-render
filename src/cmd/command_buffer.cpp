#include <okn/render/cmd/command_buffer.hpp>

namespace okn::render {

D3D12CommandList::D3D12CommandList() = default;
D3D12CommandList::D3D12CommandList(D3D12Device& device) { (void)device; }
D3D12CommandList::~D3D12CommandList() = default;

auto D3D12CommandList::reset(ID3D12PipelineState* pso) -> void { (void)pso; }
auto D3D12CommandList::close() -> void {}
auto D3D12CommandList::get_list() -> ID3D12GraphicsCommandList* { return nullptr; }

void D3D12CommandList::transition(ID3D12Resource* res, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after) {
    (void)res; (void)before; (void)after;
}

void D3D12CommandList::clear_rtv(D3D12_CPU_DESCRIPTOR_HANDLE rtv, const f32 color[4]) {
    (void)rtv; (void)color;
}

void D3D12CommandList::set_viewport(const Viewport& vp) { (void)vp; }
void D3D12CommandList::set_scissor(const ScissorRect& sr) { (void)sr; }

} // namespace okn::render
