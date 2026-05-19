#pragma once
#include <okn/render/render_types.hpp>
struct ID3D12Device5; struct IDXGIFactory7;
namespace okn::render {
class D3D12Device : public IDevice {
public:
    D3D12Device(); ~D3D12Device() override;
    auto initialize(bool enable_debug = true) -> bool;
    void shutdown();
    [[nodiscard]] auto is_valid() const noexcept -> bool override;
    [[nodiscard]] auto get_device() const -> ID3D12Device5*;
    [[nodiscard]] auto get_factory() const -> IDXGIFactory7*;
private:
    ID3D12Device5* device_ = nullptr;
    IDXGIFactory7* factory_ = nullptr;
};
} // namespace okn::render