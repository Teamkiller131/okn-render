#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cmath>
#include <vector>

#include <okn/physics/world.hpp>
#include <okn/physics/dynamics/body.hpp>
#include <okn/physics/shapes/sphere.hpp>
#include <okn/physics/shapes/box.hpp>
#include <okn/physics/shapes/capsule.hpp>
#include <okn/math/numeric/noise.hpp>
#include <okn/math/algebra/vec2.hpp>

using namespace okn::physics;
using okn::math::Vec2;

// ── Terrain: simple slope for rolling observation ────────────
struct TerrainPoint { float x, y; };

static std::vector<TerrainPoint> generate_terrain(float, float, int) {
    std::vector<TerrainPoint> pts;
    // Flat ground: x=-7 to x=-1, y=-2.5
    for (float x = -7.0f; x <= -1.0f; x += 0.2f) pts.push_back({x, -2.5f});
    // 25° ramp: x=-1 to x=4, rising from -2.5 to +0.33
    int ramp_n = 25;
    for (int i = 0; i <= ramp_n; i++) {
        float t = i / (float)ramp_n;
        float x = -1.0f + t * 5.0f;
        float y = -2.5f + t * (5.0f * tanf(25.0f * 3.14159265f / 180.0f));
        pts.push_back({x, y});
    }
    // Flat top: x=4 to x=7
    float top_y = pts.back().y;
    for (float x = 4.2f; x <= 7.0f; x += 0.2f) pts.push_back({x, top_y});
    return pts;
}

// ── Build static box segments along terrain ─────────────────
static void build_terrain_bodies(PhysicsWorld& world,
                                  const std::vector<TerrainPoint>& pts) {
    for (size_t i = 0; i < pts.size() - 1; i++) {
        float x0 = pts[i].x, y0 = pts[i].y;
        float x1 = pts[i + 1].x, y1 = pts[i + 1].y;
        float dx = x1 - x0, dy = y1 - y0;
        float len = sqrtf(dx * dx + dy * dy);
        if (len < 0.001f) continue;
        // Capsule: rounded ends blend smoothly — no V-gaps like boxes
        float angle = atan2f(dy, dx);
        float half_ang = angle * 0.5f;
        okn::math::Quat rot(0, 0, sinf(half_ang), cosf(half_ang));
        float r = 0.05f;  // thin: ball sits nearly on Perlin curve
        float hh = len * 0.5f;  // half-height = half segment length
        auto* cap = new Capsule(r, hh);
        RigidBody b;
        b.type = BodyType::kStatic;
        b.position = {x0 + dx * 0.5f, y0 + dy * 0.5f, 0.0f};
        b.rotation = rot;
        b.material.restitution = 0.55f;
        b.material.friction = 0.7f;
        b.set_shape(cap);
        world.create_body(b);
    }
    // Walls at left/right bounds
    auto* wall_l = new Box(Vec3{0.15f, 6.0f, 1.0f});
    RigidBody wl; wl.type = BodyType::kStatic;
    wl.position = {-8.0f, -2.5f, 0.0f}; wl.set_shape(wall_l);
    wl.material.restitution = 0.4f; wl.material.friction = 0.5f;
    world.create_body(wl);
    auto* wall_r = new Box(Vec3{0.15f, 6.0f, 1.0f});
    RigidBody wr; wr.type = BodyType::kStatic;
    wr.position = {8.0f, -2.5f, 0.0f}; wr.set_shape(wall_r);
    wr.material.restitution = 0.4f; wr.material.friction = 0.5f;
    world.create_body(wr);
    // Safety floor: catch ball if it falls through terrain gaps
    auto* floor = new Box(Vec3{8.5f, 0.3f, 1.5f});
    RigidBody fl; fl.type = BodyType::kStatic;
    fl.position = {0.0f, -5.8f, 0.0f}; fl.set_shape(floor);
    fl.material.restitution = 0.6f; fl.material.friction = 0.5f;
    world.create_body(fl);
}

// ── GDI rendering with double buffering ─────────────────────
static HBITMAP g_backbuf = NULL;
static int g_bufW = 0, g_bufH = 0;
static float g_ball_x = 0, g_ball_y = 0;
static float g_ball_vx = 0, g_ball_vy = 0;
static float g_ball_angle = 0; // accumulated rotation for visual marker
static std::vector<TerrainPoint> g_terrain;

