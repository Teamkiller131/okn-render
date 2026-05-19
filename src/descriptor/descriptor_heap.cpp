#include <okn/render/descriptor/descriptor_heap.hpp>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3d12.h>
#endif
namespace okn::render {
D3D12DescriptorHeap::D3D12DescriptorHeap()=default;D3D12DescriptorHeap::~D3D12DescriptorHeap(){shutdown();}
D3D12DescriptorHeap::D3D12DescriptorHeap(D3D12DescriptorHeap&& o) noexcept : heap_(o.heap_),increment_size_(o.increment_size_),cpu_start_(o.cpu_start_),gpu_start_(o.gpu_start_){o.heap_=nullptr;}
D3D12DescriptorHeap& D3D12DescriptorHeap::operator=(D3D12DescriptorHeap&& o) noexcept {if(this!=&o){shutdown();heap_=o.heap_;increment_size_=o.increment_size_;cpu_start_=o.cpu_start_;gpu_start_=o.gpu_start_;o.heap_=nullptr;}return*this;}
auto D3D12DescriptorHeap::initialize(ID3D12Device5* d,DescriptorHeapType t,u32 c,bool sv) -> bool {
#if defined(_WIN32)
    D3D12_DESCRIPTOR_HEAP_DESC desc{};switch(t){case DescriptorHeapType::kCbvSrvUav:desc.Type=D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;break;case DescriptorHeapType::kSampler:desc.Type=D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;break;case DescriptorHeapType::kRtv:desc.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;break;case DescriptorHeapType::kDsv:desc.Type=D3D12_DESCRIPTOR_HEAP_TYPE_DSV;break;}desc.NumDescriptors=c;desc.Flags=sv?D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE:D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    if(FAILED(d->CreateDescriptorHeap(&desc,IID_PPV_ARGS(&heap_))))return false;
    increment_size_=d->GetDescriptorHandleIncrementSize(desc.Type);
    cpu_start_=heap_->GetCPUDescriptorHandleForHeapStart().ptr;
    gpu_start_=sv?heap_->GetGPUDescriptorHandleForHeapStart().ptr:0;
    return true;
#else
    return false;
#endif
}
void D3D12DescriptorHeap::shutdown(){if(heap_){heap_->Release();heap_=nullptr;}}
auto D3D12DescriptorHeap::is_valid() const noexcept -> bool {return heap_!=nullptr;}
auto D3D12DescriptorHeap::native() const -> ID3D12DescriptorHeap* {return heap_;}
auto D3D12DescriptorHeap::cpu_handle(u32 i) const -> u64 {return cpu_start_+i*increment_size_;}
auto D3D12DescriptorHeap::gpu_handle(u32 i) const -> u64 {return gpu_start_+i*increment_size_;}
auto D3D12DescriptorHeap::increment_size() const -> u32 {return increment_size_;}
} // namespace okn::render