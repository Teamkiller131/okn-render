#include <okn/render/postfx/ssgi.hpp>

namespace okn::render {

Ssgi::Ssgi() = default;
Ssgi::~Ssgi() { shutdown(); }

void Ssgi::initialize(okn::core::u32 width, okn::core::u32 height) {
    width_ = width;
    height_ = height;
    initialized_ = true;
}

void Ssgi::execute(okn::core::u32 /*color*/, okn::core::u32 /*depth*/, okn::core::u32 /*normal*/, okn::core::u32 /*output*/) {
    if (!initialized_) return;
}

void Ssgi::shutdown() {
    width_ = 0;
    height_ = 0;
    initialized_ = false;
}

void Ssgi::set_ray_count(okn::core::u32 count) noexcept { ray_count_ = count; }
void Ssgi::set_ray_step(float step) noexcept { ray_step_ = step; }
void Ssgi::set_thickness(float thickness) noexcept { thickness_ = thickness; }
auto Ssgi::ray_count() const noexcept -> okn::core::u32 { return ray_count_; }
auto Ssgi::ray_step() const noexcept -> float { return ray_step_; }
auto Ssgi::thickness() const noexcept -> float { return thickness_; }

} // namespace okn::render
