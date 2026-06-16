// ECS + Physics Integration Demo — stacked boxes & ball chain
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <cstdio>
#include <cmath>
#include <vector>
#include <unordered_map>

#include <memory>
#include <okn/physics/impl/physics_factory.hpp>
#include <okn/physics/dynamics/body.hpp>
#include <okn/physics/shapes/sphere.hpp>
#include <okn/physics/shapes/box.hpp>

using namespace okn::physics;
using okn::math::Vec3;

// ── GDI rendering with double buffer ────────────────────────
static HBITMAP g_bb = NULL; static int g_bw = 0, g_bh = 0;
static std::vector<std::pair<Vec3,float>> g_balls, g_boxes;
static std::vector<std::pair<Vec3,Vec3>> g_joints;
static std::unique_ptr<IPhysicsWorld> g_world;

static auto px(float x)->int{return(int)((x+6)/12.0f*800);}
static auto py(float y)->int{return(int)((6-y)/12.0f*600);}

static void render(HDC dc, int w, int h) {
    RECT cr={0,0,w,h}; HBRUSH bg=CreateSolidBrush(RGB(10,10,30));
    FillRect(dc,&cr,bg); DeleteObject(bg);
    HPEN oldp = nullptr; HBRUSH oldb = nullptr;
    // Ground
    HPEN gp=CreatePen(PS_SOLID,3,RGB(100,100,110));
    oldp=(HPEN)SelectObject(dc,gp);
    MoveToEx(dc,px(-6),py(-3.2f),0);LineTo(dc,px(6),py(-3.2f));
    DeleteObject(gp);
    // Boxes
    for(auto& bx:g_boxes){
        HPEN bp=CreatePen(PS_SOLID,2,RGB(200,150,80));
        HBRUSH bb=CreateSolidBrush(RGB(160,120,60));
        SelectObject(dc,bp);SelectObject(dc,bb);
        int rx=(int)(0.4f/12*800),ry=(int)(0.4f/12*600);
        int cx=px(bx.first.x),cy=py(bx.first.y);
        Rectangle(dc,cx-rx,cy-ry,cx+rx,cy+ry);
        DeleteObject(bp);DeleteObject(bb);
    }
    // Balls
    for(auto& bl:g_balls){
        HPEN bp=CreatePen(PS_SOLID,2,RGB(255,120,30));
        HBRUSH bb=CreateSolidBrush(RGB(255,80,20));
        SelectObject(dc,bp);SelectObject(dc,bb);
        int r=(int)(bl.second/12*800);
        Ellipse(dc,px(bl.first.x)-r,py(bl.first.y)-r,px(bl.first.x)+r,py(bl.first.y)+r);
        DeleteObject(bp);DeleteObject(bb);
    }
    // Joint lines
    for(auto& jt:g_joints){
        HPEN jp=CreatePen(PS_SOLID,1,RGB(80,200,80));
        SelectObject(dc,jp);
        MoveToEx(dc,px(jt.first.x),py(jt.first.y),0);
        LineTo(dc,px(jt.second.x),py(jt.second.y));
        DeleteObject(jp);
    }
    SelectObject(dc,oldp);SelectObject(dc,oldb);
}

static void build_scene(IPhysicsWorld& world);
static LRESULT CALLBACK wp(HWND hwnd, UINT m, WPARAM w, LPARAM l){
    if(m==WM_DESTROY){if(g_bb)DeleteObject(g_bb);PostQuitMessage(0);return 0;}
    if(m==WM_ERASEBKGND)return 1;
    if(m==WM_KEYDOWN){
        if(w=='R'||w=='r'){
            // Reset: rebuild the world from scratch.
            g_balls.clear();g_boxes.clear();g_joints.clear();
            g_world = make_jolt_physics_world();
            g_world->set_gravity({0,-9.81f,0});
            build_scene(*g_world);
        }
    }
    if(m==WM_PAINT){
        PAINTSTRUCT ps;HDC screen=BeginPaint(hwnd,&ps);
        RECT cr;GetClientRect(hwnd,&cr);
        int cw=cr.right-cr.left,ch=cr.bottom-cr.top;
        if(cw<=0||ch<=0){EndPaint(hwnd,&ps);return 0;}
        if(!g_bb||cw!=g_bw||ch!=g_bh){
            if(g_bb)DeleteObject(g_bb);
            HDC tmp=GetDC(hwnd);g_bb=CreateCompatibleBitmap(tmp,cw,ch);
            ReleaseDC(hwnd,tmp);g_bw=cw;g_bh=ch;
        }
        HDC mem=CreateCompatibleDC(screen);
        HBITMAP oldBmp=(HBITMAP)SelectObject(mem,g_bb);
        render(mem,cw,ch);
        BitBlt(screen,0,0,cw,ch,mem,0,0,SRCCOPY);
        SelectObject(mem,oldBmp);DeleteDC(mem);
        EndPaint(hwnd,&ps);return 0;
    }
    return DefWindowProcA(hwnd,m,w,l);
}

