#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cmath>

static float g_ball_x=3.0f, g_ball_y=1.5f;
static auto px(float x)->LONG{return(LONG)((x+6)/12.0f*1280);}
static auto py(float y)->LONG{return(LONG)((4-y)/8.0f*720);}

static void draw_spring(HDC dc, float x1, float y1, float x2, float y2){
    float dx=x2-x1, dy=y2-y1;
    float len=sqrtf(dx*dx+dy*dy);
    if(len<0.01f)return;
    float ux=dx/len, uy=dy/len;     // tangent (direction)
    float nx=-uy, ny=ux;              // normal (perpendicular)
    int segs=60;                      // high segment count for smooth coil
    float amp=0.28f;                  // coil amplitude (tighter than before)
    float cycles=12.0f;               // number of zigzag waves
    // Layer 0: dark outline (4px) - shadow/depth
    HPEN p0=CreatePen(PS_SOLID,4,RGB(20,100,20));
    HPEN oldp=(HPEN)SelectObject(dc,p0);
    for(int i=0;i<=segs;i++){
        float t=i/(float)segs;
        float wave=sinf(t*3.14159265f*2.0f*cycles);
        float sx=x1+dx*t + nx*amp*wave;
        float sy=y1+dy*t + ny*amp*wave;
        if(i==0)MoveToEx(dc,px(sx),py(sy),0);
        else LineTo(dc,px(sx),py(sy));
    }
    SelectObject(dc,oldp);DeleteObject(p0);
    // Layer 1: mid-green (2px) - main coil body
    HPEN p1=CreatePen(PS_SOLID,2,RGB(40,160,40));
    SelectObject(dc,p1);
    for(int i=0;i<=segs;i++){
        float t=i/(float)segs;
        float wave=sinf(t*3.14159265f*2.0f*cycles);
        float sx=x1+dx*t + nx*amp*wave;
        float sy=y1+dy*t + ny*amp*wave;
        if(i==0)MoveToEx(dc,px(sx),py(sy),0);
        else LineTo(dc,px(sx),py(sy));
    }
    DeleteObject(p1);
    // Layer 2: bright highlight (1px) - gives 3D coil effect
    HPEN p2=CreatePen(PS_SOLID,1,RGB(80,240,80));
    SelectObject(dc,p2);
    for(int i=0;i<=segs;i++){
        float t=i/(float)segs;
        float wave=sinf(t*3.14159265f*2.0f*cycles);
        float sx=x1+dx*t + nx*amp*wave + nx*0.03f;
        float sy=y1+dy*t + ny*amp*wave + ny*0.03f;
        if(i==0)MoveToEx(dc,px(sx),py(sy),0);
        else LineTo(dc,px(sx),py(sy));
    }
    SelectObject(dc,oldp);DeleteObject(p2);
    // Attachment ring at ball end
    int rx=(int)(0.08f/12.0f*1280)+18;
    HPEN rp=CreatePen(PS_SOLID,2,RGB(50,190,50));
    SelectObject(dc,rp);
    SelectObject(dc,GetStockObject(NULL_BRUSH));
    Ellipse(dc,px(x2)-rx,py(y2)-rx,px(x2)+rx,py(y2)+rx);
    SelectObject(dc,oldp);DeleteObject(rp);
    SelectObject(dc,GetStockObject(DC_BRUSH));
}

