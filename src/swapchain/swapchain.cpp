#include <okn/render/swapchain/swapchain.hpp>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3d12.h>
#include <dxgi1_6.h>
#endif
namespace okn::render {
D3D12SwapChain::D3D12SwapChain()=default; D3D12SwapChain::~D3D12SwapChain(){shutdown();}
D3D12SwapChain::D3D12SwapChain(D3D12SwapChain&& o) noexcept : swapchain_(o.swapchain_),buffer_count_(o.buffer_count_),width_(o.width_),height_(o.height_){for(u32 i=0;i<buffer_count_;++i){back_buffers_[i]=o.back_buffers_[i];o.back_buffers_[i]=nullptr;}o.swapchain_=nullptr;o.buffer_count_=0;}
D3D12SwapChain& D3D12SwapChain::operator=(D3D12SwapChain&& o) noexcept {if(this!=&o){shutdown();swapchain_=o.swapchain_;buffer_count_=o.buffer_count_;width_=o.width_;height_=o.height_;for(u32 i=0;i<buffer_count_;++i){back_buffers_[i]=o.back_buffers_[i];o.back_buffers_[i]=nullptr;}o.swapchain_=nullptr;o.buffer_count_=0;}return*this;}
auto D3D12SwapChain::initialize(IDXGIFactory7* f, ID3D12Device5* d, ID3D12CommandQueue* q, void* hwnd, u32 w, u32 h, u32 bc, ID3D12DescriptorHeap* rh) -> bool {
#if defined(_WIN32)
    width_=w;height_=h;buffer_count_=bc;
    DXGI_SWAP_CHAIN_DESC1 desc{};desc.Width=w;desc.Height=h;desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;desc.BufferCount=bc;desc.Scaling=DXGI_SCALING_STRETCH;desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;desc.Flags=DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
    IDXGISwapChain1* sc1=nullptr;
    if(FAILED(f->CreateSwapChainForHwnd(q,(HWND)hwnd,&desc,nullptr,nullptr,&sc1)))return false;
    sc1->QueryInterface(IID_PPV_ARGS(&swapchain_));sc1->Release();
    f->MakeWindowAssociation((HWND)hwnd,DXGI_MWA_NO_ALT_ENTER);
    u32 rtsz=d->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    D3D12_CPU_DESCRIPTOR_HANDLE rhh=rh->GetCPUDescriptorHandleForHeapStart();
    for(u32 i=0;i<bc;++i){swapchain_->GetBuffer(i,IID_PPV_ARGS(&back_buffers_[i]));D3D12_CPU_DESCRIPTOR_HANDLE hh;hh.ptr=rhh.ptr+i*rtsz;d->CreateRenderTargetView(back_buffers_[i],nullptr,hh);}
    return true;
#else
    return false;
#endif
}
void D3D12SwapChain::shutdown(){for(u32 i=0;i<buffer_count_;++i)if(back_buffers_[i]){back_buffers_[i]->Release();back_buffers_[i]=nullptr;}if(swapchain_){swapchain_->Release();swapchain_=nullptr;}buffer_count_=0;}
auto D3D12SwapChain::is_valid() const noexcept -> bool {return swapchain_!=nullptr;}
auto D3D12SwapChain::current_back_buffer_index() const -> u32 {return swapchain_->GetCurrentBackBufferIndex();}
auto D3D12SwapChain::width() const -> u32 {return width_;}
auto D3D12SwapChain::height() const -> u32 {return height_;}
void D3D12SwapChain::present(bool vsync){swapchain_->Present(vsync?1:0,0);}
void D3D12SwapChain::resize(u32 w,u32 h){for(u32 i=0;i<buffer_count_;++i)if(back_buffers_[i]){back_buffers_[i]->Release();back_buffers_[i]=nullptr;}width_=w;height_=h;swapchain_->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING);}
auto D3D12SwapChain::get_back_buffer(u32 i) const -> ID3D12Resource* {return i<buffer_count_?back_buffers_[i]:nullptr;}
auto D3D12SwapChain::native() const -> IDXGISwapChain4* {return swapchain_;}
} // namespace okn::render