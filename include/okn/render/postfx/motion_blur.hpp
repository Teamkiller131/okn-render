#pragma once

#include <okn/core/api/types.hpp>
#include <okn/math/algebra/vec2.hpp>

namespace okn::render {

class MotionBlur {
public:
    MotionBlur();
    ~MotionBlur();

    MotionBlur(const MotionBlur&) = delete;
    MotionBlur& operator=(const MotionBlur&) = delete;
    MotionBlur(MotionBlur&&) noexcept = default;
    MotionBlur& operator=(MotionBlur&&) noexcept = default;

    void initialize(okn::core::u32 width, okn::core::u32 height);
    void execute(okn::core::u32 color, okn::core::u32 velocity, okn::core::u32 depth, okn::core::u32 output);
    void shutdown();

    void set_sample_count(okn::core::u32 count) noexcept;
    void set_intensity(float intensity) noexcept;
    [[nodiscard]] auto sample_count() const noexcept -> okn::core::u32;
    [[nodiscard]] auto intensity() const noexcept -> float;

private:
    okn::core::u32 width_ = 0;
    okn::core::u32 height_ = 0;
    okn::core::u32 sample_count_ = 8;
    float intensity_ = 1.0f;
    bool initialized_ = false;
};

} // namespace okn::render
