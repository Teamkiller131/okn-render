#pragma once

#include <okn/core/api/types.hpp>
#include <okn/math/algebra/vec4.hpp>

namespace okn::render {

class ColorGrading {
public:
    ColorGrading();
    ~ColorGrading();

    ColorGrading(const ColorGrading&) = delete;
    ColorGrading& operator=(const ColorGrading&) = delete;
    ColorGrading(ColorGrading&&) noexcept = default;
    ColorGrading& operator=(ColorGrading&&) noexcept = default;

    void initialize();
    void execute(okn::core::u32 input, okn::core::u32 output);
    void shutdown();

    void set_exposure(float exposure) noexcept;
    void set_contrast(float contrast) noexcept;
    void set_saturation(float saturation) noexcept;
    void set_lift(okn::math::Vec4 lift) noexcept;
    void set_gamma(okn::math::Vec4 gamma) noexcept;
    void set_gain(okn::math::Vec4 gain) noexcept;
    [[nodiscard]] auto exposure() const noexcept -> float;
    [[nodiscard]] auto contrast() const noexcept -> float;
    [[nodiscard]] auto saturation() const noexcept -> float;
    [[nodiscard]] auto lift() const noexcept -> okn::math::Vec4;
    [[nodiscard]] auto gamma() const noexcept -> okn::math::Vec4;
    [[nodiscard]] auto gain() const noexcept -> okn::math::Vec4;

private:
    float exposure_ = 1.0f;
    float contrast_ = 1.0f;
    float saturation_ = 1.0f;
    okn::math::Vec4 lift_{};
    okn::math::Vec4 gamma_{1.0f, 1.0f, 1.0f, 1.0f};
    okn::math::Vec4 gain_{1.0f, 1.0f, 1.0f, 1.0f};
    okn::core::u32 lut_texture_ = 0;
    bool initialized_ = false;
};

} // namespace okn::render
