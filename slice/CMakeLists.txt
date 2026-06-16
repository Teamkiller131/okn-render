cmake_minimum_required(VERSION 3.20)

# Vertical-slice integration test: ties okn-ecs + okn-physics + okn-audio + the
# sprite path + the okn-ui HUD bridge. Links those libs directly (NOT the
# okn-render static lib) and only needs okn-ui/okn-render headers.

find_package(doctest CONFIG QUIET)
if(NOT doctest_FOUND)
    find_package(doctest QUIET)
endif()

if(doctest_FOUND)
    set(SLICE_TESTS okn-slice_tests)
    add_executable(${SLICE_TESTS} "${CMAKE_CURRENT_SOURCE_DIR}/test_slice.cpp")
    target_include_directories(${SLICE_TESTS} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../okn-ui/include")
    target_link_libraries(${SLICE_TESTS} PRIVATE
        okn-ecs okn-physics okn-audio okn-math doctest::doctest)
    target_compile_features(${SLICE_TESTS} PRIVATE cxx_std_23)
    add_test(NAME ${SLICE_TESTS} COMMAND ${SLICE_TESTS})
endif()

# Lua-scripted slice (sol2 + Lua): a Lua script authors the scene + gameplay.
find_package(Lua QUIET)
find_package(sol2 CONFIG QUIET)
if(doctest_FOUND AND sol2_FOUND AND LUA_FOUND)
    set(LUA_SLICE_TESTS okn-lua_slice_tests)
    add_executable(${LUA_SLICE_TESTS}
        "${CMAKE_CURRENT_SOURCE_DIR}/test_lua_slice.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/lua_slice.cpp")
    target_include_directories(${LUA_SLICE_TESTS} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../include" ${LUA_INCLUDE_DIR})
    target_link_libraries(${LUA_SLICE_TESTS} PRIVATE
        okn-ecs okn-physics okn-math sol2::sol2 ${LUA_LIBRARIES} doctest::doctest)
    target_compile_features(${LUA_SLICE_TESTS} PRIVATE cxx_std_23)
    if(MSVC)
        target_compile_options(${LUA_SLICE_TESTS} PRIVATE /WX-)   # sol2 headers aren't /WX-clean
    endif()
    add_test(NAME ${LUA_SLICE_TESTS} COMMAND ${LUA_SLICE_TESTS})
endif()

# Interactive windowed slice (D3D11): keyboard + physics + GPU render + HUD +
# audio-on-land. Reuses the sokol_gfx renderer + the D3D11 sokol impl from gpu/.
find_path(SOKOL_INCLUDE_DIR NAMES sokol_gfx.h)
if(SOKOL_INCLUDE_DIR AND WIN32 AND sol2_FOUND AND LUA_FOUND)
    set(SLICE_APP okn-slice_app)
    add_executable(${SLICE_APP} WIN32
        "${CMAKE_CURRENT_SOURCE_DIR}/sample_slice_app.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/lua_slice.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../gpu/gpu_sprite_renderer.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../gpu/sokol_impl_app.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../dpi_aware.manifest")  # PerMonitorV2 DPI awareness
    target_include_directories(${SLICE_APP} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../okn-ui/include"
        "${SOKOL_INCLUDE_DIR}" ${LUA_INCLUDE_DIR})
    target_link_libraries(${SLICE_APP} PRIVATE
        okn-ecs okn-physics okn-audio okn-math sol2::sol2 ${LUA_LIBRARIES})
    target_compile_features(${SLICE_APP} PRIVATE cxx_std_23)
    if(MSVC)
        target_compile_options(${SLICE_APP} PRIVATE /WX-)
    endif()
    # Ship the hot-reloadable Lua scene next to the executable.
    add_custom_command(TARGET ${SLICE_APP} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/slice_scene.lua"
            "$<TARGET_FILE_DIR:${SLICE_APP}>/slice_scene.lua")
endif()
