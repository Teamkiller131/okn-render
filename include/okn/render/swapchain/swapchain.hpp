#pragma once
#include <okn/render/render_types.hpp>
struct IDXGISwapChain4; struct ID3D12Resource;
struct ID3D12DescriptorHeap; struct ID3D12Device5;
struct ID3D12CommandQueue; struct IDXGIFactory7;
namespace okn::render {
class D3D12SwapChain {
public:
    D3D12SwapChain(); ~D3D12SwapChain();
    D3D12SwapChain(const D3D12SwapChain&) = delete;
    D3D12SwapChain& operator=(const D3D12SwapChain&) = delete;
    D3D12SwapChain(D3D12SwapChain&&) noexcept;
    D3D12SwapChain& operator=(D3D12SwapChain&&) noexcept;
    auto initialize(IDXGIFactory7* factory, ID3D12Device5* device,
                    ID3D12CommandQueue* queue, void* hwnd, u32 width, u32 height,
                    u32 buffer_count, ID3D12DescriptorHeap* rtv_heap) -> bool;
    void shutdown();
    [[nodiscard]] auto is_valid() const noexcept -> bool;
    [[nodiscard]] auto current_back_buffer_index() const -> u32;
    [[nodiscard]] auto width() const -> u32;
    [[nodiscard]] auto height() const -> u32;
    void present(bool vsync = true);
    void resize(u32 width, u32 height);
    [[nodiscard]] auto get_back_buffer(u32 index) const -> ID3D12Resource*;
    [[nodiscard]] auto native() const -> IDXGISwapChain4*;
private:
    IDXGISwapChain4* swapchain_ = nullptr;
    ID3D12Resource* back_buffers_[4]{};
    u32 buffer_count_ = 0;
    u32 width_ = 0;
    u32 height_ = 0;
};
} // namespace okn::render