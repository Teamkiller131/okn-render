#include <okn/render/postfx/motion_blur.hpp>

namespace okn::render {

MotionBlur::MotionBlur() = default;
MotionBlur::~MotionBlur() { shutdown(); }

void MotionBlur::initialize(okn::core::u32 width, okn::core::u32 height) {
    width_ = width;
    height_ = height;
    initialized_ = true;
}

void MotionBlur::execute(okn::core::u32 /*color*/, okn::core::u32 /*velocity*/, okn::core::u32 /*depth*/, okn::core::u32 /*output*/) {
    if (!initialized_) return;
}

void MotionBlur::shutdown() {
    width_ = 0;
    height_ = 0;
    initialized_ = false;
}

void MotionBlur::set_sample_count(okn::core::u32 count) noexcept { sample_count_ = count; }
void MotionBlur::set_intensity(float intensity) noexcept { intensity_ = intensity; }
auto MotionBlur::sample_count() const noexcept -> okn::core::u32 { return sample_count_; }
auto MotionBlur::intensity() const noexcept -> float { return intensity_; }

} // namespace okn::render
