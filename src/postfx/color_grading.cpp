#include <okn/render/postfx/color_grading.hpp>

namespace okn::render {

ColorGrading::ColorGrading() = default;
ColorGrading::~ColorGrading() { shutdown(); }

void ColorGrading::initialize() {
    lut_texture_ = 1;
    initialized_ = true;
}

void ColorGrading::execute(okn::core::u32 /*input*/, okn::core::u32 /*output*/) {
    if (!initialized_) return;
}

void ColorGrading::shutdown() {
    lut_texture_ = 0;
    initialized_ = false;
}

void ColorGrading::set_exposure(float exposure) noexcept { exposure_ = exposure; }
void ColorGrading::set_contrast(float contrast) noexcept { contrast_ = contrast; }
void ColorGrading::set_saturation(float saturation) noexcept { saturation_ = saturation; }
void ColorGrading::set_lift(okn::math::Vec4 lift) noexcept { lift_ = lift; }
void ColorGrading::set_gamma(okn::math::Vec4 gamma) noexcept { gamma_ = gamma; }
void ColorGrading::set_gain(okn::math::Vec4 gain) noexcept { gain_ = gain; }

auto ColorGrading::exposure() const noexcept -> float { return exposure_; }
auto ColorGrading::contrast() const noexcept -> float { return contrast_; }
auto ColorGrading::saturation() const noexcept -> float { return saturation_; }
auto ColorGrading::lift() const noexcept -> okn::math::Vec4 { return lift_; }
auto ColorGrading::gamma() const noexcept -> okn::math::Vec4 { return gamma_; }
auto ColorGrading::gain() const noexcept -> okn::math::Vec4 { return gain_; }

} // namespace okn::render
