#pragma once

#include <okn/core/api/types.hpp>
#include <vector>

struct ID3D12Device;
struct ID3D12RootSignature;
struct D3D12_ROOT_PARAMETER;
struct D3D12_STATIC_SAMPLER_DESC;

namespace okn::render {

class D3D12RootSignature {
public:
    D3D12RootSignature();
    ~D3D12RootSignature();

    D3D12RootSignature(const D3D12RootSignature&) = delete;
    D3D12RootSignature& operator=(const D3D12RootSignature&) = delete;
    D3D12RootSignature(D3D12RootSignature&&) noexcept;
    D3D12RootSignature& operator=(D3D12RootSignature&&) noexcept;

    [[nodiscard]] auto create(ID3D12Device* device) -> bool;
    [[nodiscard]] auto get_signature() -> ID3D12RootSignature*;

    void set_standard_pbr_layout();

private:
    void release();

    ID3D12RootSignature* signature_ = nullptr;
    std::vector<D3D12_ROOT_PARAMETER> params_;
    std::vector<D3D12_STATIC_SAMPLER_DESC> static_samplers_;
};

} // namespace okn::render
