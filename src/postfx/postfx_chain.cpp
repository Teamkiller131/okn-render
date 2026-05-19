#include <okn/render/postfx/postfx_chain.hpp>
#include <okn/render/postfx/taa.hpp>
#include <okn/render/postfx/ssao.hpp>
#include <okn/render/postfx/ssgi.hpp>
#include <okn/render/postfx/ssr.hpp>
#include <okn/render/postfx/dof.hpp>
#include <okn/render/postfx/motion_blur.hpp>
#include <okn/render/postfx/color_grading.hpp>
#include <okn/render/postfx/aa.hpp>

namespace okn::render {

PostFxChain::PostFxChain() = default;
PostFxChain::~PostFxChain() { shutdown(); }

void PostFxChain::initialize(okn::core::u32 width, okn::core::u32 height) {
    width_ = width;
    height_ = height;

    taa_ = std::make_unique<Taa>();
    taa_->initialize(width, height);

    ssao_ = std::make_unique<Ssao>();
    ssao_->initialize(width, height);

    ssgi_ = std::make_unique<Ssgi>();
    ssgi_->initialize(width, height);

    ssr_ = std::make_unique<Ssr>();
    ssr_->initialize(width, height);

    dof_ = std::make_unique<Dof>();
    dof_->initialize(width, height);

    motion_blur_ = std::make_unique<MotionBlur>();
    motion_blur_->initialize(width, height);

    color_grading_ = std::make_unique<ColorGrading>();
    color_grading_->initialize();

    aa_ = std::make_unique<Aa>();
    aa_->initialize(width, height);

    initialized_ = true;
}

void PostFxChain::execute(okn::core::u32 /*input*/, okn::core::u32 /*output*/, okn::core::u32 /*depth*/, okn::core::u32 /*normal*/, okn::core::u32 /*velocity*/) {
    if (!initialized_) return;

    for (const auto& step : steps_) {
        if (step.enabled && step.execute_fn) {
            step.execute_fn();
        }
    }
}

void PostFxChain::shutdown() {
    if (taa_) taa_->shutdown();
    if (ssao_) ssao_->shutdown();
    if (ssgi_) ssgi_->shutdown();
    if (ssr_) ssr_->shutdown();
    if (dof_) dof_->shutdown();
    if (motion_blur_) motion_blur_->shutdown();
    if (color_grading_) color_grading_->shutdown();
    if (aa_) aa_->shutdown();

    taa_.reset();
    ssao_.reset();
    ssgi_.reset();
    ssr_.reset();
    dof_.reset();
    motion_blur_.reset();
    color_grading_.reset();
    aa_.reset();
    steps_.clear();
    initialized_ = false;
}

void PostFxChain::add_step(std::string name, std::function<void()> fn) {
    steps_.push_back({std::move(name), true, std::move(fn)});
}

void PostFxChain::enable_taa(bool enable) noexcept { for (auto& s : steps_) { if (s.name == "taa") { s.enabled = enable; break; } } }
void PostFxChain::enable_ssao(bool enable) noexcept { for (auto& s : steps_) { if (s.name == "ssao") { s.enabled = enable; break; } } }
void PostFxChain::enable_ssgi(bool enable) noexcept { for (auto& s : steps_) { if (s.name == "ssgi") { s.enabled = enable; break; } } }
void PostFxChain::enable_ssr(bool enable) noexcept { for (auto& s : steps_) { if (s.name == "ssr") { s.enabled = enable; break; } } }
void PostFxChain::enable_dof(bool enable) noexcept { for (auto& s : steps_) { if (s.name == "dof") { s.enabled = enable; break; } } }
void PostFxChain::enable_motion_blur(bool enable) noexcept { for (auto& s : steps_) { if (s.name == "motion_blur") { s.enabled = enable; break; } } }
void PostFxChain::enable_color_grading(bool enable) noexcept { for (auto& s : steps_) { if (s.name == "color_grading") { s.enabled = enable; break; } } }
void PostFxChain::enable_aa(bool enable) noexcept { for (auto& s : steps_) { if (s.name == "aa") { s.enabled = enable; break; } } }

auto PostFxChain::taa() noexcept -> Taa& { return *taa_; }
auto PostFxChain::ssao() noexcept -> Ssao& { return *ssao_; }
auto PostFxChain::ssgi() noexcept -> Ssgi& { return *ssgi_; }
auto PostFxChain::ssr() noexcept -> Ssr& { return *ssr_; }
auto PostFxChain::dof() noexcept -> Dof& { return *dof_; }
auto PostFxChain::motion_blur() noexcept -> MotionBlur& { return *motion_blur_; }
auto PostFxChain::color_grading() noexcept -> ColorGrading& { return *color_grading_; }
auto PostFxChain::aa() noexcept -> Aa& { return *aa_; }

auto PostFxChain::width() const noexcept -> okn::core::u32 { return width_; }
auto PostFxChain::height() const noexcept -> okn::core::u32 { return height_; }

} // namespace okn::render