static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
    if(m==WM_PAINT){
        PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);
        RECT cr;GetClientRect(h,&cr);
        // Background gradient: top darker, bottom slightly lighter
        HBRUSH bg=CreateSolidBrush(RGB(4,4,22));FillRect(dc,&cr,bg);DeleteObject(bg);
        // Ground line with subtle shadow
        HPEN gs=CreatePen(PS_SOLID,1,RGB(60,60,70));
        HPEN oldp=(HPEN)SelectObject(dc,gs);
        MoveToEx(dc,px(-6),py(-2.82f),0);LineTo(dc,px(6),py(-2.82f));
        DeleteObject(gs);
        HPEN gp=CreatePen(PS_SOLID,3,RGB(130,130,135));
        SelectObject(dc,gp);
        MoveToEx(dc,px(-6),py(-2.8f),0);LineTo(dc,px(6),py(-2.8f));
        SelectObject(dc,oldp);DeleteObject(gp);
        // Ceiling bar with 3D effect
        HPEN cb1=CreatePen(PS_SOLID,7,RGB(70,70,80));
        SelectObject(dc,cb1);MoveToEx(dc,px(-1.6f),py(3.22f),0);LineTo(dc,px(1.6f),py(3.22f));
        DeleteObject(cb1);
        HPEN cb2=CreatePen(PS_SOLID,5,RGB(110,110,120));
        SelectObject(dc,cb2);MoveToEx(dc,px(-1.5f),py(3.2f),0);LineTo(dc,px(1.5f),py(3.2f));
        DeleteObject(cb2);
        HPEN cb3=CreatePen(PS_SOLID,1,RGB(160,160,170));
        SelectObject(dc,cb3);MoveToEx(dc,px(-1.4f),py(3.18f),0);LineTo(dc,px(1.4f),py(3.18f));
        SelectObject(dc,oldp);DeleteObject(cb3);
        // Anchor ring
        HPEN arp=CreatePen(PS_SOLID,2,RGB(100,100,110)); oldp=(HPEN)SelectObject(dc,arp);
        HBRUSH arb=CreateSolidBrush(RGB(80,80,90)); HBRUSH oldb=(HBRUSH)SelectObject(dc,arb);
        int ar=8; Ellipse(dc,px(0)-ar,py(3.2f)-ar,px(0)+ar,py(3.2f)+ar);
        // Anchor highlight
        HBRUSH ahb=CreateSolidBrush(RGB(140,140,150)); SelectObject(dc,ahb);
        int ar2=4; Ellipse(dc,px(0)-ar2,py(3.18f)-ar2,px(0)+ar2,py(3.18f)+ar2);
        SelectObject(dc,oldp);SelectObject(dc,oldb);DeleteObject(arp);DeleteObject(arb);DeleteObject(ahb);
        // Spring
        draw_spring(dc, 0, 3.2f, g_ball_x, g_ball_y);
        // Ball with 3D shading
        float br=0.5f; int bpr=(int)(br/12.0f*1280);
        // Shadow
        HPEN bps=CreatePen(PS_SOLID,2,RGB(180,60,10)); oldp=(HPEN)SelectObject(dc,bps);
        HBRUSH bbs=CreateSolidBrush(RGB(200,70,15)); oldb=(HBRUSH)SelectObject(dc,bbs);
        Ellipse(dc,px(g_ball_x)-bpr+2,py(g_ball_y)-bpr+2,px(g_ball_x)+bpr+2,py(g_ball_y)+bpr+2);
        SelectObject(dc,oldp);SelectObject(dc,oldb);DeleteObject(bps);DeleteObject(bbs);
        // Main ball
        HPEN bp=CreatePen(PS_SOLID,2,RGB(255,120,30)); oldp=(HPEN)SelectObject(dc,bp);
        HBRUSH bb=CreateSolidBrush(RGB(255,100,30)); oldb=(HBRUSH)SelectObject(dc,bb);
        Ellipse(dc,px(g_ball_x)-bpr,py(g_ball_y)-bpr,px(g_ball_x)+bpr,py(g_ball_y)+bpr);
        // Highlight
        HBRUSH hb=CreateSolidBrush(RGB(255,160,80)); SelectObject(dc,hb);
        int hr=bpr/2; Ellipse(dc,px(g_ball_x)-hr-3,py(g_ball_y)-hr-3,px(g_ball_x)+hr-3,py(g_ball_y)+hr-3);
        SelectObject(dc,oldp);SelectObject(dc,oldb);DeleteObject(bp);DeleteObject(bb);DeleteObject(hb);
        EndPaint(h,&ps);return 0;
    }
    return DefWindowProcA(h,m,w,l);
}

