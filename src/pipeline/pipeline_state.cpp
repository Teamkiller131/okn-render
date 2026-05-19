#include <okn/render/pipeline/pipeline_state.hpp>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3d12.h>
#endif
namespace okn::render {
D3D12PipelineState::D3D12PipelineState()=default;D3D12PipelineState::~D3D12PipelineState(){shutdown();}
D3D12PipelineState::D3D12PipelineState(D3D12PipelineState&& o) noexcept : pso_(o.pso_){o.pso_=nullptr;}
D3D12PipelineState& D3D12PipelineState::operator=(D3D12PipelineState&& o) noexcept {if(this!=&o){shutdown();pso_=o.pso_;o.pso_=nullptr;}return*this;}
static DXGI_FORMAT to_fmt(TextureFormat f){switch(f){case TextureFormat::kRGBA8_UNORM:return DXGI_FORMAT_R8G8B8A8_UNORM;case TextureFormat::kRGBA16_FLOAT:return DXGI_FORMAT_R16G16B16A16_FLOAT;case TextureFormat::kD32_FLOAT:return DXGI_FORMAT_D32_FLOAT;default:return DXGI_FORMAT_UNKNOWN;}}
auto D3D12PipelineState::initialize_graphics(ID3D12Device5* d,ID3D12RootSignature* rs,const void* vs,usize vssz,const void* ps,usize pssz,u32 nrt,TextureFormat rtf,TextureFormat dsf) -> bool {
#if defined(_WIN32)
    D3D12_GRAPHICS_PIPELINE_STATE_DESC desc{};desc.pRootSignature=rs;
    desc.VS.pShaderBytecode=vs;desc.VS.BytecodeLength=vssz;desc.PS.pShaderBytecode=ps;desc.PS.BytecodeLength=pssz;
    desc.BlendState.AlphaToCoverageEnable=FALSE;desc.BlendState.IndependentBlendEnable=FALSE;
    for(u32 i=0;i<8;++i){desc.BlendState.RenderTarget[i].BlendEnable=FALSE;desc.BlendState.RenderTarget[i].SrcBlend=D3D12_BLEND_ONE;desc.BlendState.RenderTarget[i].DestBlend=D3D12_BLEND_ZERO;desc.BlendState.RenderTarget[i].BlendOp=D3D12_BLEND_OP_ADD;desc.BlendState.RenderTarget[i].SrcBlendAlpha=D3D12_BLEND_ONE;desc.BlendState.RenderTarget[i].DestBlendAlpha=D3D12_BLEND_ZERO;desc.BlendState.RenderTarget[i].BlendOpAlpha=D3D12_BLEND_OP_ADD;desc.BlendState.RenderTarget[i].RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;}
    desc.SampleMask=UINT_MAX;
    desc.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;desc.RasterizerState.CullMode=D3D12_CULL_MODE_BACK;desc.RasterizerState.DepthClipEnable=TRUE;
    desc.DepthStencilState.DepthEnable=TRUE;desc.DepthStencilState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ALL;desc.DepthStencilState.DepthFunc=D3D12_COMPARISON_FUNC_LESS;
    D3D12_INPUT_ELEMENT_DESC il[]={{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},{"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},{"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,24,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0}};
    desc.InputLayout.pInputElementDescs=il;desc.InputLayout.NumElements=3;
    desc.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    desc.NumRenderTargets=nrt;for(u32 i=0;i<nrt;++i)desc.RTVFormats[i]=to_fmt(rtf);
    desc.DSVFormat=to_fmt(dsf);desc.SampleDesc.Count=1;
    return SUCCEEDED(d->CreateGraphicsPipelineState(&desc,IID_PPV_ARGS(&pso_)));
#else
    return false;
#endif
}
auto D3D12PipelineState::initialize_compute(ID3D12Device5* d,ID3D12RootSignature* rs,const void* cs,usize cssz) -> bool {
#if defined(_WIN32)
    D3D12_COMPUTE_PIPELINE_STATE_DESC desc{};desc.pRootSignature=rs;desc.CS.pShaderBytecode=cs;desc.CS.BytecodeLength=cssz;
    return SUCCEEDED(d->CreateComputePipelineState(&desc,IID_PPV_ARGS(&pso_)));
#else
    return false;
#endif
}
void D3D12PipelineState::shutdown(){if(pso_){pso_->Release();pso_=nullptr;}}
auto D3D12PipelineState::is_valid() const noexcept -> bool {return pso_!=nullptr;}
auto D3D12PipelineState::native() const -> ID3D12PipelineState* {return pso_;}
} // namespace okn::render