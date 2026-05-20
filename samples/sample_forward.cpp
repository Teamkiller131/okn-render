#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cmath>

// ── Global state ──────────────────────────────────────────────
static float g_ball_x=1.5f, g_ball_y=0.5f;
static HBITMAP g_backbuf=NULL;
static int g_bufW=0, g_bufH=0;

static auto px(float x)->LONG{return(LONG)((x+6)/12.0f*1280);}
static auto py(float y)->LONG{return(LONG)((4-y)/8.0f*720);}

// ── Spring rendering (to any DC) ──────────────────────────────
static void draw_spring(HDC dc, float x1, float y1, float x2, float y2){
    float dx=x2-x1, dy=y2-y1;
    float len=sqrtf(dx*dx+dy*dy);
    if(len<0.01f)return;
    float nx=-dy/len, ny=dx/len;       // normal
    int segs=60; float amp=0.28f; float cycles=12.0f;
    HPEN oldp;
    // Layer 0: dark outline 4px
    HPEN p0=CreatePen(PS_SOLID,4,RGB(20,100,20)); oldp=(HPEN)SelectObject(dc,p0);
    for(int i=0;i<=segs;i++){float t=i/(float)segs;float w=sinf(t*6.2831853f*cycles);
        float sx=x1+dx*t+nx*amp*w, sy=y1+dy*t+ny*amp*w;
        i==0?MoveToEx(dc,px(sx),py(sy),0):LineTo(dc,px(sx),py(sy));}
    SelectObject(dc,oldp);DeleteObject(p0);
    // Layer 1: mid 2px
    HPEN p1=CreatePen(PS_SOLID,2,RGB(40,160,40)); SelectObject(dc,p1);
    for(int i=0;i<=segs;i++){float t=i/(float)segs;float w=sinf(t*6.2831853f*cycles);
        float sx=x1+dx*t+nx*amp*w, sy=y1+dy*t+ny*amp*w;
        i==0?MoveToEx(dc,px(sx),py(sy),0):LineTo(dc,px(sx),py(sy));}
    DeleteObject(p1);
    // Layer 2: highlight 1px offset
    HPEN p2=CreatePen(PS_SOLID,1,RGB(80,240,80)); SelectObject(dc,p2);
    for(int i=0;i<=segs;i++){float t=i/(float)segs;float w=sinf(t*6.2831853f*cycles);
        float sx=x1+dx*t+nx*(amp*w+0.03f), sy=y1+dy*t+ny*(amp*w+0.03f);
        i==0?MoveToEx(dc,px(sx),py(sy),0):LineTo(dc,px(sx),py(sy));}
    SelectObject(dc,oldp);DeleteObject(p2);
    // Attachment ring at ball end
    HPEN rp=CreatePen(PS_SOLID,2,RGB(50,190,50)); SelectObject(dc,rp);
    SelectObject(dc,GetStockObject(NULL_BRUSH));
    int rx=(int)(0.08f/12.0f*1280)+18;
    Ellipse(dc,px(x2)-rx,py(y2)-rx,px(x2)+rx,py(y2)+rx);
    SelectObject(dc,oldp);DeleteObject(rp);SelectObject(dc,GetStockObject(DC_BRUSH));
}

