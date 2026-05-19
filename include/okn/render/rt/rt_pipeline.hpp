#pragma once

#include <okn/core/api/types.hpp>
#include <vector>
#include <string>

#if defined(_WIN32)
struct ID3D12StateObject;
struct ID3D12RootSignature;
#endif

namespace okn::render {

struct RtShaderLibrary {
    std::string name;
    okn::core::u64 bytecode = 0;
    okn::core::u64 bytecode_size = 0;
};

struct RtHitGroup {
    std::string name;
    std::string closest_hit;
    std::string any_hit;
    std::string intersection;
};

struct RtPipelineConfig {
    okn::core::u32 max_recursion_depth = 2;
    okn::core::u32 max_payload_size = 32;
    okn::core::u32 max_attribute_size = 8;
};

class RtPipeline {
public:
    RtPipeline();
    ~RtPipeline();

    RtPipeline(const RtPipeline&) = delete;
    RtPipeline& operator=(const RtPipeline&) = delete;
    RtPipeline(RtPipeline&&) noexcept = default;
    RtPipeline& operator=(RtPipeline&&) noexcept = default;

    void initialize(const RtPipelineConfig& config = {});
    void add_shader_library(const RtShaderLibrary& lib);
    void add_hit_group(const RtHitGroup& group);
    void add_miss_shader(const std::string& name, const std::string& export_name);
    void compile();
    void shutdown();

    [[nodiscard]] auto is_compiled() const noexcept -> bool;
    [[nodiscard]] auto config() const noexcept -> const RtPipelineConfig&;

#if defined(_WIN32)
    [[nodiscard]] auto d3d12_state_object() const -> ID3D12StateObject*;
    [[nodiscard]] auto d3d12_root_signature() const -> ID3D12RootSignature*;
#endif

private:
    RtPipelineConfig config_;
    std::vector<RtShaderLibrary> shader_libraries_;
    std::vector<RtHitGroup> hit_groups_;
    std::vector<std::string> miss_shaders_;
#if defined(_WIN32)
    ID3D12StateObject* state_object_ = nullptr;
    ID3D12RootSignature* root_signature_ = nullptr;
#endif
    bool compiled_ = false;
};

} // namespace okn::render
