#pragma once

#include <okn/render/render_types.hpp>

struct ID3D12DescriptorHeap;
struct ID3D12Device5;

namespace okn::render {

enum class DescriptorHeapType : u32 { kCbvSrvUav = 0, kSampler = 1, kRtv = 2, kDsv = 3 };

class D3D12DescriptorHeap {
public:
    D3D12DescriptorHeap();
    ~D3D12DescriptorHeap();
    D3D12DescriptorHeap(D3D12DescriptorHeap&&) noexcept;
    D3D12DescriptorHeap& operator=(D3D12DescriptorHeap&&) noexcept;

    auto initialize(ID3D12Device5* d, DescriptorHeapType t, u32 c, bool sv) -> bool;
    void shutdown();
    [[nodiscard]] auto is_valid() const noexcept -> bool;
    [[nodiscard]] auto native() const -> ID3D12DescriptorHeap*;
    [[nodiscard]] auto cpu_handle(u32 i) const -> u64;
    [[nodiscard]] auto gpu_handle(u32 i) const -> u64;
    [[nodiscard]] auto increment_size() const -> u32;

private:
    ID3D12DescriptorHeap* heap_ = nullptr;
    u32 increment_size_ = 0;
    u64 cpu_start_ = 0;
    u64 gpu_start_ = 0;
};

} // namespace okn::render
