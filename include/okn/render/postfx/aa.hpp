#pragma once

#include <okn/core/api/types.hpp>

namespace okn::render {

enum class AAMethod : okn::core::u32 {
    kNone = 0,
    kFxaa,
    kSmaa,
};

class Aa {
public:
    Aa();
    ~Aa();

    Aa(const Aa&) = delete;
    Aa& operator=(const Aa&) = delete;
    Aa(Aa&&) noexcept = default;
    Aa& operator=(Aa&&) noexcept = default;

    void initialize(okn::core::u32 width, okn::core::u32 height, AAMethod method = AAMethod::kFxaa);
    void execute(okn::core::u32 input, okn::core::u32 output);
    void shutdown();

    void set_method(AAMethod method) noexcept;
    [[nodiscard]] auto method() const noexcept -> AAMethod;

private:
    okn::core::u32 width_ = 0;
    okn::core::u32 height_ = 0;
    AAMethod method_ = AAMethod::kFxaa;
    bool initialized_ = false;
};

} // namespace okn::render
