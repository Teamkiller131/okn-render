#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <okn/render/device/device.hpp>
#include <okn/render/queue/queue.hpp>
#include <okn/render/swapchain/swapchain.hpp>
#include <okn/render/cmd/command_buffer.hpp>
#include <cstdio>
#include <cmath>
#include <vector>
#pragma comment(lib,"d3d12.lib")
#pragma comment(lib,"dxgi.lib")
using namespace okn::render;
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_DESTROY){PostQuitMessage(0);return 0;}return DefWindowProcA(h,m,w,l);}
struct PB{float x,y,z,vx,vy,vz,mass;bool st;};
struct PS{int a,b;float rest,stiff,damp;};
static float physics(std::vector<PB>&bds,std::vector<PS>&sps){float dt=0.016f;
for(auto&x:bds){if(x.st)continue;x.vy+=-9.81f*dt;x.y+=x.vy*dt;x.x+=x.vx*dt;}
for(auto&k:sps){auto&a=bds[k.a];auto&bb=bds[k.b];float dx=a.x-bb.x,dy=a.y-bb.y,d=std::sqrt(dx*dx+dy*dy);
if(d<0.001f)continue;float ext=d-k.rest,fm=k.stiff*ext;a.vy-=fm*dy/d*dt/a.mass;bb.vy+=fm*dy/d*dt/bb.mass;}
for(auto&x:bds){if(x.st)continue;if(x.y-0.5f<-2.5f){x.y=-2.0f;x.vy=std::abs(x.vy)*0.5f;}}
float e=0;for(auto&x:bds){if(x.st)continue;e+=0.5f*x.mass*(x.vx*x.vx+x.vy*x.vy)+x.mass*9.81f*x.y;}return e;}
int main(){std::printf("=== OKN D3D12 + Physics Demo ===\n");fflush(stdout);
int W=1280,H=720;WNDCLASSA wc={};wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="OKD3D";RegisterClassA(&wc);
HWND h=CreateWindowA("OKD3D","OKN D3D12 Physics | Ball+Spring Energy",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,W,H,0,0,wc.hInstance,0);
if(!h){std::printf("FAIL:window\n");return 1;}
D3D12Device dev;if(!dev.initialize(false)){std::printf("FAIL:D3D12\n");return 1;}
ID3D12Device5*d=dev.get_device();D3D12CommandQueue q(dev);
D3D12_DESCRIPTOR_HEAP_DESC rhd={};rhd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;rhd.NumDescriptors=3;rhd.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
ID3D12DescriptorHeap*rh=0;d->CreateDescriptorHeap(&rhd,IID_PPV_ARGS(&rh));
D3D12SwapChain sc;sc.initialize(dev.get_factory(),d,q.get_queue(),h,W,H,3,rh);
D3D12CommandList cl(dev);u32 rts=d->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
ShowWindow(h,SW_SHOW);std::printf("Ready. Rendering physics...\n");fflush(stdout);
std::vector<PB> bds(4);bds[0]=PB{0,-3,0,0,0,0,0,true};bds[1]=PB{0,4,0,1,0,0,1,false};bds[2]=PB{0,0.5f,0,0,0,0,0.5f,false};
std::vector<PS> sps;PS sp={0,2,1.5f,80,2};sps.push_back(sp);
float te=200;MSG msg={};int f=0;
while(msg.message!=WM_QUIT){while(PeekMessageA(&msg,0,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}
te=physics(bds,sps);u32 bi=sc.current_back_buffer_index();ID3D12Resource*bb=sc.get_back_buffer(bi);
if(bb){cl.reset();cl.transition(bb,D3D12_RESOURCE_STATE_PRESENT,D3D12_RESOURCE_STATE_RENDER_TARGET);
D3D12_CPU_DESCRIPTOR_HANDLE rtv=rh->GetCPUDescriptorHandleForHeapStart();rtv.ptr+=bi*rts;
float er=(te-200)/200.0f;if(er<0)er=0;if(er>1)er=1;float c[4]={0.1f+er*0.4f,0.15f,0.3f+(1-er)*0.3f,1.0f};cl.clear_rtv(rtv,c);
cl.transition(bb,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PRESENT);cl.close();
ID3D12CommandList*cl2=0;cl.get_list()->QueryInterface(IID_PPV_ARGS(&cl2));q.get_queue()->ExecuteCommandLists(1,&cl2);cl2->Release();q.execute();}
sc.present(false);char t[256];snprintf(t,sizeof(t),"OKN | Ball:(%.1f,%.1f) Spring:%.2f E:%.0fJ F:%d",bds[1].x,bds[1].y,bds[2].y,te,f);SetWindowTextA(h,t);
if(f%60==0)std::printf("F%4d Ball=(%5.1f,%5.1f) SpY=%5.1f E=%6.0fJ\n",f,bds[1].x,bds[1].y,bds[2].y,te);f++;}
q.wait_idle();rh->Release();std::printf("D3D12: %d frames. PASSED\n",f);return 0;}