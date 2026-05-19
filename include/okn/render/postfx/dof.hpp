#pragma once

#include <okn/core/api/types.hpp>

namespace okn::render {

class Dof {
public:
    Dof();
    ~Dof();

    Dof(const Dof&) = delete;
    Dof& operator=(const Dof&) = delete;
    Dof(Dof&&) noexcept = default;
    Dof& operator=(Dof&&) noexcept = default;

    void initialize(okn::core::u32 width, okn::core::u32 height);
    void execute(okn::core::u32 color, okn::core::u32 depth, okn::core::u32 coc, okn::core::u32 output);
    void shutdown();

    void set_focus_distance(float distance) noexcept;
    void set_aperture(float aperture) noexcept;
    void set_focal_length(float length) noexcept;
    [[nodiscard]] auto focus_distance() const noexcept -> float;
    [[nodiscard]] auto aperture() const noexcept -> float;
    [[nodiscard]] auto focal_length() const noexcept -> float;

private:
    okn::core::u32 width_ = 0;
    okn::core::u32 height_ = 0;
    float focus_distance_ = 5.0f;
    float aperture_ = 2.8f;
    float focal_length_ = 50.0f;
    bool initialized_ = false;
};

} // namespace okn::render
