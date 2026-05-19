#include <okn/render/compute/mesh_shader.hpp>

#if defined(_WIN32)
#include <d3d12.h>
#endif

namespace okn::render {

MeshShaderPipeline::MeshShaderPipeline() = default;
MeshShaderPipeline::~MeshShaderPipeline() { shutdown(); }

void MeshShaderPipeline::initialize(const MeshShaderConfig& config) {
    shutdown();
    config_ = config;
}

void MeshShaderPipeline::set_mesh_shader(okn::core::u64 bytecode, okn::core::u64 bytecode_size) {
    mesh_bytecode_ = bytecode;
    mesh_bytecode_size_ = bytecode_size;
}

void MeshShaderPipeline::set_task_shader(okn::core::u64 bytecode, okn::core::u64 bytecode_size) {
    task_bytecode_ = bytecode;
    task_bytecode_size_ = bytecode_size;
    config_.use_task_shader = true;
}

void MeshShaderPipeline::set_amplification_shader(okn::core::u64 bytecode, okn::core::u64 bytecode_size) {
    amp_bytecode_ = bytecode;
    amp_bytecode_size_ = bytecode_size;
}

void MeshShaderPipeline::compile() {
    if (compiled_) return;
    compiled_ = true;
}

void MeshShaderPipeline::dispatch_mesh(okn::core::u32 /*group_count_x*/, okn::core::u32 /*group_count_y*/, okn::core::u32 /*group_count_z*/) {
    if (!compiled_) return;
}

void MeshShaderPipeline::shutdown() {
    mesh_bytecode_ = 0;
    mesh_bytecode_size_ = 0;
    task_bytecode_ = 0;
    task_bytecode_size_ = 0;
    amp_bytecode_ = 0;
    amp_bytecode_size_ = 0;
#if defined(_WIN32)
    if (pipeline_state_) {
        pipeline_state_->Release();
        pipeline_state_ = nullptr;
    }
#endif
    compiled_ = false;
}

auto MeshShaderPipeline::config() const noexcept -> const MeshShaderConfig& { return config_; }
auto MeshShaderPipeline::is_compiled() const noexcept -> bool { return compiled_; }

#if defined(_WIN32)
auto MeshShaderPipeline::d3d12_pipeline() const -> ID3D12PipelineState* { return pipeline_state_; }
#endif

} // namespace okn::render