int main(){
    AllocConsole();
    FILE* fout=nullptr;freopen_s(&fout,"CONOUT$","w",stdout);
    std::printf("=== OKN Spring Pendulum ===\n");
    std::printf("  Heavy ball (1kg) on long spring (2.5m rest)\n");
    std::printf("  Close window to exit\n\n");
    int W=1280,H=720;WNDCLASSA wc={};wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="PPGDI";RegisterClassA(&wc);
    HWND hwnd=CreateWindowA("PPGDI","OKN Spring | CLOSE TO EXIT",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,W,H,0,0,wc.hInstance,0);
    if(!hwnd){std::printf("ERR:CreateWindow failed %lu\n",GetLastError());return 1;}
    ShowWindow(hwnd,SW_SHOW);
    // Physics
    float ax=0, ay=3.2f;          // anchor
    float bx=1.5f, by=0.5f;       // ball start (offset for swing)
    float vx=0, vy=-1.5f;         // initial velocity
    float rest_len=2.5f;           // spring natural length (longer)
    float stiffness=35.0f;        // N/m (softer, allows visible stretch)
    float damping=0.15f;          // light damping
    float ball_r=0.5f;           // ball radius
    float ground=-2.5f;           // ground
    float ball_mass=1.0f;         // kg (heavier)
    MSG msg={};int f=0;
    auto clock_start=GetTickCount64();
    while(msg.message!=WM_QUIT){
        while(PeekMessageA(&msg,0,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}
        float dt=0.01f;
        float dx=ax-bx, dy=ay-by;
        float len=sqrtf(dx*dx+dy*dy);
        if(len>0.001f){
            float spring_f = stiffness * (len - rest_len);
            float fx = spring_f * dx/len;
            float fy = spring_f * dy/len - 9.81f * ball_mass;
            vx += (fx/ball_mass) * dt;
            vy += (fy/ball_mass) * dt;
            vx *= 1.0f - damping*dt;
            vy *= 1.0f - damping*dt;
        }
        bx += vx*dt; by += vy*dt;
        // Ground
        if(by - ball_r < ground){ by = ground + ball_r; vy = fabsf(vy)*0.35f; vx*=0.8f; }
        // Ceiling
        if(by + ball_r > ay){ by = ay - ball_r; vy = -fabsf(vy)*0.3f; }
        // Walls
        if(bx>5.5f||bx<-5.5f){ vx*=-0.6f; bx=bx>5.5f?5.5f:-5.5f; }
        g_ball_x=bx; g_ball_y=by;
        float ke=0.5f*ball_mass*(vx*vx+vy*vy);
        float pe=9.81f*ball_mass*by;
        float spring_e=0.5f*stiffness*(len-rest_len)*(len-rest_len);
        float te=ke+pe+spring_e;
        InvalidateRect(hwnd,0,FALSE);UpdateWindow(hwnd);
        auto t2=GetTickCount64();if(t2-clock_start>=1000){
            auto fps=f/((t2-clock_start)/1000.0f);
            char tb[256];snprintf(tb,sizeof(tb),"OKN Spring | pos=(%+.1f,%+.1f) len=%.1fm E=%dJ | FPS=%.0f",bx,by,len,(int)te,fps);
            SetWindowTextA(hwnd,tb);clock_start=t2;f=0;}
        if(f%50==0)std::printf("F%6d pos=(%+5.1f,%+5.1f) v=(%+5.1f,%+5.1f) len=%.2f E=%d\n",f,bx,by,vx,vy,len,(int)te);
        f++;Sleep(2);
    }
    std::printf("Done: %d frames\n",f);return 0;
}