static auto px(float x) -> LONG { return (LONG)((x + 8.5f) / 17.0f * 1280); }
static auto py(float y) -> LONG { return (LONG)((6.0f - y) / 12.0f * 720); }

static void draw_arrow(HDC dc, float x, float y, float vx, float vy,
                       COLORREF color) {
    float spd = sqrtf(vx * vx + vy * vy);
    if (spd < 0.05f) return;
    float ux = vx / spd, uy = vy / spd;
    float len = spd * 0.3f; // scale for visibility
    float ex = x + ux * len, ey = y + uy * len;
    HPEN p = CreatePen(PS_SOLID, 2, color);
    HPEN oldp = (HPEN)SelectObject(dc, p);
    MoveToEx(dc, px(x), py(y), 0);
    LineTo(dc, px(ex), py(ey));
    // Arrowhead
    float hx = -uy * 0.2f, hy = ux * 0.2f;
    LineTo(dc, px(ex - ux * 0.3f + hx), py(ey - uy * 0.3f + hy));
    MoveToEx(dc, px(ex), py(ey), 0);
    LineTo(dc, px(ex - ux * 0.3f - hx), py(ey - uy * 0.3f - hy));
    SelectObject(dc, oldp);
    DeleteObject(p);
}

static void render_scene(HDC dc, int w, int h) {
    (void)w; (void)h;
    // Sky gradient
    HBRUSH bg = CreateSolidBrush(RGB(15, 15, 40));
    RECT cr = {0, 0, w, h};
    FillRect(dc, &cr, bg);
    DeleteObject(bg);

    HPEN oldp;

    // Terrain: filled polygon below, line on top
    if (g_terrain.size() >= 2) {
        // Terrain fill (dark earth)
        HPEN tp = CreatePen(PS_SOLID, 1, RGB(60, 45, 30));
        HBRUSH tb = CreateSolidBrush(RGB(45, 35, 20));
        oldp = (HPEN)SelectObject(dc, tp);
        HBRUSH oldb = (HBRUSH)SelectObject(dc, tb);
        POINT* poly = new POINT[g_terrain.size() + 2];
        for (size_t i = 0; i < g_terrain.size(); i++) {
            poly[i] = {px(g_terrain[i].x), py(g_terrain[i].y)};
        }
        poly[g_terrain.size()] = {px(g_terrain.back().x), py(-6.0f)};
        poly[g_terrain.size() + 1] = {px(g_terrain.front().x), py(-6.0f)};
        Polygon(dc, poly, (int)(g_terrain.size() + 2));
        delete[] poly;
        SelectObject(dc, oldp);
        SelectObject(dc, oldb);
        DeleteObject(tp);
        DeleteObject(tb);

        // Terrain surface line
        HPEN sl = CreatePen(PS_SOLID, 2, RGB(100, 75, 50));
        oldp = (HPEN)SelectObject(dc, sl);
        MoveToEx(dc, px(g_terrain[0].x), py(g_terrain[0].y), 0);
        for (size_t i = 1; i < g_terrain.size(); i++)
            LineTo(dc, px(g_terrain[i].x), py(g_terrain[i].y));
        SelectObject(dc, oldp);
        DeleteObject(sl);

        // Terrain highlight (lighter edge)
        HPEN hl = CreatePen(PS_SOLID, 1, RGB(140, 115, 80));
        oldp = (HPEN)SelectObject(dc, hl);
        MoveToEx(dc, px(g_terrain[0].x), py(g_terrain[0].y) - 1, 0);
        for (size_t i = 1; i < g_terrain.size(); i++)
            LineTo(dc, px(g_terrain[i].x), py(g_terrain[i].y) - 1);
        SelectObject(dc, oldp);
        DeleteObject(hl);
    }

    // Velocity arrow
    draw_arrow(dc, g_ball_x, g_ball_y, g_ball_vx, g_ball_vy, RGB(255, 255, 100));

    // Ball with shadow + main + highlight
    float br = 0.35f;
    int bpr = (int)(br / 17.0f * 1280);
    // Shadow
    HPEN bps = CreatePen(PS_SOLID, 1, RGB(180, 50, 5));
    HBRUSH bbs = CreateSolidBrush(RGB(200, 55, 8));
    oldp = (HPEN)SelectObject(dc, bps);
    HBRUSH oldb = (HBRUSH)SelectObject(dc, bbs);
    Ellipse(dc, px(g_ball_x) - bpr + 2, py(g_ball_y) - bpr + 2,
            px(g_ball_x) + bpr + 2, py(g_ball_y) + bpr + 2);
    SelectObject(dc, oldp);
    SelectObject(dc, oldb);
    DeleteObject(bps);
    DeleteObject(bbs);
    // Main ball
    HPEN bp = CreatePen(PS_SOLID, 2, RGB(255, 140, 20));
    HBRUSH bb = CreateSolidBrush(RGB(255, 100, 30));
    oldp = (HPEN)SelectObject(dc, bp);
    oldb = (HBRUSH)SelectObject(dc, bb);
    Ellipse(dc, px(g_ball_x) - bpr, py(g_ball_y) - bpr,
            px(g_ball_x) + bpr, py(g_ball_y) + bpr);
    // Highlight
    HBRUSH hb = CreateSolidBrush(RGB(255, 170, 90));
    SelectObject(dc, hb);
    int hr = bpr / 2;
    Ellipse(dc, px(g_ball_x) - hr - 2, py(g_ball_y) - hr - 2,
            px(g_ball_x) + hr - 2, py(g_ball_y) + hr - 2);
    SelectObject(dc, oldb);
    DeleteObject(hb);
    // Rotation marker: line from center to surface, dot at surface
    float ang = -g_ball_angle; // clockwise on screen
    float cs = cosf(ang), sn = sinf(ang);
    float scx = (float)px(g_ball_x), scy = (float)py(g_ball_y);
    float spr = (float)bpr;
    // Rotation line (screen-space)
    HPEN rl = CreatePen(PS_SOLID, 2, RGB(255, 220, 80));
    SelectObject(dc, rl);
    int lx = (int)(scx + cs * spr * 0.95f);
    int ly = (int)(scy + sn * spr * 0.95f);
    MoveToEx(dc, (int)scx, (int)scy, 0);
    LineTo(dc, lx, ly);
    SelectObject(dc, oldp);
    DeleteObject(rl);
    // Colored dot at surface
    HBRUSH dot_b = CreateSolidBrush(RGB(255, 255, 60));
    SelectObject(dc, dot_b);
    int dx2 = (int)(scx + cs * spr * 0.75f);
    int dy2 = (int)(scy + sn * spr * 0.75f);
    Ellipse(dc, dx2-4, dy2-4, dx2+4, dy2+4);
    SelectObject(dc, oldb);
    DeleteObject(dot_b);
    SelectObject(dc, oldb);
    DeleteObject(bp);
    DeleteObject(bb);
    DeleteObject(hb);
}

