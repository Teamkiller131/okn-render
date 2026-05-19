#pragma once
#include <okn/render/render_types.hpp>
struct ID3D12Resource; struct ID3D12Device5;
namespace okn::render {
class D3D12Buffer : public IBuffer {
public:
    D3D12Buffer(); ~D3D12Buffer() override;
    auto initialize(ID3D12Device5* device, usize size, BufferType type) -> bool;
    void shutdown();
    [[nodiscard]] auto is_valid() const noexcept -> bool;
    [[nodiscard]] auto size() const -> usize override;
    [[nodiscard]] auto resource() const -> ID3D12Resource*;
    [[nodiscard]] auto gpu_virtual_address() const -> u64;
    auto cpu_map(void** data) -> bool;
    void cpu_unmap();
private:
    ID3D12Resource* buffer_ = nullptr;
    usize size_ = 0;
    bool is_upload_ = false;
    u8* mapped_data_ = nullptr;
};
class ConstantBuffer {
public:
    ConstantBuffer(); ~ConstantBuffer();
    ConstantBuffer(const ConstantBuffer&) = delete;
    ConstantBuffer& operator=(const ConstantBuffer&) = delete;
    ConstantBuffer(ConstantBuffer&&) noexcept;
    ConstantBuffer& operator=(ConstantBuffer&&) noexcept;
    auto initialize(ID3D12Device5* device, usize size) -> bool;
    void shutdown();
    [[nodiscard]] auto is_valid() const noexcept -> bool;
    auto update(const void* data, usize size) -> bool;
    [[nodiscard]] auto gpu_virtual_address() const -> u64;
    [[nodiscard]] auto size() const -> usize;
private:
    ID3D12Resource* upload_buffer_ = nullptr;
    usize size_ = 0;
    u8* mapped_data_ = nullptr;
};
} // namespace okn::render