// ── Render entire scene to given DC ───────────────────────────
static void render_scene(HDC dc, int w, int h){
    (void)w;(void)h;
    // Background
    HBRUSH bg=CreateSolidBrush(RGB(4,4,22));RECT cr={0,0,w,h};FillRect(dc,&cr,bg);DeleteObject(bg);
    HPEN oldp;
    // Ground: shadow + main line
    HPEN gs=CreatePen(PS_SOLID,1,RGB(60,60,70)); oldp=(HPEN)SelectObject(dc,gs);
    MoveToEx(dc,px(-6),py(-2.82f),0);LineTo(dc,px(6),py(-2.82f));DeleteObject(gs);
    HPEN gp=CreatePen(PS_SOLID,3,RGB(130,130,135)); SelectObject(dc,gp);
    MoveToEx(dc,px(-6),py(-2.8f),0);LineTo(dc,px(6),py(-2.8f));
    SelectObject(dc,oldp);DeleteObject(gp);
    // Ceiling bar 3-layer
    HPEN cb=CreatePen(PS_SOLID,7,RGB(70,70,80));SelectObject(dc,cb);
    MoveToEx(dc,px(-1.6f),py(3.22f),0);LineTo(dc,px(1.6f),py(3.22f));DeleteObject(cb);
    cb=CreatePen(PS_SOLID,5,RGB(110,110,120));SelectObject(dc,cb);
    MoveToEx(dc,px(-1.5f),py(3.2f),0);LineTo(dc,px(1.5f),py(3.2f));DeleteObject(cb);
    cb=CreatePen(PS_SOLID,1,RGB(160,160,170));SelectObject(dc,cb);
    MoveToEx(dc,px(-1.4f),py(3.18f),0);LineTo(dc,px(1.4f),py(3.18f));
    SelectObject(dc,oldp);DeleteObject(cb);
    // Anchor
    HPEN arp=CreatePen(PS_SOLID,2,RGB(100,100,110)); oldp=(HPEN)SelectObject(dc,arp);
    HBRUSH arb=CreateSolidBrush(RGB(80,80,90)); HBRUSH oldb=(HBRUSH)SelectObject(dc,arb);
    int ar=8;Ellipse(dc,px(0)-ar,py(3.2f)-ar,px(0)+ar,py(3.2f)+ar);
    HBRUSH ahb=CreateSolidBrush(RGB(140,140,150));SelectObject(dc,ahb);
    int ar2=4;Ellipse(dc,px(0)-ar2,py(3.18f)-ar2,px(0)+ar2,py(3.18f)+ar2);
    SelectObject(dc,oldp);SelectObject(dc,oldb);DeleteObject(arp);DeleteObject(arb);DeleteObject(ahb);
    // Spring
    draw_spring(dc,0,3.2f,g_ball_x,g_ball_y);
    // Ball with shadow + main + highlight
    float br=0.5f;int bpr=(int)(br/12.0f*1280);
    HPEN bps=CreatePen(PS_SOLID,2,RGB(180,60,10)); oldp=(HPEN)SelectObject(dc,bps);
    HBRUSH bbs=CreateSolidBrush(RGB(200,70,15)); oldb=(HBRUSH)SelectObject(dc,bbs);
    Ellipse(dc,px(g_ball_x)-bpr+2,py(g_ball_y)-bpr+2,px(g_ball_x)+bpr+2,py(g_ball_y)+bpr+2);
    SelectObject(dc,oldp);SelectObject(dc,oldb);DeleteObject(bps);DeleteObject(bbs);
    HPEN bp=CreatePen(PS_SOLID,2,RGB(255,120,30)); oldp=(HPEN)SelectObject(dc,bp);
    HBRUSH bb=CreateSolidBrush(RGB(255,100,30)); oldb=(HBRUSH)SelectObject(dc,bb);
    Ellipse(dc,px(g_ball_x)-bpr,py(g_ball_y)-bpr,px(g_ball_x)+bpr,py(g_ball_y)+bpr);
    HBRUSH hb=CreateSolidBrush(RGB(255,160,80));SelectObject(dc,hb);
    int hr=bpr/2;Ellipse(dc,px(g_ball_x)-hr-3,py(g_ball_y)-hr-3,px(g_ball_x)+hr-3,py(g_ball_y)+hr-3);
    SelectObject(dc,oldp);SelectObject(dc,oldb);DeleteObject(bp);DeleteObject(bb);DeleteObject(hb);
}

// ── Window procedure with double buffering ────────────────────
static LRESULT CALLBACK wp(HWND hwnd,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_DESTROY:
        if(g_backbuf){DeleteObject(g_backbuf);g_backbuf=NULL;}
        PostQuitMessage(0);return 0;
    case WM_ERASEBKGND:
        return 1; // suppress background erase flicker
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC screen=BeginPaint(hwnd,&ps);
        RECT cr;GetClientRect(hwnd,&cr);int cw=cr.right-cr.left,ch=cr.bottom-cr.top;
        if(cw<=0||ch<=0){EndPaint(hwnd,&ps);return 0;}
        // Recreate back buffer if size changed
        if(!g_backbuf||cw!=g_bufW||ch!=g_bufH){
            if(g_backbuf)DeleteObject(g_backbuf);
            HDC tmp=GetDC(hwnd);
            g_backbuf=CreateCompatibleBitmap(tmp,cw,ch);
            ReleaseDC(hwnd,tmp);
            g_bufW=cw;g_bufH=ch;
        }
        // Draw to back buffer
        HDC mem=CreateCompatibleDC(screen);
        HBITMAP oldBmp=(HBITMAP)SelectObject(mem,g_backbuf);
        render_scene(mem,cw,ch);
        // Blit to screen in one shot — no flicker
        BitBlt(screen,0,0,cw,ch,mem,0,0,SRCCOPY);
        SelectObject(mem,oldBmp);
        DeleteDC(mem);
        EndPaint(hwnd,&ps);return 0;
    }}
    return DefWindowProcA(hwnd,m,w,l);
}

