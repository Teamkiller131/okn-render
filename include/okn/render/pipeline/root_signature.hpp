#pragma once

#include <okn/render/render_types.hpp>

struct ID3D12RootSignature;
struct ID3D12Device5;

namespace okn::render {

class D3D12RootSignature {
public:
    D3D12RootSignature();
    ~D3D12RootSignature();
    D3D12RootSignature(D3D12RootSignature&&) noexcept;
    D3D12RootSignature& operator=(D3D12RootSignature&&) noexcept;

    auto initialize(ID3D12Device5* d, const void* b, usize sz) -> bool;
    void shutdown();
    [[nodiscard]] auto is_valid() const noexcept -> bool;
    [[nodiscard]] auto native() const -> ID3D12RootSignature*;

private:
    ID3D12RootSignature* sig_ = nullptr;
};

} // namespace okn::render
