#pragma once

#include <okn/core/api/types.hpp>
#include <okn/math/algebra/vec2.hpp>
#include <okn/math/algebra/vec3.hpp>
#include <okn/math/algebra/mat4.hpp>
#include <okn/math/algebra/quat.hpp>
#include <okn/math/color/color.hpp>
#include <string>
#include <vector>

namespace okn::render {

using okn::core::u8;
using okn::core::u32;
using okn::core::u64;
using okn::core::usize;
using okn::core::f32;
using okn::core::i32;
using okn::math::Vec2;
using okn::math::Vec3;
using okn::math::Mat4;
using okn::math::Quat;

enum class BufferType : u32 { kVertex = 0, kIndex = 1, kConstant = 2, kStructured = 3, kUpload = 4, kReadback = 5 };

enum class TextureFormat : u32 {
    kR8_UNORM = 0, kRG8_UNORM, kRGBA8_UNORM, kRGBA8_SRGB,
    kR16_FLOAT, kRG16_FLOAT, kRGBA16_FLOAT,
    kR32_FLOAT, kRG32_FLOAT, kRGBA32_FLOAT,
    kD32_FLOAT, kD24S8,
    kBC1, kBC3, kBC5, kBC7,
};

enum class ShaderStage : u32 { kVertex = 0, kPixel = 1, kCompute = 2, kGeometry = 3 };

struct Viewport { f32 x = 0, y = 0, w = 1920, h = 1080, min_depth = 0, max_depth = 1.0f; };
struct ScissorRect { i32 left = 0, top = 0, right = 1920, bottom = 1080; };

struct VertexPNT { Vec3 position{}; Vec3 normal{}; Vec2 texcoord{}; };

struct DirectionalLight { Vec3 direction = {0, -1, 0}; Vec3 color = {1, 1, 1}; f32 intensity = 1.0f; };
struct PointLight { Vec3 position{}; Vec3 color = {1, 1, 1}; f32 intensity = 1.0f; f32 radius = 10.0f; };
static constexpr u32 kMaxPointLights = 8;

struct PbrMaterialData { Vec3 base_color = {1, 1, 1}; f32 metallic = 0.0f; f32 roughness = 0.5f; f32 ao = 1.0f; f32 pad = 0.0f; };

struct FrameConstants { Mat4 view{}; Mat4 projection{}; Mat4 view_projection{}; Mat4 inv_view{}; Mat4 inv_projection{}; Vec3 camera_position{}; f32 time = 0.0f; DirectionalLight sun{}; PointLight point_lights[kMaxPointLights]{}; u32 point_light_count = 0; };
struct ObjectConstants { Mat4 world{}; Mat4 world_inv_transpose{}; PbrMaterialData material{}; };

class IDevice { public: virtual ~IDevice() = default; [[nodiscard]] virtual auto is_valid() const noexcept -> bool = 0; };
class ICommandQueue { public: virtual ~ICommandQueue() = default; virtual void execute() = 0; virtual void wait_idle() = 0; };
class ISwapChain { public: virtual ~ISwapChain() = default; [[nodiscard]] virtual auto current_back_buffer_index() const -> u32 = 0; virtual void present() = 0; virtual void resize(u32 w, u32 h) = 0; [[nodiscard]] virtual auto width() const -> u32 = 0; [[nodiscard]] virtual auto height() const -> u32 = 0; };
class IBuffer { public: virtual ~IBuffer() = default; [[nodiscard]] virtual auto size() const -> usize = 0; };
class ITexture { public: virtual ~ITexture() = default; [[nodiscard]] virtual auto width() const -> u32 = 0; [[nodiscard]] virtual auto height() const -> u32 = 0; };
class IShader { public: virtual ~IShader() = default; };
class IPipelineState { public: virtual ~IPipelineState() = default; };

} // namespace okn::render
