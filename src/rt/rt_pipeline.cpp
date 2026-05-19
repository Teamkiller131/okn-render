#include <okn/render/rt/rt_pipeline.hpp>

#if defined(_WIN32)
#include <d3d12.h>
#endif

namespace okn::render {

RtPipeline::RtPipeline() = default;
RtPipeline::~RtPipeline() { shutdown(); }

void RtPipeline::initialize(const RtPipelineConfig& config) {
    shutdown();
    config_ = config;
    compiled_ = false;
}

void RtPipeline::add_shader_library(const RtShaderLibrary& lib) {
    shader_libraries_.push_back(lib);
}

void RtPipeline::add_hit_group(const RtHitGroup& group) {
    hit_groups_.push_back(group);
}

void RtPipeline::add_miss_shader(const std::string& name, const std::string& /*export_name*/) {
    miss_shaders_.push_back(name);
}

void RtPipeline::compile() {
    if (compiled_) return;
    compiled_ = true;
}

void RtPipeline::shutdown() {
    shader_libraries_.clear();
    hit_groups_.clear();
    miss_shaders_.clear();
#if defined(_WIN32)
    if (state_object_) {
        state_object_->Release();
        state_object_ = nullptr;
    }
    if (root_signature_) {
        root_signature_->Release();
        root_signature_ = nullptr;
    }
#endif
    compiled_ = false;
}

auto RtPipeline::is_compiled() const noexcept -> bool { return compiled_; }
auto RtPipeline::config() const noexcept -> const RtPipelineConfig& { return config_; }

#if defined(_WIN32)
auto RtPipeline::d3d12_state_object() const -> ID3D12StateObject* { return state_object_; }
auto RtPipeline::d3d12_root_signature() const -> ID3D12RootSignature* { return root_signature_; }
#endif

} // namespace okn::render
