#include <okn/render/postfx/dof.hpp>

namespace okn::render {

Dof::Dof() = default;
Dof::~Dof() { shutdown(); }

void Dof::initialize(okn::core::u32 width, okn::core::u32 height) {
    width_ = width;
    height_ = height;
    initialized_ = true;
}

void Dof::execute(okn::core::u32 /*color*/, okn::core::u32 /*depth*/, okn::core::u32 /*coc*/, okn::core::u32 /*output*/) {
    if (!initialized_) return;
}

void Dof::shutdown() {
    width_ = 0;
    height_ = 0;
    initialized_ = false;
}

void Dof::set_focus_distance(float distance) noexcept { focus_distance_ = distance; }
void Dof::set_aperture(float aperture) noexcept { aperture_ = aperture; }
void Dof::set_focal_length(float length) noexcept { focal_length_ = length; }
auto Dof::focus_distance() const noexcept -> float { return focus_distance_; }
auto Dof::aperture() const noexcept -> float { return aperture_; }
auto Dof::focal_length() const noexcept -> float { return focal_length_; }

} // namespace okn::render
