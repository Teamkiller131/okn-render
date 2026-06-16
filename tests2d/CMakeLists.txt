cmake_minimum_required(VERSION 3.20)

# The 2D sprite path is header-only and depends ONLY on okn-math, so its tests
# link okn-math + doctest directly and deliberately do NOT link the okn-render
# static lib (which currently has duplicate-symbol issues in its D3D12 stubs).

set(TESTS_TARGET okn-render2d_tests)

find_package(doctest CONFIG QUIET)
if(NOT doctest_FOUND)
    find_package(doctest QUIET)
endif()

if(doctest_FOUND)
    add_executable(${TESTS_TARGET} test_sprite2d.cpp)
    target_include_directories(${TESTS_TARGET} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
    target_link_libraries(${TESTS_TARGET} PRIVATE okn-math doctest::doctest)
    target_compile_features(${TESTS_TARGET} PRIVATE cxx_std_23)
    add_test(NAME ${TESTS_TARGET} COMMAND ${TESTS_TARGET})
endif()
