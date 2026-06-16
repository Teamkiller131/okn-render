cmake_minimum_required(VERSION 3.20)
project(okn-render LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(BUILD_SAMPLES ON)
option(BUILD_TESTS   "Build tests"   ON)

# Feature toggles
option(OKN_RENDER_ENABLE_D3D12       "Enable D3D12 backend" ON)
option(OKN_RENDER_ENABLE_VULKAN      "Enable Vulkan backend" ON)
option(OKN_RENDER_ENABLE_METAL       "Enable Metal backend" ON)
option(OKN_RENDER_ENABLE_GL          "Enable OpenGL backend" ON)
option(OKN_RENDER_ENABLE_RAYTRACING  "Enable RT (DXR/VKRT/MetalRT) placeholder" ON)
option(OKN_RENDER_ENABLE_MESH_SHADER "Enable Mesh/Task shader placeholder" ON)
option(OKN_RENDER_ENABLE_BINDLESS    "Enable bindless descriptors" ON)
option(OKN_RENDER_ENABLE_RENDER_GRAPH "Enable render graph" ON)
option(OKN_RENDER_ENABLE_CLI         "Enable CLI tools" ON)
option(OKN_RENDER_ENABLE_PROFILE_HOOKS "Enable profile hooks" ON)
option(OKN_RENDER_ENABLE_LOG_HOOKS   "Enable log hooks" ON)
option(OKN_RENDER_ENABLE_MEMORY_HOOKS "Enable memory allocator hooks" ON)
option(OKN_RENDER_ENABLE_CAPTURE     "Enable capture hooks (RenderDoc/PIX/Xcode) placeholder" ON)

file(GLOB_RECURSE ${PROJECT_NAME}_SRC
        CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_library(${PROJECT_NAME} STATIC ${${PROJECT_NAME}_SRC})
target_include_directories(${PROJECT_NAME} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(${PROJECT_NAME} PUBLIC okn-core okn-math)

# Compile definitions
if(OKN_RENDER_ENABLE_D3D12)
    target_compile_definitions(${PROJECT_NAME} PUBLIC OKN_RENDER_ENABLE_D3D12=1)
endif()
if(OKN_RENDER_ENABLE_VULKAN)
    target_compile_definitions(${PROJECT_NAME} PUBLIC OKN_RENDER_ENABLE_VULKAN=1)
endif()
if(OKN_RENDER_ENABLE_METAL)
    target_compile_definitions(${PROJECT_NAME} PUBLIC OKN_RENDER_ENABLE_METAL=1)
endif()
if(OKN_RENDER_ENABLE_GL)
    target_compile_definitions(${PROJECT_NAME} PUBLIC OKN_RENDER_ENABLE_GL=1)
endif()
if(OKN_RENDER_ENABLE_RAYTRACING)
    target_compile_definitions(${PROJECT_NAME} PUBLIC OKN_RENDER_ENABLE_RAYTRACING=1)
endif()
if(OKN_RENDER_ENABLE_MESH_SHADER)
    target_compile_definitions(${PROJECT_NAME} PUBLIC OKN_RENDER_ENABLE_MESH_SHADER=1)
endif()
if(OKN_RENDER_ENABLE_BINDLESS)
    target_compile_definitions(${PROJECT_NAME} PUBLIC OKN_RENDER_ENABLE_BINDLESS=1)
endif()
if(OKN_RENDER_ENABLE_RENDER_GRAPH)
    target_compile_definitions(${PROJECT_NAME} PUBLIC OKN_RENDER_ENABLE_RENDER_GRAPH=1)
endif()
if(OKN_RENDER_ENABLE_CLI)
    target_compile_definitions(${PROJECT_NAME} PUBLIC OKN_RENDER_ENABLE_CLI=1)
endif()
if(OKN_RENDER_ENABLE_PROFILE_HOOKS)
    target_compile_definitions(${PROJECT_NAME} PUBLIC OKN_RENDER_ENABLE_PROFILE_HOOKS=1)
endif()
if(OKN_RENDER_ENABLE_LOG_HOOKS)
    target_compile_definitions(${PROJECT_NAME} PUBLIC OKN_RENDER_ENABLE_LOG_HOOKS=1)
endif()
if(OKN_RENDER_ENABLE_MEMORY_HOOKS)
    target_compile_definitions(${PROJECT_NAME} PUBLIC OKN_RENDER_ENABLE_MEMORY_HOOKS=1)
endif()
if(OKN_RENDER_ENABLE_CAPTURE)
    target_compile_definitions(${PROJECT_NAME} PUBLIC OKN_RENDER_ENABLE_CAPTURE=1)
endif()

target_link_libraries(${PROJECT_NAME} PUBLIC okn-core okn-math)
target_include_directories(${PROJECT_NAME} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../okn-core/include" "${CMAKE_CURRENT_SOURCE_DIR}/../okn-math/include")
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /FS)
endif()

# Samples
if(BUILD_SAMPLES)
    add_subdirectory(samples)
endif()

# Tests
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
    # Self-contained 2D sprite path tests (link okn-math only, not the okn-render lib).
    add_subdirectory(tests2d)
endif()

# GPU sprite backend (sokol_gfx): a headless dummy-backend test + a windowed D3D11
# sample. Isolated from the okn-render lib; internally guarded on sokol/doctest.
add_subdirectory(gpu)

# 2D vertical slice: ECS + physics + sprite + UI HUD integration test.
add_subdirectory(slice)