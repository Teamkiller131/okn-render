#pragma once

#include <okn/core/api/types.hpp>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace okn::render {

class Taa;
class Ssao;
class Ssgi;
class Ssr;
class Dof;
class MotionBlur;
class ColorGrading;
class Aa;

struct PostFxStep {
    std::string name;
    bool enabled = true;
    std::function<void()> execute_fn;
};

class PostFxChain {
public:
    PostFxChain();
    ~PostFxChain();

    PostFxChain(const PostFxChain&) = delete;
    PostFxChain& operator=(const PostFxChain&) = delete;
    PostFxChain(PostFxChain&&) noexcept = default;
    PostFxChain& operator=(PostFxChain&&) noexcept = default;

    void initialize(okn::core::u32 width, okn::core::u32 height);
    void execute(okn::core::u32 input, okn::core::u32 output, okn::core::u32 depth, okn::core::u32 normal, okn::core::u32 velocity);
    void shutdown();

    void add_step(std::string name, std::function<void()> fn);

    void enable_taa(bool enable) noexcept;
    void enable_ssao(bool enable) noexcept;
    void enable_ssgi(bool enable) noexcept;
    void enable_ssr(bool enable) noexcept;
    void enable_dof(bool enable) noexcept;
    void enable_motion_blur(bool enable) noexcept;
    void enable_color_grading(bool enable) noexcept;
    void enable_aa(bool enable) noexcept;

    [[nodiscard]] auto taa() noexcept -> Taa&;
    [[nodiscard]] auto ssao() noexcept -> Ssao&;
    [[nodiscard]] auto ssgi() noexcept -> Ssgi&;
    [[nodiscard]] auto ssr() noexcept -> Ssr&;
    [[nodiscard]] auto dof() noexcept -> Dof&;
    [[nodiscard]] auto motion_blur() noexcept -> MotionBlur&;
    [[nodiscard]] auto color_grading() noexcept -> ColorGrading&;
    [[nodiscard]] auto aa() noexcept -> Aa&;

    [[nodiscard]] auto width() const noexcept -> okn::core::u32;
    [[nodiscard]] auto height() const noexcept -> okn::core::u32;

private:
    okn::core::u32 width_ = 0;
    okn::core::u32 height_ = 0;
    std::unique_ptr<Taa> taa_;
    std::unique_ptr<Ssao> ssao_;
    std::unique_ptr<Ssgi> ssgi_;
    std::unique_ptr<Ssr> ssr_;
    std::unique_ptr<Dof> dof_;
    std::unique_ptr<MotionBlur> motion_blur_;
    std::unique_ptr<ColorGrading> color_grading_;
    std::unique_ptr<Aa> aa_;
    std::vector<PostFxStep> steps_;
    bool initialized_ = false;
};

} // namespace okn::render
