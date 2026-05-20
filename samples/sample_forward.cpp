#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cmath>

static float g_bx=0,g_by=4,g_sy=0.5f;
static auto px(float x)->LONG{return(LONG)((x+6)/12.0f*1280);}
static auto py(float y)->LONG{return(LONG)((4-y)/8.0f*720);}

static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
    if(m==WM_PAINT){
        PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);
        RECT cr;GetClientRect(h,&cr);
        // Dark blue background
        HBRUSH bg=CreateSolidBrush(RGB(5,5,20));FillRect(dc,&cr,bg);DeleteObject(bg);
        // Ground
        HPEN gp=CreatePen(PS_SOLID,3,RGB(150,150,150));HPEN oldp=(HPEN)SelectObject(dc,gp);
        MoveToEx(dc,px(-6),py(-2.5f),0);LineTo(dc,px(6),py(-2.5f));SelectObject(dc,oldp);DeleteObject(gp);
        // Platform anchor
        HPEN pp=CreatePen(PS_SOLID,3,RGB(200,200,200));oldp=(HPEN)SelectObject(dc,pp);
        HBRUSH pb=CreateSolidBrush(RGB(180,180,180));HBRUSH oldb=(HBRUSH)SelectObject(dc,pb);
        int pr=8;Ellipse(dc,px(3)-pr,py(1)-pr,px(3)+pr,py(1)+pr);
        SelectObject(dc,oldp);SelectObject(dc,oldb);DeleteObject(pp);DeleteObject(pb);
        // Spring ball (green)
        HPEN sbp=CreatePen(PS_SOLID,3,RGB(80,220,80));oldp=(HPEN)SelectObject(dc,sbp);
        HBRUSH sbb=CreateSolidBrush(RGB(80,220,80));oldb=(HBRUSH)SelectObject(dc,sbb);
        int sr=(int)(0.35f/12.0f*1280);Ellipse(dc,px(g_bx)-sr,py(g_sy)-sr,px(g_bx)+sr,py(g_sy)+sr);
        SelectObject(dc,oldp);SelectObject(dc,oldb);DeleteObject(sbp);DeleteObject(sbb);
        // Main ball (orange)
        HPEN bp=CreatePen(PS_SOLID,3,RGB(255,100,30));oldp=(HPEN)SelectObject(dc,bp);
        HBRUSH bb=CreateSolidBrush(RGB(255,100,30));oldb=(HBRUSH)SelectObject(dc,bb);
        int br=(int)(0.5f/12.0f*1280);Ellipse(dc,px(g_bx)-br,py(g_by)-br,px(g_bx)+br,py(g_by)+br);
        SelectObject(dc,oldp);SelectObject(dc,oldb);DeleteObject(bp);DeleteObject(bb);
        // Spring line
        HPEN lp=CreatePen(PS_SOLID,2,RGB(60,200,60));oldp=(HPEN)SelectObject(dc,lp);
        MoveToEx(dc,px(3),py(1),0);
        for(int i=1;i<=12;i++){float t=i/12.0f;float sx=3+(g_bx-3)*t;float sy=1+(g_sy-1)*t+sinf(t*3.14159f*7)*0.5f;LineTo(dc,px(sx),py(sy));}
        SelectObject(dc,oldp);DeleteObject(lp);
        EndPaint(h,&ps);return 0;
    }
    return DefWindowProcA(h,m,w,l);
}
int main(){
    AllocConsole();
    FILE* fout=nullptr;freopen_s(&fout,"CONOUT$","w",stdout);
    std::printf("=== OKN Physics GDI Demo ===\n");
    int W=1280,H=720;WNDCLASSA wc={};wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="PPGDI";RegisterClassA(&wc);
    HWND hwnd=CreateWindowA("PPGDI","OKN Physics | BALL+SPRING+ENERGY [CLOSE TO EXIT]",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,W,H,0,0,wc.hInstance,0);
    if(!hwnd){std::printf("ERR:CreateWindow failed %lu\n",GetLastError());return 1;}
    ShowWindow(hwnd,SW_SHOW);
    float bx=0,by=4,bvx=1.5f,bvy=0,sy=0.5f,svy=0,srest=1.5f,sstiff=80;
    MSG msg={};int f=0;
    auto now=GetTickCount64();
    while(msg.message!=WM_QUIT){while(PeekMessageA(&msg,0,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}
    float dt=0.016f;bvy+=-9.81f*dt;by+=bvy*dt;bx+=bvx*dt;
    float dx=3-bx,dy2=1-sy,dst=sqrtf(dx*dx+dy2*dy2);if(dst>0.001f)svy+=sstiff*(dst-srest)*dy2/dst*dt/0.5f;
    svy+=-9.81f*dt;sy+=svy*dt;
    if(by-0.5f<-2.5f){by=-2.0f;bvy=fabsf(bvy)*0.5f;}if(sy-0.35f<-2.5f){sy=-2.0f;svy=fabsf(svy)*0.5f;}
    if(bx>6||bx<-6){bvx*=-1;bx=bx>6?6:-6;}
    g_bx=bx;g_by=by;g_sy=sy;
    float te=0.5f*(bvx*bvx+bvy*bvy)+9.81f*by+0.5f*0.5f*svy*svy+0.5f*9.81f*sy;
    InvalidateRect(hwnd,0,FALSE);UpdateWindow(hwnd);
    auto t2=GetTickCount64();if(t2-now>=1000){auto fps=f/((t2-now)/1000.0f);
        char tb[256];snprintf(tb,sizeof(tb),"OKN Physics | Ball(%.1f,%.1f) Spring(%.1f) E=%d | FPS=%.0f",bx,by,sy,(int)te,fps);
        SetWindowTextA(hwnd,tb);now=t2;f=0;}
    if(f%30==0)std::printf("F%5d Ball=(%5.1f,%5.1f) Sp=%.2f E=%.0f\n",f,bx,by,sy,te);
    f++;Sleep(2);}
    std::printf("OK:%df\n",f);return 0;}