#pragma once

#include <okn/core/api/types.hpp>

#if defined(_WIN32)
struct ID3D12PipelineState;
struct ID3D12RootSignature;
struct ID3D12CommandList;
#endif

namespace okn::render {

struct ComputeDispatchDesc {
    okn::core::u32 group_count_x = 1;
    okn::core::u32 group_count_y = 1;
    okn::core::u32 group_count_z = 1;
    okn::core::u32 thread_group_size_x = 64;
    okn::core::u32 thread_group_size_y = 1;
    okn::core::u32 thread_group_size_z = 1;
};

class ComputeDispatch {
public:
    ComputeDispatch();
    ~ComputeDispatch();

    ComputeDispatch(const ComputeDispatch&) = delete;
    ComputeDispatch& operator=(const ComputeDispatch&) = delete;
    ComputeDispatch(ComputeDispatch&&) noexcept = default;
    ComputeDispatch& operator=(ComputeDispatch&&) noexcept = default;

    void initialize(const ComputeDispatchDesc& desc = {});
    void set_shader(okn::core::u64 bytecode, okn::core::u64 bytecode_size);
    void set_root_constants(okn::core::u32 index, const void* data, okn::core::u32 size);
    void set_srv(okn::core::u32 index, okn::core::u64 gpu_address);
    void set_uav(okn::core::u32 index, okn::core::u64 gpu_address);
    void set_cbv(okn::core::u32 index, okn::core::u64 gpu_address);
    void dispatch(okn::core::u32 x, okn::core::u32 y, okn::core::u32 z);
    void dispatch_indirect(okn::core::u64 argument_buffer, okn::core::u64 offset);
    void shutdown();

    [[nodiscard]] auto desc() const noexcept -> const ComputeDispatchDesc&;
    [[nodiscard]] auto is_initialized() const noexcept -> bool;

#if defined(_WIN32)
    [[nodiscard]] auto d3d12_pipeline() const -> ID3D12PipelineState*;
    [[nodiscard]] auto d3d12_root_signature() const -> ID3D12RootSignature*;
#endif

private:
    ComputeDispatchDesc desc_;
    okn::core::u64 shader_bytecode_ = 0;
    okn::core::u64 shader_bytecode_size_ = 0;
#if defined(_WIN32)
    ID3D12PipelineState* pipeline_state_ = nullptr;
    ID3D12RootSignature* root_signature_ = nullptr;
#endif
    bool initialized_ = false;
};

} // namespace okn::render
