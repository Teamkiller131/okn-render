#pragma once

#include <okn/core/api/types.hpp>

namespace okn::render {

class Ssao {
public:
    Ssao();
    ~Ssao();

    Ssao(const Ssao&) = delete;
    Ssao& operator=(const Ssao&) = delete;
    Ssao(Ssao&&) noexcept = default;
    Ssao& operator=(Ssao&&) noexcept = default;

    void initialize(okn::core::u32 width, okn::core::u32 height);
    void execute(okn::core::u32 depth, okn::core::u32 normal, okn::core::u32 output);
    void shutdown();

    void set_radius(float radius) noexcept;
    void set_power(float power) noexcept;
    void set_sample_count(okn::core::u32 count) noexcept;
    [[nodiscard]] auto radius() const noexcept -> float;
    [[nodiscard]] auto power() const noexcept -> float;
    [[nodiscard]] auto sample_count() const noexcept -> okn::core::u32;

    void generate_kernel();

private:
    okn::core::u32 width_ = 0;
    okn::core::u32 height_ = 0;
    float radius_ = 0.5f;
    float power_ = 2.0f;
    okn::core::u32 sample_count_ = 32;
    okn::core::u32 kernel_buffer_ = 0;
    okn::core::u32 noise_texture_ = 0;
    bool initialized_ = false;
};

} // namespace okn::render
