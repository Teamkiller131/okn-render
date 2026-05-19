#include <okn/render/postfx/ssr.hpp>

namespace okn::render {

Ssr::Ssr() = default;
Ssr::~Ssr() { shutdown(); }

void Ssr::initialize(okn::core::u32 width, okn::core::u32 height) {
    width_ = width;
    height_ = height;
    initialized_ = true;
}

void Ssr::execute(okn::core::u32 /*color*/, okn::core::u32 /*depth*/, okn::core::u32 /*normal*/, okn::core::u32 /*roughness*/, okn::core::u32 /*output*/) {
    if (!initialized_) return;
}

void Ssr::shutdown() {
    width_ = 0;
    height_ = 0;
    initialized_ = false;
}

void Ssr::set_max_steps(okn::core::u32 steps) noexcept { max_steps_ = steps; }
void Ssr::set_step_size(float size) noexcept { step_size_ = size; }
void Ssr::set_thickness(float thickness) noexcept { thickness_ = thickness; }
auto Ssr::max_steps() const noexcept -> okn::core::u32 { return max_steps_; }
auto Ssr::step_size() const noexcept -> float { return step_size_; }
auto Ssr::thickness() const noexcept -> float { return thickness_; }

} // namespace okn::render
