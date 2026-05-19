#pragma once

#include <okn/core/api/types.hpp>

namespace okn::render {

class Ssr {
public:
    Ssr();
    ~Ssr();

    Ssr(const Ssr&) = delete;
    Ssr& operator=(const Ssr&) = delete;
    Ssr(Ssr&&) noexcept = default;
    Ssr& operator=(Ssr&&) noexcept = default;

    void initialize(okn::core::u32 width, okn::core::u32 height);
    void execute(okn::core::u32 color, okn::core::u32 depth, okn::core::u32 normal, okn::core::u32 roughness, okn::core::u32 output);
    void shutdown();

    void set_max_steps(okn::core::u32 steps) noexcept;
    void set_step_size(float size) noexcept;
    void set_thickness(float thickness) noexcept;
    [[nodiscard]] auto max_steps() const noexcept -> okn::core::u32;
    [[nodiscard]] auto step_size() const noexcept -> float;
    [[nodiscard]] auto thickness() const noexcept -> float;

private:
    okn::core::u32 width_ = 0;
    okn::core::u32 height_ = 0;
    okn::core::u32 max_steps_ = 64;
    float step_size_ = 0.5f;
    float thickness_ = 0.1f;
    bool initialized_ = false;
};

} // namespace okn::render
