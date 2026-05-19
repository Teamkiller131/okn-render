#include <okn/render/postfx/taa.hpp>

namespace okn::render {

Taa::Taa() = default;
Taa::~Taa() { shutdown(); }

void Taa::initialize(okn::core::u32 width, okn::core::u32 height) {
    width_ = width;
    height_ = height;
    history_buffer_ = 1;
    initialized_ = true;
}

void Taa::execute(okn::core::u32 /*color_input*/, okn::core::u32 /*motion_vectors*/, okn::core::u32 /*depth*/, okn::core::u32 /*output*/) {
    if (!initialized_) return;
}

void Taa::shutdown() {
    width_ = 0;
    height_ = 0;
    history_buffer_ = 0;
    initialized_ = false;
}

void Taa::set_jitter(okn::math::Vec2 jitter) noexcept { jitter_ = jitter; }
void Taa::set_feedback(float feedback) noexcept { feedback_ = feedback; }
auto Taa::jitter() const noexcept -> okn::math::Vec2 { return jitter_; }
auto Taa::feedback() const noexcept -> float { return feedback_; }

} // namespace okn::render
