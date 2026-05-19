#include <okn/render/backend/backend_d3d12.hpp>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;

namespace okn::render {
namespace {

auto create_d3d12_device(const BackendCreateInfo& info, ComPtr<ID3D12Device5>& device, ComPtr<IDXGIFactory7>& factory) -> bool;
auto create_d3d12_command_queue(ID3D12Device5* device, ComPtr<ID3D12CommandQueue>& queue, ComPtr<ID3D12Fence>& fence, u64& fence_value, HANDLE& fence_event) -> bool;
auto create_d3d12_swapchain(IDXGIFactory7* factory, ID3D12Device5* device, ID3D12CommandQueue* queue, const BackendCreateInfo& info,
                            ComPtr<IDXGISwapChain4>& swapchain, std::vector<ComPtr<ID3D12Resource>>& back_buffers,
                            u32& buffer_count, u32& width, u32& height, u32& current_index) -> bool;

} // anonymous namespace

class D3D12BackendDevice::Impl {
public:
    ComPtr<ID3D12Device5> device;
    ComPtr<IDXGIFactory7> factory;
    bool valid = false;
};

D3D12BackendDevice::D3D12BackendDevice() : pimpl_(std::make_unique<Impl>()) {}
D3D12BackendDevice::~D3D12BackendDevice() = default;

auto D3D12BackendDevice::is_valid() const noexcept -> bool {
    return pimpl_->valid;
}

class D3D12BackendQueue::Impl {
public:
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<ID3D12Fence> fence;
    u64 fence_value = 0;
    HANDLE fence_event = nullptr;
    bool valid = false;
};

D3D12BackendQueue::D3D12BackendQueue() : pimpl_(std::make_unique<Impl>()) {}
D3D12BackendQueue::~D3D12BackendQueue() {
    if (pimpl_->fence_event) {
        CloseHandle(pimpl_->fence_event);
    }
}

void D3D12BackendQueue::execute() {
    if (pimpl_->valid && pimpl_->queue) {
        pimpl_->queue->ExecuteCommandLists(0, nullptr);
    }
}

void D3D12BackendQueue::wait_idle() {
    if (!pimpl_->valid || !pimpl_->fence || !pimpl_->queue) return;
    ++pimpl_->fence_value;
    pimpl_->queue->Signal(pimpl_->fence.Get(), pimpl_->fence_value);
    if (pimpl_->fence->GetCompletedValue() < pimpl_->fence_value) {
        pimpl_->fence->SetEventOnCompletion(pimpl_->fence_value, pimpl_->fence_event);
        WaitForSingleObject(pimpl_->fence_event, INFINITE);
    }
}

class D3D12BackendSwapChain::Impl {
public:
    ComPtr<IDXGISwapChain4> swapchain;
    std::vector<ComPtr<ID3D12Resource>> back_buffers;
    u32 buffer_count = 0;
    u32 width = 0;
    u32 height = 0;
    u32 current_index = 0;
    bool valid = false;
};

D3D12BackendSwapChain::D3D12BackendSwapChain() : pimpl_(std::make_unique<Impl>()) {}
D3D12BackendSwapChain::~D3D12BackendSwapChain() = default;

auto D3D12BackendSwapChain::current_back_buffer_index() const -> u32 {
    return pimpl_->current_index;
}

void D3D12BackendSwapChain::present() {
    if (pimpl_->valid && pimpl_->swapchain) {
        pimpl_->swapchain->Present(1, 0);
        pimpl_->current_index = pimpl_->swapchain->GetCurrentBackBufferIndex();
    }
}

void D3D12BackendSwapChain::resize(u32 w, u32 h) {
    (void)w;
    (void)h;
}

auto D3D12BackendSwapChain::width() const -> u32 { return pimpl_->width; }
auto D3D12BackendSwapChain::height() const -> u32 { return pimpl_->height; }

D3D12BackendFactory::D3D12BackendFactory() = default;
D3D12BackendFactory::~D3D12BackendFactory() = default;

auto D3D12BackendFactory::create_device(const BackendCreateInfo& info) -> std::unique_ptr<IDevice> {
    auto dev = std::make_unique<D3D12BackendDevice>();
    dev->pimpl_->valid = create_d3d12_device(info, dev->pimpl_->device, dev->pimpl_->factory);
    if (!dev->pimpl_->valid) return nullptr;
    return dev;
}

auto D3D12BackendFactory::create_queue(IDevice* device) -> std::unique_ptr<ICommandQueue> {
    auto* d3d_dev = dynamic_cast<D3D12BackendDevice*>(device);
    if (!d3d_dev || !d3d_dev->is_valid()) return nullptr;
    auto q = std::make_unique<D3D12BackendQueue>();
    q->pimpl_->valid = create_d3d12_command_queue(d3d_dev->pimpl_->device.Get(), q->pimpl_->queue, q->pimpl_->fence, q->pimpl_->fence_value, q->pimpl_->fence_event);
    if (!q->pimpl_->valid) return nullptr;
    return q;
}

auto D3D12BackendFactory::create_swapchain(IDevice* device, ICommandQueue* queue, const BackendCreateInfo& info) -> std::unique_ptr<ISwapChain> {
    auto* d3d_dev = dynamic_cast<D3D12BackendDevice*>(device);
    auto* d3d_q = dynamic_cast<D3D12BackendQueue*>(queue);
    if (!d3d_dev || !d3d_q) return nullptr;
    auto sc = std::make_unique<D3D12BackendSwapChain>();
    sc->pimpl_->valid = create_d3d12_swapchain(d3d_dev->pimpl_->factory.Get(), d3d_dev->pimpl_->device.Get(),
                                                d3d_q->pimpl_->queue.Get(), info,
                                                sc->pimpl_->swapchain, sc->pimpl_->back_buffers,
                                                sc->pimpl_->buffer_count, sc->pimpl_->width, sc->pimpl_->height, sc->pimpl_->current_index);
    if (!sc->pimpl_->valid) return nullptr;
    return sc;
}

auto D3D12BackendFactory::backend_type() const noexcept -> Backend { return Backend::kD3D12; }

namespace {

auto create_d3d12_device(const BackendCreateInfo& info, ComPtr<ID3D12Device5>& device, ComPtr<IDXGIFactory7>& factory) -> bool {
    (void)info;
    HRESULT hr = CreateDXGIFactory2(DXGI_CREATE_FACTORY_DEBUG, IID_PPV_ARGS(&factory));
    if (FAILED(hr)) {
        hr = CreateDXGIFactory2(0, IID_PPV_ARGS(&factory));
    }
    if (FAILED(hr)) return false;

    ComPtr<IDXGIAdapter1> adapter;
    for (u32 i = 0; factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i) {
        DXGI_ADAPTER_DESC1 desc{};
        adapter->GetDesc1(&desc);
        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) {
            adapter.Reset();
            continue;
        }
        hr = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_1, IID_PPV_ARGS(&device));
        if (SUCCEEDED(hr)) break;
        adapter.Reset();
    }
    return device != nullptr;
}

