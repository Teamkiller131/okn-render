// Phase 3 verification: a Lua script AUTHORS the scene and gameplay triggers,
// driven through sol2 bindings over the SliceWorld. Proves "gameplay authored in
// hot-reloaded Lua, not C++." Links okn-ecs + okn-physics + okn-math + lua/sol2.

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <okn/render/slice/lua_slice.hpp>

#include <fstream>
#include <string>
#include <filesystem>
#include <chrono>

using okn::render::slice::LuaSlice;

namespace {
const char* kScene = R"LUA(
set_gravity(20)
spawn_ground(0, -10, 200, 20, 60, 140, 70)
spawn_player(0, 30, 10, 10, 70, 130, 220)
spawn_box(20, 40, 8, 8, 220, 120, 60)
land_count = 0
function on_land() land_count = land_count + 1 end
function on_update(dt) ticks = (ticks or 0) + 1 end
)LUA";
}

TEST_CASE("lua slice: a Lua script authors the scene and fires a physics trigger") {
    LuaSlice slice;
    REQUIRE_MESSAGE(slice.load_string(kScene), "lua error: ", slice.last_error());

    // The Lua spawn_* calls populated the ECS/physics world.
    CHECK(slice.world().build_sprites().sprite_count() == 3);

    for (int i = 0; i < 400; ++i) { slice.update(1.0f / 60.0f); }

    // The player fell and landed; the Lua on_land() trigger ran on the contact.
    CHECK(slice.get_number("land_count") >= 1.0);
    // on_update(dt) ran every frame.
    CHECK(slice.get_number("ticks") >= 399.0);
}

TEST_CASE("lua slice: a Lua error is reported, not crashed") {
    LuaSlice slice;
    CHECK_FALSE(slice.load_string("this is not valid lua ++"));
    CHECK_FALSE(slice.last_error().empty());
}

TEST_CASE("lua slice: editing the script file hot-reloads the scene") {
    const std::string path = "test_slice_reload.lua";
    {
        std::ofstream f(path);
        f << "spawn_ground(0,-10,100,10, 60,140,70)\n"
          << "spawn_player(0,20,10,10, 70,130,220)\n";   // 2 entities
    }

    LuaSlice slice;
    REQUIRE(slice.load_file(path));
    CHECK(slice.world().build_sprites().sprite_count() == 2);
    CHECK_FALSE(slice.check_hot_reload());   // unchanged -> no reload

    // Rewrite with an extra crate, then bump the mtime to guarantee a change.
    {
        std::ofstream f(path);
        f << "spawn_ground(0,-10,100,10, 60,140,70)\n"
          << "spawn_player(0,20,10,10, 70,130,220)\n"
          << "spawn_box(20,30,8,8, 220,120,60)\n";        // 3 entities
    }
    std::error_code ec;
    const auto t = std::filesystem::last_write_time(path, ec);
    std::filesystem::last_write_time(path, t + std::chrono::seconds(2), ec);

    CHECK(slice.check_hot_reload());                       // detected + reloaded
    CHECK(slice.world().build_sprites().sprite_count() == 3);

    std::filesystem::remove(path, ec);
}
