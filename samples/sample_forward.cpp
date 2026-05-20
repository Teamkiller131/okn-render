#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <okn/render/device/device.hpp>
#include <okn/render/queue/queue.hpp>
#include <okn/render/swapchain/swapchain.hpp>
#include <okn/render/cmd/command_buffer.hpp>
#include <cstdio>
#pragma comment(lib,"d3d12.lib")
#pragma comment(lib,"dxgi.lib")
#pragma comment(lib,"d3dcompiler.lib")
using namespace okn::render;
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_DESTROY){PostQuitMessage(0);return 0;}return DefWindowProcA(h,m,w,l);}
static const char* kVS=R"(float4 main(float3 p:POS):SV_POSITION{return float4(p,1);})";
static const char* kPS=R"(float4 main():SV_TARGET{return float4(1,0.3f,0.1f,1);})";
struct V2{float x,y;};
int main(){std::printf("PSO debug\n");fflush(stdout);
int W=800,H=600;WNDCLASSA wc={};wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="OKP";RegisterClassA(&wc);
HWND hwnd=CreateWindowA("OKP","OKN",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,W,H,0,0,wc.hInstance,0);
D3D12Device dev;dev.initialize(false);ID3D12Device5*dev5=dev.get_device();D3D12CommandQueue q(dev);
D3D12_DESCRIPTOR_HEAP_DESC rhd={};rhd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;rhd.NumDescriptors=3;
ID3D12DescriptorHeap*rh=0;dev5->CreateDescriptorHeap(&rhd,IID_PPV_ARGS(&rh));
D3D12SwapChain sc;sc.initialize(dev.get_factory(),dev5,q.get_queue(),hwnd,W,H,3,rh);
// Shaders
ID3DBlob*vsb=0,*psb=0,*err=0;UINT flags=D3DCOMPILE_OPTIMIZATION_LEVEL3;
D3DCompile(kVS,strlen(kVS),"vs",0,0,"main","vs_5_0",flags,0,&vsb,&err);if(err){std::printf("VS:%s\n",(char*)err->GetBufferPointer());return 1;}
D3DCompile(kPS,strlen(kPS),"ps",0,0,"main","ps_5_0",flags,0,&psb,&err);if(err){std::printf("PS:%s\n",(char*)err->GetBufferPointer());return 1;}
std::printf("VS:%zu PS:%zu bytes\n",vsb->GetBufferSize(),psb->GetBufferSize());fflush(stdout);
// Root sig (empty, no params)
D3D12_ROOT_SIGNATURE_DESC rsd={};rsd.NumParameters=0;rsd.Flags=D3D12_ROOT_SIGNATURE_FLAG_NONE;
ID3DBlob*sig=0;D3D12SerializeRootSignature(&rsd,D3D_ROOT_SIGNATURE_VERSION_1,&sig,&err);if(err){std::printf("Sig:%s\n",(char*)err->GetBufferPointer());return 1;}
ID3D12RootSignature*rs=0;dev5->CreateRootSignature(0,sig->GetBufferPointer(),sig->GetBufferSize(),IID_PPV_ARGS(&rs));sig->Release();
std::printf("Sig OK\n");fflush(stdout);
// Input layout
D3D12_INPUT_ELEMENT_DESC il[]={{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0}};
// PSO
D3D12_GRAPHICS_PIPELINE_STATE_DESC psd={};
psd.pRootSignature=rs;
psd.VS.BytecodeLength=vsb->GetBufferSize();psd.VS.pShaderBytecode=vsb->GetBufferPointer();
psd.PS.BytecodeLength=psb->GetBufferSize();psd.PS.pShaderBytecode=psb->GetBufferPointer();
psd.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;psd.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;
psd.BlendState.RenderTarget[0].RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
psd.DepthStencilState.DepthEnable=FALSE;psd.DepthStencilState.StencilEnable=FALSE;
psd.SampleMask=UINT_MAX;psd.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
psd.NumRenderTargets=1;psd.RTVFormats[0]=DXGI_FORMAT_R8G8B8A8_UNORM;psd.DSVFormat=DXGI_FORMAT_UNKNOWN;
psd.SampleDesc.Count=1;psd.InputLayout.NumElements=1;psd.InputLayout.pInputElementDescs=il;
ID3D12PipelineState*pso=0;
HRESULT hr=dev5->CreateGraphicsPipelineState(&psd,IID_PPV_ARGS(&pso));
std::printf("CreateGraphicsPipelineState: 0x%08X %s\n",hr,SUCCEEDED(hr)?"OK":"FAIL");fflush(stdout);
if(FAILED(hr)){
    // Try with ID3D12Device base interface
    ID3D12Device* base=0;dev5->QueryInterface(IID_PPV_ARGS(&base));
    hr=base->CreateGraphicsPipelineState(&psd,IID_PPV_ARGS(&pso));
    std::printf("Base device PSO: 0x%08X %s\n",hr,SUCCEEDED(hr)?"OK":"FAIL");
    base->Release();
}
if(!pso){std::printf("PSO failed\n");return 1;}
std::printf("PSO OK!\n");
pso->Release();rs->Release();rh->Release();vsb->Release();psb->Release();
return 0;}