// ── Main ──────────────────────────────────────────────────────
int main(){
    AllocConsole();
    FILE* fout=nullptr;freopen_s(&fout,"CONOUT$","w",stdout);
    std::printf("=== OKN Spring Pendulum ===\n  Double-buffered GDI | real-time physics\n\n");
    // Window
    WNDCLASSA wc={};wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandleA(0);
    wc.lpszClassName="PPGDI";wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
    RegisterClassA(&wc);
    HWND hwnd=CreateWindowA("PPGDI","OKN Spring | CLOSE TO EXIT",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,720,0,0,wc.hInstance,0);
    if(!hwnd){std::printf("ERR:CreateWindow failed %lu\n",GetLastError());return 1;}
    ShowWindow(hwnd,SW_SHOW);
    // Physics state
    float ax=0,ay=3.2f;           // anchor
    float bx=2.0f,by=1.0f;       // ball start
    float vx=1.0f,vy=-2.0f;      // initial velocity (right + down = nice arc)
    float rest_len=2.5f;          // spring natural length
    float stiffness=20.0f;       // N/m (soft: 0.49m stretch at equilibrium)
    float damping=0.05f;         // very light (95% vel/sec retained)
    float ball_r=0.5f, ground=-2.5f, ball_mass=1.0f;
    MSG msg={};int f=0;
    auto prev_tick=GetTickCount64();
    auto fps_clock=GetTickCount64();
    int fps_frames=0;
    float accum=0;
    while(msg.message!=WM_QUIT){
        while(PeekMessageA(&msg,0,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}
        // Real-time physics
        auto now_tick=GetTickCount64();
        float real_dt=(now_tick-prev_tick)/1000.0f;
        prev_tick=now_tick;
        if(real_dt>0.05f)real_dt=0.05f; // cap
        accum+=real_dt;
        int steps=0;
        while(accum>=0.005f && steps<10){
            accum-=0.005f;steps++;
            float dt=0.005f;
            float dx=ax-bx, dy=ay-by;
            float len=sqrtf(dx*dx+dy*dy);
            if(len>0.001f){
                float sf=stiffness*(len-rest_len);
                float fx=sf*dx/len, fy=sf*dy/len - 9.81f*ball_mass;
                vx+=(fx/ball_mass)*dt; vy+=(fy/ball_mass)*dt;
                vx*=1.0f-damping*dt;  vy*=1.0f-damping*dt;
            }
            bx+=vx*dt; by+=vy*dt;
            if(by-ball_r<ground){by=ground+ball_r;vy=fabsf(vy)*0.35f;vx*=0.8f;}
            if(by+ball_r>ay){by=ay-ball_r;vy=-fabsf(vy)*0.3f;}
            if(bx>5.5f||bx<-5.5f){vx*=-0.6f;bx=bx>5.5f?5.5f:-5.5f;}
        }
        g_ball_x=bx;g_ball_y=by;
        // Render
        InvalidateRect(hwnd,0,FALSE);
        // FPS / title
        fps_frames++;
        auto t2=GetTickCount64();
        if(t2-fps_clock>=1000){
            float fps=fps_frames/((t2-fps_clock)/1000.0f);
            float len2=sqrtf((ax-bx)*(ax-bx)+(ay-by)*(ay-by));
            float ke=0.5f*ball_mass*(vx*vx+vy*vy);
            float pe=9.81f*ball_mass*by;
            float se=0.5f*stiffness*(len2-rest_len)*(len2-rest_len);
            char tb[256];snprintf(tb,sizeof(tb),"OKN Spring | pos=(%+.1f,%+.1f) L=%.1fm E=%dJ | FPS=%.0f physics=%.0fHz",
                bx,by,len2,(int)(ke+pe+se),fps,steps/(real_dt>0?real_dt:0.016f));
            SetWindowTextA(hwnd,tb);fps_clock=t2;fps_frames=0;
        }
        if(f%50==0)std::printf("F%6d pos=(%+5.1f,%+5.1f) v=(%+5.1f,%+5.1f) steps=%d\n",f,bx,by,vx,vy,steps);
        f++;
    }
    std::printf("Done: %d frames\n",f);return 0;
}
