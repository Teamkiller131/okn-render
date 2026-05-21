// ECS + Physics Integration Demo — stacked boxes & ball chain
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cmath>
#include <vector>
#include <unordered_map>

#include <okn/physics/world.hpp>
#include <okn/physics/dynamics/body.hpp>
#include <okn/physics/shapes/sphere.hpp>
#include <okn/physics/shapes/box.hpp>
#include <okn/physics/joints/joint.hpp>

using namespace okn::physics;
using okn::math::Vec3;

// ── GDI rendering with double buffer ────────────────────────
static HBITMAP g_bb = NULL; static int g_bw = 0, g_bh = 0;
static std::vector<std::pair<Vec3,float>> g_balls, g_boxes;
static std::vector<std::pair<Vec3,Vec3>> g_joints;
static PhysicsWorld* g_world = nullptr;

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

static void build_scene(PhysicsWorld& world);
static LRESULT CALLBACK wp(HWND hwnd, UINT m, WPARAM w, LPARAM l){
    if(m==WM_DESTROY){if(g_bb)DeleteObject(g_bb);PostQuitMessage(0);return 0;}
    if(m==WM_ERASEBKGND)return 1;
    if(m==WM_KEYDOWN){
        if(w=='R'||w=='r'){
            // Reset: clear world, rebuild scene
            g_balls.clear();g_boxes.clear();g_joints.clear();
            *g_world = PhysicsWorld{};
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
static std::vector<Joint*> g_joint_ptrs;

static void build_scene(PhysicsWorld& world) {
    // Ground
    auto* ground = new Box({8,0.3f,1});
    RigidBody gb; gb.type=BodyType::kStatic; gb.position={0,-3.5f,0};
    gb.material.restitution=0.6f; gb.set_shape(ground);
    u32 gid = world.create_body(gb);
    std::printf("Ground: id=%u\n", gid);

    // Falling boxes in a tower
    for (int y = 0; y < 5; y++) {
        for (int x = -1; x <= 1; x++) {
            auto* b = new Box({0.4f,0.4f,0.5f});
            RigidBody rb;
            rb.position = {-2.0f + (float)x * 0.85f, 3.0f - (float)y * 0.9f, 0};
            rb.mass = 0.5f; rb.inv_mass = 2.0f;
            rb.material.restitution = 0.3f; rb.material.friction = 0.6f;
            rb.inertia_tensor = b->inertia_tensor(0.5f);
            rb.inv_inertia_tensor = {1/rb.inertia_tensor.x, 1/rb.inertia_tensor.y, 1/rb.inertia_tensor.z};
            rb.angular_velocity = {0,0,(float)(rand()%10-5)*0.5f};
            rb.set_shape(b);
            u32 id = world.create_body(rb);
            g_body_ids.push_back(id);
        }
    }
    std::printf("Box tower: %zu bodies\n", g_body_ids.size());

    // Chain: 5 balls connected by distance joints
    auto* anchor_shape = new Box({0.3f,0.3f,0.3f});
    RigidBody anchor; anchor.type=BodyType::kStatic;
    anchor.position={2,3,0}; anchor.set_shape(anchor_shape);
    u32 anchor_id = world.create_body(anchor);
    std::printf("Chain anchor: id=%u\n", anchor_id);

    u32 prev_id = anchor_id;
    for (int i = 0; i < 5; i++) {
        auto* s = new Sphere(0.25f);
        RigidBody sb;
        sb.position = {2.0f + (float)i*0.6f, 2.5f - (float)i*0.6f, 0};
        sb.mass = 0.3f; sb.inv_mass = 1.0f/0.3f;
        sb.material.restitution = 0.4f;
        sb.inertia_tensor = s->inertia_tensor(0.3f);
        sb.inv_inertia_tensor = {1/sb.inertia_tensor.x,1/sb.inertia_tensor.y,1/sb.inertia_tensor.z};
        sb.set_shape(s);
        u32 sid = world.create_body(sb);
        g_body_ids.push_back(sid);

        JointDesc jd; jd.body_a=prev_id; jd.body_b=sid;
        jd.type=JointType::kDistance; jd.min_limit=0.6f;
        auto* j = world.create_joint(jd);
        g_joint_ptrs.push_back(j);
        prev_id = sid;
    }
    std::printf("Chain: %zu balls, %zu joints\n", g_joint_ptrs.size()+1, g_joint_ptrs.size());

    // Drop ball with CCD
    auto* ball = new Sphere(0.3f);
    RigidBody bb;
    bb.position = {-4,6,0};
    bb.mass = 0.8f; bb.inv_mass = 1.25f;
    bb.material.restitution = 0.7f; bb.ccd_enabled = true;
    bb.inertia_tensor = ball->inertia_tensor(0.8f);
    bb.inv_inertia_tensor = {1/bb.inertia_tensor.x,1/bb.inertia_tensor.y,1/bb.inertia_tensor.z};
    bb.set_shape(ball);
    u32 bid = world.create_body(bb);
    g_body_ids.push_back(bid);
    std::printf("CCD ball: id=%u\n", bid);
    std::printf("=== Scene ready: %zu bodies ===\n\n", world.body_count());
}
    }

    // Chain: 5 balls connected by distance joints
    auto* anchor_shape = new Box({0.3f,0.3f,0.3f});
    RigidBody anchor; anchor.type=BodyType::kStatic;
    anchor.position={2,3,0}; anchor.set_shape(anchor_shape);
    u32 anchor_id = world.create_body(anchor);

    u32 prev_id = anchor_id;
    for (int i = 0; i < 5; i++) {
        auto* s = new Sphere(0.25f);
        RigidBody sb;
        sb.position = {2.0f + (float)i*0.6f, 2.5f - (float)i*0.6f, 0};
        sb.mass = 0.3f; sb.inv_mass = 1.0f/0.3f;
        sb.material.restitution = 0.4f;
        sb.inertia_tensor = s->inertia_tensor(0.3f);
        sb.inv_inertia_tensor = {1/sb.inertia_tensor.x,1/sb.inertia_tensor.y,1/sb.inertia_tensor.z};
        sb.set_shape(s);
        u32 sid = world.create_body(sb);
        g_body_ids.push_back(sid);

        JointDesc jd; jd.body_a=prev_id; jd.body_b=sid;
        jd.type=JointType::kDistance; jd.min_limit=0.6f;
        auto* j = world.create_joint(jd);
        g_joint_ptrs.push_back(j);
        prev_id = sid;
    }

    // Drop ball with CCD
    auto* ball = new Sphere(0.3f);
    RigidBody bb;
    bb.position = {-4,6,0};
    bb.mass = 0.8f; bb.inv_mass = 1.25f;
    bb.material.restitution = 0.7f;
    bb.ccd_enabled = true;
    bb.inertia_tensor = ball->inertia_tensor(0.8f);
    bb.inv_inertia_tensor = {1/bb.inertia_tensor.x,1/bb.inertia_tensor.y,1/bb.inertia_tensor.z};
    bb.set_shape(ball);
    u32 bid = world.create_body(bb);
    g_body_ids.push_back(bid);
}

// ── Collect render data ─────────────────────────────────────
static void collect(PhysicsWorld& world) {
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
    for (auto* j : g_joint_ptrs) {
        auto* a = world.get_body(j->body_a());
        auto* b2 = world.get_body(j->body_b());
        if (a && b2) g_joints.push_back(std::make_pair(a->position, b2->position));
    }
}

// ── Main ────────────────────────────────────────────────────
int main() {
    AllocConsole(); FILE* fout=nullptr; freopen_s(&fout,"CONOUT$","w",stdout);
    std::printf("=== ECS+Physics Demo ===\n");
    std::printf("  Stacked boxes + ball chain + CCD drop\n");
    std::printf("  R = reset scene  |  close window to exit\n\n");

    PhysicsWorld world;
    world.set_gravity({0,-9.81f,0});
    g_world = &world;
    build_scene(world);

    WNDCLASSA wc={}; wc.lpfnWndProc=wp; wc.hInstance=GetModuleHandleA(0);
    wc.lpszClassName="PHYSDEMO"; wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
    RegisterClassA(&wc);
    HWND hwnd=CreateWindowA("PHYSDEMO","OKN Physics Demo | R=reset | BODIES+JOINTS+CCD",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,800,600,0,0,wc.hInstance,0);
    ShowWindow(hwnd,SW_SHOW);

    MSG msg={}; int f=0;
    auto prev=GetTickCount64();
    while(msg.message!=WM_QUIT){
        while(PeekMessageA(&msg,0,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}
        auto now=GetTickCount64();
        float dt=(now-prev)/1000.0f; prev=now;
        if(dt>0.05f)dt=0.05f;
        float acc=0; while(acc<dt){world.step(0.005f);acc+=0.005f;}
        collect(world);
        InvalidateRect(hwnd,0,FALSE);
        if (++f == 1) {
            std::printf("\n=== Frame 1 diagnostic ===\n");
            for (u32 i=0;i<25;i++){
                auto*body=world.get_body(i);
                if(!body||!body->get_shape())continue;
                auto p=body->position; auto v=body->linear_velocity; auto w=body->angular_velocity;
                float ke_t=0.5f*body->mass*(v.x*v.x+v.y*v.y+v.z*v.z);
                float ke_r=0.5f*(body->inertia_tensor.x*w.x*w.x+body->inertia_tensor.y*w.y*w.y+body->inertia_tensor.z*w.z*w.z);
                std::printf("  B%2u pos(%+.1f,%+.1f) v(%+.1f,%+.1f) w(%+.1f) KEt=%.1f KEr=%.1f\n",
                    i,p.x,p.y,v.x,v.y,w.z,ke_t,ke_r);
            }
            std::printf("  Joints: %zu\n", g_joint_ptrs.size());
            for(size_t ji=0;ji<g_joint_ptrs.size();ji++){
                auto* j=g_joint_ptrs[ji];
                auto*a=world.get_body(j->body_a());auto*b=world.get_body(j->body_b());
                if(a&&b){Vec3 d={b->position.x-a->position.x,b->position.y-a->position.y,b->position.z-a->position.z};
                float dist=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
                std::printf("  J%zu: %u->%u dist=%.2f\n",ji,j->body_a(),j->body_b(),dist);}
                else std::printf("  J%zu: INVALID\n",ji);
            }
            float tot=world.compute_energy();
            std::printf("  Energy=%.1f (nan=%d)\n",tot,std::isnan(tot));
        }
        if(++f%60==0) std::printf("F%6d E=%.0fJ bodies=%zu\n",f,world.compute_energy(),world.body_count());
    }
    std::printf("Done: %d frames\n",f);
    return 0;
}
