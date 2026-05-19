#pragma once

#include <okn/render/render_types.hpp>

struct ID3D12PipelineState;
struct ID3D12RootSignature;
struct ID3D12Device5;

namespace okn::render {

class D3D12PipelineState {
public:
    D3D12PipelineState();
    ~D3D12PipelineState();
    D3D12PipelineState(D3D12PipelineState&&) noexcept;
    D3D12PipelineState& operator=(D3D12PipelineState&&) noexcept;

    auto initialize_graphics(ID3D12Device5* d, ID3D12RootSignature* rs, const void* vs, usize vssz,
                             const void* ps, usize pssz, u32 nrt, TextureFormat rtf, TextureFormat dsf) -> bool;
    auto initialize_compute(ID3D12Device5* d, ID3D12RootSignature* rs, const void* cs, usize cssz) -> bool;
    void shutdown();
    [[nodiscard]] auto is_valid() const noexcept -> bool;
    [[nodiscard]] auto native() const -> ID3D12PipelineState*;

private:
    ID3D12PipelineState* pso_ = nullptr;
};

} // namespace okn::render
