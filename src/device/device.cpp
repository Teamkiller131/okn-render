#include <okn/render/device/device.hpp>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3d12.h>
#include <dxgi1_6.h>
#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#endif
namespace okn::render {
D3D12Device::D3D12Device() = default;
D3D12Device::~D3D12Device() { shutdown(); }
auto D3D12Device::initialize(bool enable_debug) -> bool {
#if defined(_WIN32)
    if (enable_debug) { ID3D12Debug* dbg = nullptr; if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&dbg)))) { dbg->EnableDebugLayer(); dbg->Release(); } }
    u32 flags = enable_debug ? DXGI_CREATE_FACTORY_DEBUG : 0;
    if (FAILED(CreateDXGIFactory2(flags, IID_PPV_ARGS(&factory_)))) return false;
    IDXGIAdapter1* adapter = nullptr;
    for (u32 i = 0; factory_->EnumAdapterByGpuPreference(i, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter)) != DXGI_ERROR_NOT_FOUND; ++i) {
        DXGI_ADAPTER_DESC1 desc{}; adapter->GetDesc1(&desc);
        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) { adapter->Release(); adapter = nullptr; continue; }
        if (SUCCEEDED(D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device_)))) { adapter->Release(); break; }
        adapter->Release(); adapter = nullptr;
    }
    return device_ != nullptr;
#else
    return false;
#endif
}
void D3D12Device::shutdown() { if (device_) { device_->Release(); device_ = nullptr; } if (factory_) { factory_->Release(); factory_ = nullptr; } }
auto D3D12Device::is_valid() const noexcept -> bool { return device_ != nullptr; }
auto D3D12Device::get_device() const -> ID3D12Device5* { return device_; }
auto D3D12Device::get_factory() const -> IDXGIFactory7* { return factory_; }
} // namespace okn::render