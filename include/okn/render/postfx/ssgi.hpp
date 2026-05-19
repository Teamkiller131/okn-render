#pragma once

#include <okn/core/api/types.hpp>

namespace okn::render {

class Ssgi {
public:
    Ssgi();
    ~Ssgi();

    Ssgi(const Ssgi&) = delete;
    Ssgi& operator=(const Ssgi&) = delete;
    Ssgi(Ssgi&&) noexcept = default;
    Ssgi& operator=(Ssgi&&) noexcept = default;

    void initialize(okn::core::u32 width, okn::core::u32 height);
    void execute(okn::core::u32 color, okn::core::u32 depth, okn::core::u32 normal, okn::core::u32 output);
    void shutdown();

    void set_ray_count(okn::core::u32 count) noexcept;
    void set_ray_step(float step) noexcept;
    void set_thickness(float thickness) noexcept;
    [[nodiscard]] auto ray_count() const noexcept -> okn::core::u32;
    [[nodiscard]] auto ray_step() const noexcept -> float;
    [[nodiscard]] auto thickness() const noexcept -> float;

private:
    okn::core::u32 width_ = 0;
    okn::core::u32 height_ = 0;
    okn::core::u32 ray_count_ = 16;
    float ray_step_ = 0.5f;
    float thickness_ = 0.1f;
    bool initialized_ = false;
};

} // namespace okn::render
