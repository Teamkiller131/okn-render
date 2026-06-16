// The 2D vertical slice, interactive AND Lua-scripted. The level + gameplay
// triggers come from slice_scene.lua (hot-reloaded live — edit it while running);
// the player is moved with the keyboard; physics runs in Jolt; the scene + an
// okn-ui HUD are drawn on D3D11 via sokol_gfx; and the Lua on_land() trigger
// calls back into a host-injected play_sound(). Run okn-slice_app.exe to play it.

#include <okn/render/slice/lua_slice.hpp>
#include <okn/render/slice/hud_bridge.hpp>
#include <okn/render/sprite2d/gpu_sprite_renderer.hpp>

#include <okn/audio/backend/audio_engine.hpp>
#include <okn/audio/mixer/playback.hpp>
#include <okn/audio/decode/wav_decoder.hpp>

#include <cmath>
#include <memory>
#include <vector>

#if defined(_MSC_VER)
#pragma warning(push, 0)
#endif
#include <sokol_app.h>
#include <sokol_gfx.h>
#include <sokol_glue.h>
#include <sokol_log.h>
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

using namespace okn::render::slice;
using okn::render::sprite2d::GpuSpriteRenderer;
using okn::render::sprite2d::SpriteBatch;
using okn::render::sprite2d::Camera2D;

namespace {

std::unique_ptr<LuaSlice> g_lua;
std::unique_ptr<GpuSpriteRenderer> g_renderer;
okn::audio::AudioEngine g_audio;
std::unique_ptr<okn::audio::AudioPlayback> g_playback;
okn::audio::AudioBuffer g_blip{};
bool g_left = false, g_right = false, g_jump = false;

// Fallback scene if slice_scene.lua isn't next to the exe.
const char* kDefaultScene = R"LUA(
set_gravity(20)
spawn_ground(0, -30, 600, 30, 60, 140, 70)
spawn_ground(90, 0, 60, 12, 90, 110, 90)
spawn_player(-40, 40, 16, 16, 240, 240, 255)
spawn_box(30, 60, 14, 14, 220, 120, 60)
spawn_box(34, 90, 12, 12, 200, 90, 150)
land_count = 0
function on_land() land_count = land_count + 1; if play_sound then play_sound() end end
function on_update(dt) end
)LUA";

std::vector<okn::audio::u8> make_beep_wav() {
    using okn::audio::u8;
    const unsigned rate = 22050, frames = rate / 8;
    const unsigned data_bytes = frames * 2;
    std::vector<u8> w;
    auto u16le = [&](unsigned v) { w.push_back(u8(v & 0xFF)); w.push_back(u8((v >> 8) & 0xFF)); };
    auto u32le = [&](unsigned v) { for (int i = 0; i < 4; ++i) { w.push_back(u8((v >> (8 * i)) & 0xFF)); } };
    auto tag = [&](const char* t) { for (int i = 0; i < 4; ++i) { w.push_back(u8(t[i])); } };
    tag("RIFF"); u32le(36 + data_bytes); tag("WAVE");
    tag("fmt "); u32le(16); u16le(1); u16le(1); u32le(rate); u32le(rate * 2); u16le(2); u16le(16);
    tag("data"); u32le(data_bytes);
    for (unsigned i = 0; i < frames; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(rate);
        const float env = 1.0f - static_cast<float>(i) / static_cast<float>(frames);
        const int s = static_cast<int>(std::sin(t * 660.0f * 6.2831853f) * 9000.0f * env);
        u16le(static_cast<unsigned>(static_cast<short>(s)) & 0xFFFF);
    }
    return w;
}

void on_init() {
    sg_desc d{};
    d.context = sapp_sgcontext();
    d.logger.func = slog_func;
    sg_setup(&d);

    g_renderer = std::make_unique<GpuSpriteRenderer>();
    g_renderer->init();

    if (g_audio.initialize()) {
        g_playback = std::make_unique<okn::audio::AudioPlayback>(g_audio);
        okn::audio::WavDecoder dec;
        const auto wav = make_beep_wav();
        g_blip = dec.decode(wav.data(), wav.size());
    }

    g_lua = std::make_unique<LuaSlice>();
    g_lua->register_function("play_sound", [] {
        if (g_playback && g_blip.data) { g_playback->play(g_blip, 0.5f); }
    });
    if (!g_lua->load_file("slice_scene.lua")) {     // hot-reloadable when present
        g_lua->load_string(kDefaultScene);
    }
}