// ── Scene setup ─────────────────────────────────────────────
static std::vector<u32> g_body_ids;
static int sphere_timer = 0;
static int sphere_count = 0;

static void build_scene(IPhysicsWorld& world) {
    auto* ground = new Box({8, 0.5f, 1});
    RigidBody gb; gb.type=BodyType::kStatic; gb.position={0,-3.5f,0};
    float a10 = 10.0f * 3.14159f / 180.0f;
    gb.rotation = {0, 0, sinf(a10/2), cosf(a10/2)};
    gb.material.restitution=0.4f; gb.set_shape(ground);
    world.create_body(gb);
    for(int y=0;y<3;y++){for(int x=0;x<3;x++){
        auto* b=new Box({0.4f,0.4f,0.5f});
        RigidBody rb;
        rb.position={-1.0f+(float)x*1.0f,3.0f-(float)y*0.9f,0};
        rb.mass=0.5f;rb.inv_mass=2.0f;
        rb.material.restitution=0.0f;rb.material.friction=1.0f;
        rb.inertia_tensor=b->inertia_tensor(0.5f);
        rb.inv_inertia_tensor={1/rb.inertia_tensor.x,1/rb.inertia_tensor.y,1/rb.inertia_tensor.z};
        rb.ccd_enabled=true;rb.set_shape(b);
        u32 id=world.create_body(rb);g_body_ids.push_back(id);
    }}
}

// ── Collect render data ─────────────────────────────────────
static void collect(IPhysicsWorld& world) {
    g_balls.clear(); g_boxes.clear(); g_joints.clear();
    for (u32 i = 0; i < 200; i++) {
        auto* b = world.get_body(i);
        if (!b || !b->get_shape()) continue;
        auto* s = b->get_shape();
        auto st = static_cast<ShapeType>(s->type_id());
        if (st == ShapeType::kSphere) {
            auto* sp = static_cast<Sphere*>(s);
            g_balls.push_back(std::make_pair(b->position, sp->radius()));
        } else if (st == ShapeType::kBox) {
            g_boxes.push_back(std::make_pair(b->position, 0.0f));
        }
    }
}

