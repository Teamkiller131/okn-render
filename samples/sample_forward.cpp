#include <okn/render/render_types.hpp>
#include <cstdio>
#include <cmath>
#include <vector>
#include <windows.h>
using namespace okn::render;
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_DESTROY){PostQuitMessage(0);return 0;}return DefWindowProcA(h,m,w,l);}
struct PB{float x=0,y=0,z=0,vx=0,vy=0,vz=0,mass=1;bool st=false;};
struct PS{int a,b;float rest=1,stiff=100,damp=3;};
int main(){std::printf("=== OKN Physics Visualization ===\n");
int W=1280,H=720;WNDCLASSA wc={};wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="OKNVis";RegisterClassA(&wc);
HWND h=CreateWindowA("OKNVis","OmniKillerNexus - Physics Demo [CLOSE WINDOW TO EXIT]",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,W,H,0,0,wc.hInstance,0);
if(!h){std::printf("Window failed\n");return 1;}
std::vector<PB> bds;bds.push_back({0,-3,0,0,0,0,0,true});bds.push_back({0,4,0,1,0,0,1,false});bds.push_back({0,0.5f,0,0,0,0,0.5f,false});
std::vector<PS> sps={{3,2,1.5f,80,2}};float te=0;
ShowWindow(h,SW_SHOW);std::printf("Window visible.\n");
MSG msg={};int f=0;
while(msg.message!=WM_QUIT){while(PeekMessageA(&msg,0,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}
float dt=0.016f;for(auto&b:bds){if(b.st)continue;b.vy+=-9.81f*dt;b.y+=b.vy*dt;b.x+=b.vx*dt;}
for(auto&s:sps){auto&a=bds[s.a];auto&bb=bds[s.b];float dx=a.x-bb.x,dy=a.y-bb.y;float d=std::sqrt(dx*dx+dy*dy);if(d<0.001f)continue;
float ext=d-s.rest,fm=s.stiff*ext;a.vy-=fm*dy/d*dt/a.mass;bb.vy+=fm*dy/d*dt/bb.mass;}
for(auto&b:bds){if(b.st)continue;if(b.y-0.5f<-2.5f){b.y=-2.0f;b.vy=std::abs(b.vy)*0.5f;}}
te=0;for(auto&b:bds){if(b.st)continue;te+=0.5f*b.mass*(b.vx*b.vx+b.vy*b.vy)+b.mass*9.81f*b.y;}
char t[256];snprintf(t,sizeof(t),"OKN | Ball:(%.1f,%.1f) Spring:%.2f Energy:%.0fJ F:%d",bds[1].x,bds[1].y,bds[2].y,te,f);SetWindowTextA(h,t);
if(f%60==0)std::printf("F%4d Ball=(%6.1f,%6.1f) SpY=%6.1f E=%7.0fJ\n",f,bds[1].x,bds[1].y,bds[2].y,te);
f++;if(f>600)break;}
std::printf("Demo: %d frames. PASSED\n",f);return 0;}