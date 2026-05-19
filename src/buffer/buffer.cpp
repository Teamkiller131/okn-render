#include <okn/render/buffer/buffer.hpp>
#include <cstring>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3d12.h>
#endif
namespace okn::render {
D3D12Buffer::D3D12Buffer() = default;
D3D12Buffer::~D3D12Buffer() { shutdown(); }
auto D3D12Buffer::initialize(ID3D12Device5* device, usize size, BufferType type) -> bool {
#if defined(_WIN32)
    size_ = size; is_upload_ = (type == BufferType::kUpload || type == BufferType::kConstant);
    D3D12_HEAP_TYPE heap = is_upload_ ? D3D12_HEAP_TYPE_UPLOAD : D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_STATES state = is_upload_ ? D3D12_RESOURCE_STATE_GENERIC_READ : D3D12_RESOURCE_STATE_COMMON;
    D3D12_RESOURCE_DESC desc{}; desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; desc.Width = size; desc.Height = 1; desc.DepthOrArraySize = 1; desc.MipLevels = 1; desc.Format = DXGI_FORMAT_UNKNOWN; desc.SampleDesc.Count = 1; desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = heap;
    return SUCCEEDED(device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr, IID_PPV_ARGS(&buffer_)));
#else
    return false;
#endif
}
void D3D12Buffer::shutdown() { if (buffer_) { buffer_->Release(); buffer_ = nullptr; } }
auto D3D12Buffer::is_valid() const noexcept -> bool { return buffer_ != nullptr; }
auto D3D12Buffer::size() const -> usize { return size_; }
auto D3D12Buffer::resource() const -> ID3D12Resource* { return buffer_; }
auto D3D12Buffer::gpu_virtual_address() const -> u64 { return buffer_ ? buffer_->GetGPUVirtualAddress() : 0; }
auto D3D12Buffer::cpu_map(void** data) -> bool {
#if defined(_WIN32)
    if (mapped_data_) { *data = mapped_data_; return true; }
    return SUCCEEDED(buffer_->Map(0, nullptr, reinterpret_cast<void**>(&mapped_data_))) ? (*data = mapped_data_, true) : false;
#else
    return false;
#endif
}
void D3D12Buffer::cpu_unmap() { if (mapped_data_) { buffer_->Unmap(0, nullptr); mapped_data_ = nullptr; } }
ConstantBuffer::ConstantBuffer() = default;
ConstantBuffer::~ConstantBuffer() { shutdown(); }
ConstantBuffer::ConstantBuffer(ConstantBuffer&& o) noexcept : upload_buffer_(o.upload_buffer_), size_(o.size_), mapped_data_(o.mapped_data_) { o.upload_buffer_ = nullptr; o.mapped_data_ = nullptr; }
ConstantBuffer& ConstantBuffer::operator=(ConstantBuffer&& o) noexcept { if (this != &o) { shutdown(); upload_buffer_ = o.upload_buffer_; size_ = o.size_; mapped_data_ = o.mapped_data_; o.upload_buffer_ = nullptr; o.mapped_data_ = nullptr; } return *this; }
auto ConstantBuffer::initialize(ID3D12Device5* device, usize size) -> bool {
    size_ = (size + 255) & ~usize(255);
    D3D12Buffer tmp; if (!tmp.initialize(device, size_, BufferType::kUpload)) return false;
    upload_buffer_ = tmp.resource(); upload_buffer_->AddRef();
    return tmp.cpu_map(reinterpret_cast<void**>(&mapped_data_));
}
void ConstantBuffer::shutdown() { if (mapped_data_ && upload_buffer_) { upload_buffer_->Unmap(0, nullptr); mapped_data_ = nullptr; } if (upload_buffer_) { upload_buffer_->Release(); upload_buffer_ = nullptr; } }
auto ConstantBuffer::is_valid() const noexcept -> bool { return upload_buffer_ != nullptr; }
auto ConstantBuffer::update(const void* data, usize size) -> bool { if (!mapped_data_ || size > size_) return false; std::memcpy(mapped_data_, data, size); return true; }
auto ConstantBuffer::gpu_virtual_address() const -> u64 { return upload_buffer_ ? upload_buffer_->GetGPUVirtualAddress() : 0; }
auto ConstantBuffer::size() const -> usize { return size_; }
} // namespace okn::render