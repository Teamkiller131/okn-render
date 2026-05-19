#include <okn/render/backend/backend.hpp>
#include <okn/render/backend/backend_d3d12.hpp>
#include <okn/render/backend/backend_vulkan.hpp>
#include <okn/render/backend/backend_metal.hpp>
#include <okn/render/backend/backend_null.hpp>
#include <okn/render/backend/backend_gl.hpp>

namespace okn::render {

auto BackendSelector::detect_preferred() -> Backend {
#ifdef _WIN32
    return Backend::kD3D12;
#elif defined(__APPLE__)
    return Backend::kMetal;
#elif defined(__linux__)
    return Backend::kVulkan;
#else
    return Backend::kNull;
#endif
}

auto BackendSelector::is_available(Backend backend) -> bool {
    switch (backend) {
    case Backend::kD3D12:
#ifdef _WIN32
        return true;
#else
        return false;
#endif
    case Backend::kVulkan:
#if defined(OKN_RENDER_ENABLE_VULKAN)
        return true;
#else
        return false;
#endif
    case Backend::kMetal:
#if defined(__APPLE__) && defined(OKN_RENDER_ENABLE_METAL)
        return true;
#else
        return false;
#endif
    case Backend::kOpenGL:
#if defined(OKN_RENDER_ENABLE_GL)
        return true;
#else
        return false;
#endif
    case Backend::kNull:
        return true;
    }
    return false;
}

auto BackendSelector::create_factory(Backend backend) -> std::unique_ptr<IBackendFactory> {
    switch (backend) {
    case Backend::kD3D12:
#ifdef _WIN32
        return std::make_unique<D3D12BackendFactory>();
#else
        return nullptr;
#endif
    case Backend::kVulkan:
#if defined(OKN_RENDER_ENABLE_VULKAN)
        return std::make_unique<VulkanBackendFactory>();
#else
        return nullptr;
#endif
    case Backend::kMetal:
#if defined(__APPLE__) && defined(OKN_RENDER_ENABLE_METAL)
        return std::make_unique<MetalBackendFactory>();
#else
        return nullptr;
#endif
    case Backend::kOpenGL:
#if defined(OKN_RENDER_ENABLE_GL)
        return std::make_unique<OpenGLBackendFactory>();
#else
        return nullptr;
#endif
    case Backend::kNull:
        return std::make_unique<NullBackendFactory>();
    }
    return nullptr;
}

auto BackendSelector::name(Backend backend) -> const char* {
    switch (backend) {
    case Backend::kD3D12:  return "D3D12";
    case Backend::kVulkan: return "Vulkan";
    case Backend::kMetal:  return "Metal";
    case Backend::kOpenGL: return "OpenGL";
    case Backend::kNull:   return "Null";
    }
    return "Unknown";
}

} // namespace okn::render
