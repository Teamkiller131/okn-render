#pragma once

// Lua-scripted vertical slice. A Lua script AUTHORS the scene (spawn_ground/
// spawn_player/spawn_box) and defines gameplay callbacks (on_update(dt),
// on_land()), so level content + behavior live in hot-reloadable Lua instead of
// C++. sol2/Lua are confined to the .cpp (no third-party in this header).

#include <memory>
#include <string>
#include <functional>

#include <okn/render/slice/slice_world.hpp>

namespace okn::render::slice {

class LuaSlice {
public:
    LuaSlice();
    ~LuaSlice();
    LuaSlice(const LuaSlice&) = delete;
    LuaSlice& operator=(const LuaSlice&) = delete;

    // Run a scene script (recreating the world first). Returns false on Lua error.
    auto load_string(const std::string& code, const std::string& name = "scene") -> bool;
    auto load_file(const std::string& path) -> bool;

    // Inject a host (C++) function the script can call, e.g. "play_sound". Bind
    // before loading; it survives reloads (only the world/scene is recreated).
    void register_function(const std::string& name, std::function<void()> fn);

    // If the loaded file changed on disk, reload it. Returns true if it reloaded.
    auto check_hot_reload() -> bool;

    // Step physics + the ECS sync, then call the script's on_update(dt) if present.
    void update(float dt);

    [[nodiscard]] auto world() -> SliceWorld&;

    // Read a numeric global the script set (e.g. counters), for tests/HUD.
    [[nodiscard]] auto get_number(const std::string& name) const -> double;
    [[nodiscard]] auto last_error() const -> std::string;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace okn::render::slice
