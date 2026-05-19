#pragma once

#include <okn/core/api/types.hpp>
#include <okn/math/algebra/vec2.hpp>

namespace okn::render {

class Taa {
public:
    Taa();
    ~Taa();

    Taa(const Taa&) = delete;
    Taa& operator=(const Taa&) = delete;
    Taa(Taa&&) noexcept = default;
    Taa& operator=(Taa&&) noexcept = default;

    void initialize(okn::core::u32 width, okn::core::u32 height);
    void execute(okn::core::u32 color_input, okn::core::u32 motion_vectors, okn::core::u32 depth, okn::core::u32 output);
    void shutdown();

    void set_jitter(okn::math::Vec2 jitter) noexcept;
    void set_feedback(float feedback) noexcept;
    [[nodiscard]] auto jitter() const noexcept -> okn::math::Vec2;
    [[nodiscard]] auto feedback() const noexcept -> float;

private:
    okn::core::u32 width_ = 0;
    okn::core::u32 height_ = 0;
    okn::math::Vec2 jitter_{};
    float feedback_ = 0.9f;
    okn::core::u32 history_buffer_ = 0;
    bool initialized_ = false;
};

} // namespace okn::render
