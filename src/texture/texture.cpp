#include <okn/render/texture/texture.hpp>
#include <okn/render/render_types.hpp>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3d12.h>
#endif
namespace okn::render {
D3D12Texture::D3D12Texture()=default;D3D12Texture::~D3D12Texture(){shutdown();}
D3D12Texture::D3D12Texture(D3D12Texture&& o) noexcept : resource_(o.resource_),width_(o.width_),height_(o.height_),format_(o.format_),is_depth_(o.is_depth_){o.resource_=nullptr;}
D3D12Texture& D3D12Texture::operator=(D3D12Texture&& o) noexcept {if(this!=&o){shutdown();resource_=o.resource_;width_=o.width_;height_=o.height_;format_=o.format_;is_depth_=o.is_depth_;o.resource_=nullptr;}return*this;}
static DXGI_FORMAT to_dxgi(TextureFormat f){
    if(f==TextureFormat::kRGBA8_UNORM) return DXGI_FORMAT_R8G8B8A8_UNORM;
    if(f==TextureFormat::kRGBA16_FLOAT) return DXGI_FORMAT_R16G16B16A16_FLOAT;
    if(f==TextureFormat::kRGBA32_FLOAT) return DXGI_FORMAT_R32G32B32A32_FLOAT;
    if(f==TextureFormat::kD32_FLOAT) return DXGI_FORMAT_D32_FLOAT;
    return DXGI_FORMAT_UNKNOWN;
}
auto D3D12Texture::initialize(ID3D12Device5* d,u32 w,u32 h,TextureFormat fmt,bool rt,bool depth) -> bool {
#if defined(_WIN32)
    width_=w;height_=h;format_=fmt;is_depth_=depth;
    D3D12_RESOURCE_DESC desc{};desc.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;desc.Width=w;desc.Height=h;desc.DepthOrArraySize=1;desc.MipLevels=1;desc.Format=to_dxgi(fmt);desc.SampleDesc.Count=1;desc.Layout=D3D12_TEXTURE_LAYOUT_UNKNOWN;
    D3D12_RESOURCE_FLAGS flags=D3D12_RESOURCE_FLAG_NONE;D3D12_RESOURCE_STATES init=D3D12_RESOURCE_STATE_COMMON;
    if(depth){flags|=D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;init=D3D12_RESOURCE_STATE_DEPTH_WRITE;}else if(rt){flags|=D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;init=D3D12_RESOURCE_STATE_RENDER_TARGET;}
    desc.Flags=flags;
    D3D12_CLEAR_VALUE cv{};cv.Format=desc.Format;if(depth)cv.DepthStencil.Depth=1.0f;
    D3D12_HEAP_PROPERTIES hp{};hp.Type=D3D12_HEAP_TYPE_DEFAULT;
    return SUCCEEDED(d->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&desc,init,&cv,IID_PPV_ARGS(&resource_)));
#else
    return false;
#endif
}
void D3D12Texture::shutdown(){if(resource_){resource_->Release();resource_=nullptr;}}
auto D3D12Texture::is_valid() const noexcept -> bool {return resource_!=nullptr;}
auto D3D12Texture::resource() const -> ID3D12Resource* {return resource_;}
auto D3D12Texture::width() const -> u32 {return width_;}
auto D3D12Texture::height() const -> u32 {return height_;}
auto D3D12Texture::format() const -> TextureFormat {return format_;}
} // namespace okn::render