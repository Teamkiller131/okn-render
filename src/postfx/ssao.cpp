#include <okn/render/postfx/ssao.hpp>

namespace okn::render {

Ssao::Ssao() = default;
Ssao::~Ssao() { shutdown(); }

void Ssao::initialize(okn::core::u32 width, okn::core::u32 height) {
    width_ = width;
    height_ = height;
    generate_kernel();
    initialized_ = true;
}

void Ssao::execute(okn::core::u32 /*depth*/, okn::core::u32 /*normal*/, okn::core::u32 /*output*/) {
    if (!initialized_) return;
}

void Ssao::shutdown() {
    width_ = 0;
    height_ = 0;
    kernel_buffer_ = 0;
    noise_texture_ = 0;
    initialized_ = false;
}

void Ssao::set_radius(float radius) noexcept { radius_ = radius; }
void Ssao::set_power(float power) noexcept { power_ = power; }
void Ssao::set_sample_count(okn::core::u32 count) noexcept { sample_count_ = count; }
auto Ssao::radius() const noexcept -> float { return radius_; }
auto Ssao::power() const noexcept -> float { return power_; }
auto Ssao::sample_count() const noexcept -> okn::core::u32 { return sample_count_; }

void Ssao::generate_kernel() {
    kernel_buffer_ = 1;
    noise_texture_ = 1;
}

} // namespace okn::render
