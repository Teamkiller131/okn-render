#pragma once
#include <okn/core/api/types.hpp>
#include <okn/math/algebra/vec2.hpp>
#include <okn/math/algebra/vec3.hpp>
#include <okn/math/algebra/mat4.hpp>
#include <okn/math/algebra/quat.hpp>
#include <okn/math/color/color.hpp>
namespace okn::render {
using okn::core::u32;using okn::core::u64;using okn::core::f32;using okn::core::usize;
using okn::core::i32;using okn::math::Vec2;using okn::math::Vec3;using okn::math::Mat4;using okn::math::Quat;
enum class BufferType:u32{kVertex=0,kIndex,kConstant,kStructured,kUpload,kReadback};
enum class TextureFormat:u32{kR8_UNORM=0,kRG8_UNORM,kRGBA8_UNORM,kRGBA8_SRGB,kR16_FLOAT,kR32_FLOAT,kD32_FLOAT,kBC1,kBC3,kBC5,kBC7};
struct Viewport{f32 x=0,y=0,w=1920,h=1080,min_depth=0,max_depth=1;};
struct ScissorRect{i32 left=0,top=0,right=1920,bottom=1080;};
struct VertexPNT{Vec3 position{};Vec3 normal{};Vec2 texcoord{};};
class IDevice{public:virtual ~IDevice()=default;[[nodiscard]]virtual auto is_valid()const noexcept->bool=0;};
class ICommandQueue{public:virtual ~ICommandQueue()=default;virtual void execute()=0;virtual void wait_idle()=0;};
class ISwapChain{public:virtual ~ISwapChain()=default;[[nodiscard]]virtual auto current_back_buffer_index()const->u32=0;virtual void present()=0;virtual void resize(u32,u32)=0;[[nodiscard]]virtual auto width()const->u32=0;[[nodiscard]]virtual auto height()const->u32=0;};
class IBuffer{public:virtual ~IBuffer()=default;[[nodiscard]]virtual auto size()const->usize=0;};
class ITexture{public:virtual ~ITexture()=default;[[nodiscard]]virtual auto width()const->u32=0;[[nodiscard]]virtual auto height()const->u32=0;};
class IShader{public:virtual ~IShader()=default;};
class IPipelineState{public:virtual ~IPipelineState()=default;};
}