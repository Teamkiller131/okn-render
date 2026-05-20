#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cmath>

static float g_ball_x=2.5f, g_ball_y=0.0f;
static auto px(float x)->LONG{return(LONG)((x+6)/12.0f*1280);}
static auto py(float y)->LONG{return(LONG)((4-y)/8.0f*720);}

static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
    if(m==WM_PAINT){
        PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);
        RECT cr;GetClientRect(h,&cr);
        HBRUSH bg=CreateSolidBrush(RGB(5,5,24));FillRect(dc,&cr,bg);DeleteObject(bg);
        // Ground
        HPEN gp=CreatePen(PS_SOLID,3,RGB(120,120,120));HPEN oldp=(HPEN)SelectObject(dc,gp);
        MoveToEx(dc,px(-6),py(-2.8f),0);LineTo(dc,px(6),py(-2.8f));
        SelectObject(dc,oldp);DeleteObject(gp);
        // Ceiling bar
        HPEN cb=CreatePen(PS_SOLID,5,RGB(100,100,110));
        SelectObject(dc,cb);MoveToEx(dc,px(-1.5f),py(3.2f),0);LineTo(dc,px(1.5f),py(3.2f));
        SelectObject(dc,oldp);DeleteObject(cb);
        // Anchor point (on the bar)
        HPEN ap=CreatePen(PS_SOLID,2,RGB(180,180,180));oldp=(HPEN)SelectObject(dc,ap);
        HBRUSH ab=CreateSolidBrush(RGB(220,220,220));HBRUSH oldb=(HBRUSH)SelectObject(dc,ab);
        int ar=10; Ellipse(dc,px(0)-ar,py(3.2f)-ar,px(0)+ar,py(3.2f)+ar);
        SelectObject(dc,oldp);SelectObject(dc,oldb);DeleteObject(ap);DeleteObject(ab);
        // Spring from anchor (0, 3.2) to ball (g_ball_x, g_ball_y)
        float ax=0, ay=3.2f;
        float dx=g_ball_x-ax, dy=g_ball_y-ay;
        float len=sqrtf(dx*dx+dy*dy);
        if(len>0.001f){
            float ux=dx/len, uy=dy/len;
            float nx=-uy, ny=ux; // perpendicular
            HPEN sp=CreatePen(PS_SOLID,3,RGB(40,180,40));
            SelectObject(dc,sp);
            int segs=16;
            float amp=0.4f; // zigzag amplitude in physics units
            for(int i=0;i<=segs;i++){
                float t=i/(float)segs;
                float sx=ax+dx*t + nx*amp*sinf(t*3.14159f*segs*0.6f);
                float sy2=ay+dy*t + ny*amp*sinf(t*3.14159f*segs*0.6f);
                if(i==0) MoveToEx(dc,px(sx),py(sy2),0);
                else LineTo(dc,px(sx),py(sy2));
            }
            SelectObject(dc,oldp);DeleteObject(sp);
        }
        // Ball attached to spring
        float br=0.45f; int bpr=(int)(br/12.0f*1280);
        // Ball glow
        HPEN bp=CreatePen(PS_SOLID,2,RGB(255,140,20)); oldp=(HPEN)SelectObject(dc,bp);
        HBRUSH bb=CreateSolidBrush(RGB(255,100,30)); oldb=(HBRUSH)SelectObject(dc,bb);
        Ellipse(dc,px(g_ball_x)-bpr,py(g_ball_y)-bpr,px(g_ball_x)+bpr,py(g_ball_y)+bpr);
        SelectObject(dc,oldp);SelectObject(dc,oldb);DeleteObject(bp);DeleteObject(bb);
        EndPaint(h,&ps);return 0;
    }
    return DefWindowProcA(h,m,w,l);
}

int main(){
    AllocConsole();
    FILE* fout=nullptr;freopen_s(&fout,"CONOUT$","w",stdout);
    std::printf("=== OKN Spring Pendulum ===\n");
    std::printf("  Anchor at (0, 3.2), ball on spring\n");
    std::printf("  Close window to exit\n\n");
    int W=1280,H=720;WNDCLASSA wc={};wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="PPGDI";RegisterClassA(&wc);
    HWND hwnd=CreateWindowA("PPGDI","OKN Spring Pendulum | CLOSE TO EXIT",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,W,H,0,0,wc.hInstance,0);
    if(!hwnd){std::printf("ERR:CreateWindow failed %lu\n",GetLastError());return 1;}
    ShowWindow(hwnd,SW_SHOW);
    // Physics state
    float ax=0, ay=3.2f;          // anchor
    float bx=3.0f, by=1.5f;       // ball position (start offset for visible swing)
    float vx=0, vy=-3.0f;         // ball velocity (gentle push to start swing)
    float rest_len=1.8f;           // spring natural length
    float stiffness=140;           // N/m
    float damping=0.25f;           // velocity damping (light: ~78% vel retained per sec)
    float ball_r=0.45f;           // ball radius
    float ground=-2.5f;           // ground level
    float ball_mass=0.5f;         // kg (for energy calc)
    MSG msg={};int f=0;
    auto clock_start=GetTickCount64();
    while(msg.message!=WM_QUIT){
        while(PeekMessageA(&msg,0,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}
        float dt=0.01f;  // 100 Hz physics
        // Spring force toward anchor
        float dx=ax-bx, dy=ay-by;
        float len=sqrtf(dx*dx+dy*dy);
        if(len>0.001f){
            float spring_f = stiffness * (len - rest_len);
            float fx = spring_f * dx/len;
            float fy = spring_f * dy/len;
            // Gravity
            fy += -9.81f * ball_mass;
            // Acceleration
            float ax2 = fx/ball_mass;
            float ay2 = fy/ball_mass;
            vx += ax2 * dt;
            vy += ay2 * dt;
            // Damping
            vx *= 1.0f - damping*dt;
            vy *= 1.0f - damping*dt;
        }
        bx += vx*dt; by += vy*dt;
        // Ground collision
        if(by - ball_r < ground){ by = ground + ball_r; vy = fabsf(vy)*0.35f; vx*=0.8f; }
        // Ceiling collision
        if(by + ball_r > ay){ by = ay - ball_r; vy = -fabsf(vy)*0.3f; }
        // Wall collision
        if(bx>5.5f||bx<-5.5f){ vx*=-0.6f; bx=bx>5.5f?5.5f:-5.5f; }
        g_ball_x=bx; g_ball_y=by;
        // Energy
        float ke=0.5f*ball_mass*(vx*vx+vy*vy);
        float pe=9.81f*ball_mass*by;
        float spring_e=0.5f*stiffness*(len-rest_len)*(len-rest_len);
        float te=ke+pe+spring_e;
        InvalidateRect(hwnd,0,FALSE);UpdateWindow(hwnd);
        auto t2=GetTickCount64();if(t2-clock_start>=1000){
            auto fps=f/((t2-clock_start)/1000.0f);
            char tb[256];snprintf(tb,sizeof(tb),"OKN Spring | pos=(%+.1f,%+.1f) len=%.1fm E=%dJ | FPS=%.0f",bx,by,len,(int)te,fps);
            SetWindowTextA(hwnd,tb);clock_start=t2;f=0;}
        if(f%50==0)std::printf("F%6d pos=(%+5.1f,%+5.1f) vel=(%+5.1f,%+5.1f) len=%.2f E=%d\n",f,bx,by,vx,vy,len,(int)te);
        f++;Sleep(2); // ~250 FPS render, 100 Hz physics (5 sub-steps could be improved)
    }
    std::printf("Done: %d frames\n",f);return 0;
}