// ── Main ────────────────────────────────────────────────────
int main() {
    AllocConsole(); FILE* fout=nullptr; freopen_s(&fout,"CONOUT$","w",stdout);
    std::printf("=== ECS+Physics Demo ===\n");
    std::printf("  Stacked boxes + ball chain + CCD drop\n");
    std::printf("  R = reset scene  |  close window to exit\n\n");

    g_world = make_jolt_physics_world();
    IPhysicsWorld& world = *g_world;
    world.set_gravity({0,-9.81f,0});
    build_scene(world);

    WNDCLASSA wc={}; wc.lpfnWndProc=wp; wc.hInstance=GetModuleHandleA(0);
    wc.lpszClassName="PHYSDEMO"; wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
    RegisterClassA(&wc);
    HWND hwnd=CreateWindowA("PHYSDEMO","OKN Physics Demo | R=reset | BODIES+JOINTS+CCD",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,800,600,0,0,wc.hInstance,0);
    ShowWindow(hwnd,SW_SHOW);

    static int frame_num = 0;
    MSG msg={}; int f=0;
    auto prev=GetTickCount64();
    while(msg.message!=WM_QUIT){
        while(PeekMessageA(&msg,0,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}
        auto now=GetTickCount64();
        float dt=(now-prev)/1000.0f; prev=now;
        if(dt>0.05f)dt=0.05f;
        float acc=0; while(acc<dt){world.step(0.005f);
            frame_num++;
            if (frame_num <= 5 || frame_num == 1999 || frame_num == 2000 || frame_num == 2001) {
                FILE* ff = fopen("C:\\Temp\\phys_step.log", "a");
                fprintf(ff, "FRAME_NUM_LOG: frame_num=%d\n", frame_num);
                fclose(ff);
            }
            { int sn = frame_num;
            if (sn == 200 || sn == 600 || sn == 1200 || sn == 2000 || sn == 3000 || sn == 4000 || sn == 6000) {
                FILE* flog = fopen("C:\\Temp\\phys_step.log", "a");
                fprintf(flog, "=== CHECKPOINT step=%d bodies=%zu ===\n", sn, world.body_count());
                for (u32 bi = 0; bi < (u32)g_body_ids.size(); bi++) {
                    auto* body = world.get_body(g_body_ids[bi]);
                    if (!body) continue;
                    auto p = body->position;
                    int asleep = body->asleep ? 1 : 0;
                    fprintf(flog, "  B%d pos(%+.4f,%+.4f,%+.4f) sleep=%d\n", bi+1, p.x, p.y, p.z, asleep);
                }
                fclose(flog);
            }}

            sphere_timer++;
            if (sphere_timer >= 200) {
                sphere_timer = 0;
                float vx = (sphere_count % 2 == 0 ? 1.0f : -1.0f) * (3.0f + (rand()%100)/25.0f);
                float vy = ((rand()%200) - 100) / 100.0f * 2.0f;
                float sx = (vx > 0) ? -5.0f : 5.0f;
                float sy = -2.5f + (rand()%350) / 100.0f;
                auto* sp = new Sphere(0.2f);
                RigidBody rb;
                rb.position = {sx, sy, 0};
                rb.linear_velocity = {vx, vy, 0};
                rb.mass = 0.3f; rb.inv_mass = 1.0f/0.3f;
                rb.material.restitution = 0.3f; rb.material.friction = 0.6f;
                rb.inertia_tensor = sp->inertia_tensor(0.3f);
                rb.inv_inertia_tensor = {1/rb.inertia_tensor.x, 1/rb.inertia_tensor.y, 1/rb.inertia_tensor.z};
                rb.ccd_enabled = true; rb.set_shape(sp);
                world.create_body(rb);
                sphere_count++;
            }
        acc+=0.005f;}
        collect(world);
        InvalidateRect(hwnd,0,FALSE);
        if (++f <= 3) {
            char fname[256]; snprintf(fname,sizeof(fname),"C:\\Temp\\phys_f%d.log",f);
            FILE* flog=fopen(fname,"w");
            fprintf(flog,"=== Frame %d diagnostic ===\n",f);
            fprintf(flog,"Bodies: %zu\n", world.body_count());
            for (u32 i=0;i<35;i++){
                auto*body=world.get_body(i);
                if(!body)continue;
                auto p=body->position; auto v=body->linear_velocity; auto w=body->angular_velocity;
                auto*sh=body->get_shape();
                const char*stype="?";
                if(sh){auto t=static_cast<ShapeType>(sh->type_id());
                    if(t==ShapeType::kBox)stype="Box";else if(t==ShapeType::kSphere)stype="Sph";else stype="oth";}
                float ke_t=0.5f*body->mass*(v.x*v.x+v.y*v.y+v.z*v.z);
                float ke_r=0.5f*(body->inertia_tensor.x*w.x*w.x+body->inertia_tensor.y*w.y*w.y+body->inertia_tensor.z*w.z*w.z);
                float Ix=body->inertia_tensor.x,Iy=body->inertia_tensor.y,Iz=body->inertia_tensor.z;
                fprintf(flog,"  B%2u[%s] pos(%+.2f,%+.2f,%+.2f) v(%+.2f,%+.2f,%+.2f) w(%+.2f,%+.2f,%+.2f) I(%.4f,%.4f,%.4f) KEt=%.2f KEr=%.2f type=%d\n",
                    i,stype,p.x,p.y,p.z,v.x,v.y,v.z,w.x,w.y,w.z,Ix,Iy,Iz,ke_t,ke_r,body->type==BodyType::kStatic?0:1);
            }
            float tot=world.compute_energy();
            fprintf(flog,"\nTotal Energy=%.1f (isnan=%d)\n",tot,(int)std::isnan(tot));
            fclose(flog);
        }
        if(++f%60==0) std::printf("F%6d E=%.0fJ bodies=%zu\n",f,world.compute_energy(),world.body_count());
    }
    std::printf("Done: %d frames\n",f);
    return 0;
}
