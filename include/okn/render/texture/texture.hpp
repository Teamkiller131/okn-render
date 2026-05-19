#pragma once
#include <okn/render/render_types.hpp>
struct ID3D12Resource; struct ID3D12Device5;
namespace okn::render {
class D3D12Texture {
public:
    D3D12Texture(); ~D3D12Texture();
    D3D12Texture(const D3D12Texture&) = delete;
    D3D12Texture& operator=(const D3D12Texture&) = delete;
    D3D12Texture(D3D12Texture&&) noexcept;
    D3D12Texture& operator=(D3D12Texture&&) noexcept;
    auto initialize(ID3D12Device5* device, u32 width, u32 height, TextureFormat format,
                    bool is_render_target = false, bool is_depth = false) -> bool;
    void shutdown();
    [[nodiscard]] auto is_valid() const noexcept -> bool;
    [[nodiscard]] auto resource() const -> ID3D12Resource*;
    [[nodiscard]] auto width() const -> u32;
    [[nodiscard]] auto height() const -> u32;
    [[nodiscard]] auto format() const -> TextureFormat;
private:
    ID3D12Resource* resource_ = nullptr;
    u32 width_ = 0; u32 height_ = 0;
    TextureFormat format_{}; bool is_depth_ = false;
};
} // namespace okn::render