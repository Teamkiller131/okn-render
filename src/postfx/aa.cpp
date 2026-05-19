#include <okn/render/postfx/aa.hpp>

namespace okn::render {

Aa::Aa() = default;
Aa::~Aa() { shutdown(); }

void Aa::initialize(okn::core::u32 width, okn::core::u32 height, AAMethod method) {
    width_ = width;
    height_ = height;
    method_ = method;
    initialized_ = true;
}

void Aa::execute(okn::core::u32 /*input*/, okn::core::u32 /*output*/) {
    if (!initialized_) return;
}

void Aa::shutdown() {
    width_ = 0;
    height_ = 0;
    initialized_ = false;
}

void Aa::set_method(AAMethod method) noexcept { method_ = method; }
auto Aa::method() const noexcept -> AAMethod { return method_; }

} // namespace okn::render