// ── Window procedure ────────────────────────────────────────
static LRESULT CALLBACK wp(HWND hwnd, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_DESTROY:
        if (g_backbuf) { DeleteObject(g_backbuf); g_backbuf = NULL; }
        PostQuitMessage(0);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC screen = BeginPaint(hwnd, &ps);
        RECT cr;
        GetClientRect(hwnd, &cr);
        int cw = cr.right - cr.left, ch = cr.bottom - cr.top;
        if (cw <= 0 || ch <= 0) { EndPaint(hwnd, &ps); return 0; }
        if (!g_backbuf || cw != g_bufW || ch != g_bufH) {
            if (g_backbuf) DeleteObject(g_backbuf);
            HDC tmp = GetDC(hwnd);
            g_backbuf = CreateCompatibleBitmap(tmp, cw, ch);
            ReleaseDC(hwnd, tmp);
            g_bufW = cw; g_bufH = ch;
        }
        HDC mem = CreateCompatibleDC(screen);
        HBITMAP oldBmp = (HBITMAP)SelectObject(mem, g_backbuf);
        render_scene(mem, cw, ch);
        BitBlt(screen, 0, 0, cw, ch, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldBmp);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }}
    return DefWindowProcA(hwnd, m, w, l);
}

// ── Main ────────────────────────────────────────────────────
int main() {
    AllocConsole();
    FILE* fout = nullptr;
    freopen_s(&fout, "CONOUT$", "w", stdout);
    std::printf("=== OKN Irregular Terrain Ball Bounce ===\n");
    std::printf("  Terrain: Perlin noise (okn::math::perlin_noise)\n");
    std::printf("  Physics: okn::physics::PhysicsWorld\n");
    std::printf("  Rendering: GDI double-buffered\n\n");

    // Window
    WNDCLASSA wc = {};
    wc.lpfnWndProc = wp;
    wc.hInstance = GetModuleHandleA(0);
    wc.lpszClassName = "BALLTERRAIN";
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    RegisterClassA(&wc);
    HWND hwnd = CreateWindowA("BALLTERRAIN",
        "OKN | Irregular Terrain Ball Bounce [CLOSE TO EXIT]",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
        1280, 720, 0, 0, wc.hInstance, 0);
    if (!hwnd) { std::printf("ERR:CreateWindow failed\n"); return 1; }
    ShowWindow(hwnd, SW_SHOW);

    // Generate terrain
    g_terrain = generate_terrain(0, 0, 0); // simple slope, ignores args

    // Physics world
    PhysicsWorld world;
    world.set_gravity({0.0f, -9.81f, 0.0f});

    // Build terrain bodies
    build_terrain_bodies(world, g_terrain);

    // Ball
    Sphere ball_shape(0.35f);
    RigidBody ball;
    ball.position = {3.0f, 1.5f, 0.0f};  // top of ramp, slight push
    ball.mass = 0.8f;
    ball.inv_mass = 1.0f / 0.8f;
    ball.inertia_tensor = ball_shape.inertia_tensor(0.8f);
    ball.inv_inertia_tensor = {1.0f/ball.inertia_tensor.x, 1.0f/ball.inertia_tensor.y, 1.0f/ball.inertia_tensor.z};
    ball.material.restitution = 0.6f;
    ball.material.friction = 0.5f;  // lower friction = more rolling, less sliding
    ball.set_shape(&ball_shape);
    u32 ball_id = world.create_body(ball);

    // Main loop
    MSG msg = {};
    int frame = 0;
    auto prev_tick = GetTickCount64();
    auto fps_clock = GetTickCount64();
    int fps_frames = 0;
    float accum = 0.0f;

    std::printf("%6s %8s %8s %8s %8s %8s\n",
                "Frame", "X", "Y", "Vx", "Vy", "Speed");
    while (msg.message != WM_QUIT) {
        while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        // Real-time physics
        auto now_tick = GetTickCount64();
        float real_dt = (now_tick - prev_tick) / 1000.0f;
        prev_tick = now_tick;
        if (real_dt > 0.05f) real_dt = 0.05f;
        accum += real_dt;
        int steps = 0;
        while (accum >= 0.005f && steps < 10) {
            accum -= 0.005f;
            world.step(0.005f);
            steps++;
        }

        // Read ball state
        auto* b = world.get_body(ball_id);
        if (b) {
            g_ball_x = b->position.x;
            g_ball_y = b->position.y;
            g_ball_vx = b->linear_velocity.x;
            g_ball_vy = b->linear_velocity.y;
            g_ball_angle += b->angular_velocity.z * real_dt;
            // Reset if ball falls off screen or gets stuck
            if (g_ball_y < -6.0f || g_ball_y > 16.0f) {
                b->position = {0.0f, 5.0f, 0.0f};
                b->linear_velocity = {0.2f, 0.0f, 0.0f};
            }
        }

        InvalidateRect(hwnd, 0, FALSE);

        // FPS / title
        fps_frames++;
        auto t2 = GetTickCount64();
        if (t2 - fps_clock >= 1000) {
            float fps = fps_frames / ((t2 - fps_clock) / 1000.0f);
            float spd = sqrtf(g_ball_vx * g_ball_vx + g_ball_vy * g_ball_vy);
            char tb[256];
            snprintf(tb, sizeof(tb),
                     "OKN Terrain | pos=(%+.1f,%+.1f) spd=%.1fm/s | FPS=%.0f",
                     g_ball_x, g_ball_y, spd, fps);
            SetWindowTextA(hwnd, tb);
            fps_clock = t2;
            fps_frames = 0;
        }

        if (frame % 60 == 0) {
            float spd = sqrtf(g_ball_vx * g_ball_vx + g_ball_vy * g_ball_vy);
            std::printf("%6d %8.2f %8.2f %8.2f %8.2f %8.1f\n",
                        frame, g_ball_x, g_ball_y,
                        g_ball_vx, g_ball_vy, spd);
        }
        frame++;
    }

    std::printf("\nDone: %d frames\n", frame);
    return 0;
}