auto create_d3d12_command_queue(ID3D12Device5* device, ComPtr<ID3D12CommandQueue>& queue, ComPtr<ID3D12Fence>& fence, u64& fence_value, HANDLE& fence_event) -> bool {
    D3D12_COMMAND_QUEUE_DESC desc{};
    desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    desc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    desc.NodeMask = 0;
    HRESULT hr = device->CreateCommandQueue(&desc, IID_PPV_ARGS(&queue));
    if (FAILED(hr)) return false;

    hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
    if (FAILED(hr)) return false;

    fence_value = 0;
    fence_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    return fence_event != nullptr;
}

auto create_d3d12_swapchain(IDXGIFactory7* factory, ID3D12Device5* device, ID3D12CommandQueue* queue, const BackendCreateInfo& info,
                            ComPtr<IDXGISwapChain4>& swapchain, std::vector<ComPtr<ID3D12Resource>>& back_buffers,
                            u32& buffer_count, u32& width, u32& height, u32& current_index) -> bool {
    (void)device;
    (void)back_buffers;
    u32 buf_count = info.buffer_count > 0 ? info.buffer_count : 2;
    HWND hwnd = static_cast<HWND>(info.window_handle);

    DXGI_SWAP_CHAIN_DESC1 swap_desc{};
    swap_desc.Width = info.width;
    swap_desc.Height = info.height;
    swap_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swap_desc.Stereo = FALSE;
    swap_desc.SampleDesc.Count = 1;
    swap_desc.SampleDesc.Quality = 0;
    swap_desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swap_desc.BufferCount = buf_count;
    swap_desc.Scaling = DXGI_SCALING_STRETCH;
    swap_desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swap_desc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
    swap_desc.Flags = 0;

    ComPtr<IDXGISwapChain1> swap1;
    HRESULT hr = factory->CreateSwapChainForHwnd(queue, hwnd, &swap_desc, nullptr, nullptr, &swap1);
    if (FAILED(hr)) return false;

    hr = swap1.As(&swapchain);
    if (FAILED(hr)) return false;

    factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);

    buffer_count = buf_count;
    width = info.width;
    height = info.height;
    current_index = swapchain->GetCurrentBackBufferIndex();
    return true;
}

} // anonymous namespace

} // namespace okn::render

#endif // _WIN32
