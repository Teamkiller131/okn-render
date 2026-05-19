#include <okn/render/compute/compute_dispatch.hpp>

#if defined(_WIN32)
#include <d3d12.h>
#endif

namespace okn::render {

ComputeDispatch::ComputeDispatch() = default;
ComputeDispatch::~ComputeDispatch() { shutdown(); }

void ComputeDispatch::initialize(const ComputeDispatchDesc& desc) {
    shutdown();
    desc_ = desc;
    initialized_ = true;
}

void ComputeDispatch::set_shader(okn::core::u64 bytecode, okn::core::u64 bytecode_size) {
    shader_bytecode_ = bytecode;
    shader_bytecode_size_ = bytecode_size;
}

void ComputeDispatch::set_root_constants(okn::core::u32 /*index*/, const void* /*data*/, okn::core::u32 /*size*/) {
}

void ComputeDispatch::set_srv(okn::core::u32 /*index*/, okn::core::u64 /*gpu_address*/) {
}

void ComputeDispatch::set_uav(okn::core::u32 /*index*/, okn::core::u64 /*gpu_address*/) {
}

void ComputeDispatch::set_cbv(okn::core::u32 /*index*/, okn::core::u64 /*gpu_address*/) {
}

void ComputeDispatch::dispatch(okn::core::u32 /*x*/, okn::core::u32 /*y*/, okn::core::u32 /*z*/) {
}

void ComputeDispatch::dispatch_indirect(okn::core::u64 /*argument_buffer*/, okn::core::u64 /*offset*/) {
}

void ComputeDispatch::shutdown() {
    shader_bytecode_ = 0;
    shader_bytecode_size_ = 0;
#if defined(_WIN32)
    if (pipeline_state_) {
        pipeline_state_->Release();
        pipeline_state_ = nullptr;
    }
    if (root_signature_) {
        root_signature_->Release();
        root_signature_ = nullptr;
    }
#endif
    initialized_ = false;
}

auto ComputeDispatch::desc() const noexcept -> const ComputeDispatchDesc& { return desc_; }
auto ComputeDispatch::is_initialized() const noexcept -> bool { return initialized_; }

#if defined(_WIN32)
auto ComputeDispatch::d3d12_pipeline() const -> ID3D12PipelineState* { return pipeline_state_; }
auto ComputeDispatch::d3d12_root_signature() const -> ID3D12RootSignature* { return root_signature_; }
#endif

} // namespace okn::render
