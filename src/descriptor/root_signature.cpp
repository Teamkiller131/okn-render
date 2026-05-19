#include <okn/render/descriptor/root_signature.hpp>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3d12.h>
#endif
namespace okn::render {
D3D12RootSignature::D3D12RootSignature()=default;D3D12RootSignature::~D3D12RootSignature(){shutdown();}
D3D12RootSignature::D3D12RootSignature(D3D12RootSignature&& o) noexcept : sig_(o.sig_){o.sig_=nullptr;}
D3D12RootSignature& D3D12RootSignature::operator=(D3D12RootSignature&& o) noexcept {if(this!=&o){shutdown();sig_=o.sig_;o.sig_=nullptr;}return*this;}
auto D3D12RootSignature::initialize(ID3D12Device5* d,const void* b,usize sz) -> bool {return SUCCEEDED(d->CreateRootSignature(0,b,sz,IID_PPV_ARGS(&sig_)));}
void D3D12RootSignature::shutdown(){if(sig_){sig_->Release();sig_=nullptr;}}
auto D3D12RootSignature::is_valid() const noexcept -> bool {return sig_!=nullptr;}
auto D3D12RootSignature::native() const -> ID3D12RootSignature* {return sig_;}
} // namespace okn::render