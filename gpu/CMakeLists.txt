cmake_minimum_required(VERSION 3.20)

# GPU sprite backend (sokol_gfx). Like the rest of the 2D path, these targets are
# isolated from the okn-render static lib and depend only on okn-math + sokol.

find_package(doctest CONFIG QUIET)
if(NOT doctest_FOUND)
    find_package(doctest QUIET)
endif()
find_path(SOKOL_INCLUDE_DIR NAMES sokol_gfx.h)

if(SOKOL_INCLUDE_DIR AND doctest_FOUND)
    # Headless verification on the sokol dummy backend (no GPU/display).
    set(GPU_TESTS okn-render2d_gpu_tests)
    add_executable(${GPU_TESTS}
        "${CMAKE_CURRENT_SOURCE_DIR}/gpu_sprite_renderer.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/sokol_impl_dummy.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/test_gpu_sprite.cpp")
    target_include_directories(${GPU_TESTS} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../include" "${SOKOL_INCLUDE_DIR}")
    target_link_libraries(${GPU_TESTS} PRIVATE okn-math doctest::doctest)
    target_compile_features(${GPU_TESTS} PRIVATE cxx_std_23)
    if(MSVC)
        target_compile_options(${GPU_TESTS} PRIVATE /WX-)   # sokol headers aren't /WX-clean
    endif()
    add_test(NAME ${GPU_TESTS} COMMAND ${GPU_TESTS})
endif()

# Windowed D3D11 sample (real GPU + window). Built on Windows when sokol is found.
# It cannot run headlessly; it is the artifact a human runs to see the live sprite.
if(SOKOL_INCLUDE_DIR AND WIN32)
    set(GPU_APP okn-sprite2d_app)
    add_executable(${GPU_APP} WIN32
        "${CMAKE_CURRENT_SOURCE_DIR}/gpu_sprite_renderer.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/sokol_impl_app.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/sample_sprite_app.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../dpi_aware.manifest")  # PerMonitorV2 DPI awareness
    target_include_directories(${GPU_APP} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../include" "${SOKOL_INCLUDE_DIR}")
    target_link_libraries(${GPU_APP} PRIVATE okn-math)
    target_compile_features(${GPU_APP} PRIVATE cxx_std_23)
    if(MSVC)
        target_compile_options(${GPU_APP} PRIVATE /WX-)
    endif()
endif()
