#include <okn/render/slice/lua_slice.hpp>

#include <filesystem>
#include <cstdint>

#if defined(_MSC_VER)
#pragma warning(push, 0)
#endif
#include <sol/sol.hpp>
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

namespace okn::render::slice {
namespace {

auto u8c(int v) -> std::uint8_t {
    if (v < 0) { v = 0; }
    if (v > 255) { v = 255; }
    return static_cast<std::uint8_t>(v);
}

} // namespace

struct LuaSlice::Impl {
    sol::state lua;
    std::unique_ptr<SliceWorld> world;
    std::string path;
    std::string code;
    std::string error;
    std::filesystem::file_time_type mtime{};
    bool from_file = false;

    void bind_api() {
        Impl* self = this;

        lua.set_function("set_gravity", [self](float g) {
            self->world->physics().set_gravity({0.0f, -g, 0.0f});
        });
        lua.set_function("spawn_ground", [self](float x, float y, float w, float h,
                                                int r, int g, int b) {
            self->world->spawn_ground({x, y}, {w, h}, {u8c(r), u8c(g), u8c(b), 255});
        });
        lua.set_function("spawn_player", [self](float x, float y, float w, float h,
                                                int r, int g, int b) {
            self->world->spawn_player({x, y}, {w, h}, {u8c(r), u8c(g), u8c(b), 255});
        });
        lua.set_function("spawn_box", [self](float x, float y, float w, float h,
                                             int r, int g, int b) {
            self->world->spawn_dynamic({x, y}, {w, h}, {u8c(r), u8c(g), u8c(b), 255});
        });
        lua.set_function("move_player", [self](float vx) { self->world->move_player(vx); });
        lua.set_function("jump", [self]() { self->world->jump_player(); });
        lua.set_function("player_x", [self]() -> float {
            if (auto* t = self->world->ecs().get_component<Transform2D>(self->world->player())) {
                return t->position.x;
            }
            return 0.0f;
        });
        lua.set_function("player_y", [self]() -> float {
            if (auto* t = self->world->ecs().get_component<Transform2D>(self->world->player())) {
                return t->position.y;
            }
            return 0.0f;
        });
    }

    // Recreate the world and (re)run the current script.
    auto run() -> bool {
        error.clear();
        world = std::make_unique<SliceWorld>();
        // Forward the physics landing event to the script's on_land(), if any.
        world->set_on_land([this] {
            sol::protected_function fn = lua["on_land"];
            if (fn.valid()) {
                sol::protected_function_result r = fn();
                if (!r.valid()) { sol::error e = r; error = e.what(); }
            }
        });

        sol::protected_function_result res = from_file
            ? lua.safe_script_file(path, sol::script_pass_on_error)
            : lua.safe_script(code, sol::script_pass_on_error);
        if (!res.valid()) {
            sol::error e = res;
            error = e.what();
            return false;
        }
        return true;
    }
};

LuaSlice::LuaSlice() : impl_(std::make_unique<Impl>()) {
    impl_->lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::table,
                              sol::lib::string);
    impl_->bind_api();
}

LuaSlice::~LuaSlice() = default;

auto LuaSlice::load_string(const std::string& code, const std::string& /*name*/) -> bool {
    impl_->from_file = false;
    impl_->code = code;
    return impl_->run();
}

void LuaSlice::register_function(const std::string& name, std::function<void()> fn) {
    impl_->lua.set_function(name, std::move(fn));
}

auto LuaSlice::load_file(const std::string& path) -> bool {
    impl_->from_file = true;
    impl_->path = path;
    std::error_code ec;
    impl_->mtime = std::filesystem::last_write_time(path, ec);
    return impl_->run();
}

auto LuaSlice::check_hot_reload() -> bool {
    if (!impl_->from_file) { return false; }
    std::error_code ec;
    const auto now = std::filesystem::last_write_time(impl_->path, ec);
    if (ec) { return false; }
    if (now == impl_->mtime) { return false; }
    impl_->mtime = now;
    impl_->run();
    return true;
}

void LuaSlice::update(float dt) {
    impl_->world->update(dt);
    sol::protected_function fn = impl_->lua["on_update"];
    if (fn.valid()) {
        sol::protected_function_result r = fn(dt);
        if (!r.valid()) { sol::error e = r; impl_->error = e.what(); }
    }
}

auto LuaSlice::world() -> SliceWorld& { return *impl_->world; }

auto LuaSlice::get_number(const std::string& name) const -> double {
    sol::optional<double> v = impl_->lua[name];
    return v.value_or(0.0);
}

auto LuaSlice::last_error() const -> std::string { return impl_->error; }

} // namespace okn::render::slice
