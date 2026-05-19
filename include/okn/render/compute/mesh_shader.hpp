#pragma once

#include <okn/core/api/types.hpp>
#include <vector>

#if defined(_WIN32)
struct ID3D12PipelineState;
#endif

namespace okn::render {

struct MeshletDesc {
    okn::core::u32 vertex_count = 0;
    okn::core::u32 primitive_count = 0;
    okn::core::u32 vertex_offset = 0;
    okn::core::u32 index_offset = 0;
};

struct MeshShaderConfig {
    okn::core::u32 max_vertices = 256;
    okn::core::u32 max_primitives = 256;
    okn::core::u32 thread_group_size = 32;
    bool use_task_shader = false;
};

class MeshShaderPipeline {
public:
    MeshShaderPipeline();
    ~MeshShaderPipeline();

    MeshShaderPipeline(const MeshShaderPipeline&) = delete;
    MeshShaderPipeline& operator=(const MeshShaderPipeline&) = delete;
    MeshShaderPipeline(MeshShaderPipeline&&) noexcept = default;
    MeshShaderPipeline& operator=(MeshShaderPipeline&&) noexcept = default;

    void initialize(const MeshShaderConfig& config = {});
    void set_mesh_shader(okn::core::u64 bytecode, okn::core::u64 bytecode_size);
    void set_task_shader(okn::core::u64 bytecode, okn::core::u64 bytecode_size);
    void set_amplification_shader(okn::core::u64 bytecode, okn::core::u64 bytecode_size);
    void compile();
    void dispatch_mesh(okn::core::u32 group_count_x, okn::core::u32 group_count_y, okn::core::u32 group_count_z);
    void shutdown();

    [[nodiscard]] auto config() const noexcept -> const MeshShaderConfig&;
    [[nodiscard]] auto is_compiled() const noexcept -> bool;

#if defined(_WIN32)
    [[nodiscard]] auto d3d12_pipeline() const -> ID3D12PipelineState*;
#endif

private:
    MeshShaderConfig config_;
    okn::core::u64 mesh_bytecode_ = 0;
    okn::core::u64 mesh_bytecode_size_ = 0;
    okn::core::u64 task_bytecode_ = 0;
    okn::core::u64 task_bytecode_size_ = 0;
    okn::core::u64 amp_bytecode_ = 0;
    okn::core::u64 amp_bytecode_size_ = 0;
#if defined(_WIN32)
    ID3D12PipelineState* pipeline_state_ = nullptr;
#endif
    bool compiled_ = false;
};

} // namespace okn::render