void on_event(const sapp_event* ev) {
    const bool down = (ev->type == SAPP_EVENTTYPE_KEY_DOWN);
    if (ev->type == SAPP_EVENTTYPE_KEY_DOWN || ev->type == SAPP_EVENTTYPE_KEY_UP) {
        switch (ev->key_code) {
            case SAPP_KEYCODE_LEFT:  case SAPP_KEYCODE_A: g_left = down; break;
            case SAPP_KEYCODE_RIGHT: case SAPP_KEYCODE_D: g_right = down; break;
            case SAPP_KEYCODE_SPACE: case SAPP_KEYCODE_UP: case SAPP_KEYCODE_W: g_jump = down; break;
            case SAPP_KEYCODE_ESCAPE: if (down) { sapp_request_quit(); } break;
            default: break;
        }
    }
}

void on_frame() {
    const float dt = static_cast<float>(sapp_frame_duration());
    const float w = static_cast<float>(sapp_width());
    const float h = static_cast<float>(sapp_height());

    const float speed = 45.0f;
    g_lua->world().move_player((g_left ? -speed : 0.0f) + (g_right ? speed : 0.0f));
    if (g_jump) { g_lua->world().jump_player(60.0f); }

    g_lua->check_hot_reload();                       // pick up live edits to the .lua
    g_lua->update(dt > 0.1f ? 0.1f : dt);

    Camera2D scene;
    const auto* pt = g_lua->world().ecs().get_component<Transform2D>(g_lua->world().player());
    scene.center = {pt ? pt->position.x : 0.0f, 20.0f};
    scene.viewport_w = w * 0.30f;
    scene.viewport_h = h * 0.30f;

    using okn::ui::DrawCommand;
    using okn::math::Color;
    DrawCommand panel; panel.type = DrawCommand::Type::kRect;
    panel.rect = {12.0f, 12.0f, 220.0f, 34.0f};
    panel.color = Color(0.10f, 0.11f, 0.16f, 0.85f);
    DrawCommand bar; bar.type = DrawCommand::Type::kRect;
    bar.rect = {18.0f, 18.0f, 150.0f, 18.0f};
    bar.color = Color(0.85f, 0.30f, 0.25f, 1.0f);
    std::vector<DrawCommand> hud_cmds = {panel, bar};
    SpriteBatch hud;
    append_hud(hud, hud_cmds, h);

    sg_pass_action pa{};
    pa.colors[0].load_action = SG_LOADACTION_CLEAR;
    pa.colors[0].clear_value = {0.09f, 0.10f, 0.15f, 1.0f};
    sg_begin_default_pass(&pa, sapp_width(), sapp_height());
    g_renderer->begin_frame();
    g_renderer->add(scene, g_lua->world().build_sprites().build());
    g_renderer->add(hud_camera(w, h), hud.build());
    g_renderer->end_frame();
    sg_end_pass();
    sg_commit();
}

void on_cleanup() {
    if (g_blip.data) { delete[] g_blip.data; g_blip.data = nullptr; }
    g_playback.reset();
    if (g_audio.is_initialized()) { g_audio.shutdown(); }
    if (g_renderer) { g_renderer->shutdown(); g_renderer.reset(); }
    g_lua.reset();
    sg_shutdown();
}

} // namespace

sapp_desc sokol_main(int /*argc*/, char* /*argv*/[]) {
    sapp_desc d{};
    d.init_cb = on_init;
    d.frame_cb = on_frame;
    d.cleanup_cb = on_cleanup;
    d.event_cb = on_event;
    d.width = 900;
    d.height = 600;
    d.high_dpi = true;   // native-res framebuffer; the PerMonitorV2 manifest keeps viewport==window on HiDPI
    d.window_title = "OmniKillerNexus - 2D slice (Lua scene + ECS + Jolt + sokol_gfx + audio)";
    d.logger.func = slog_func;
    return d;
}
