#pragma once

#include <okn/core/api/types.hpp>
#include <vector>
#include <string>

#if defined(_WIN32)
struct ID3D12Resource;
#endif

namespace okn::render {

struct ShaderRecord {
    okn::core::u64 shader_identifier[4];
    okn::core::u64 local_root_arguments[8];
    okn::core::u32 local_root_argument_count = 0;
};

struct ShaderTableEntry {
    std::string shader_export;
    std::string hit_group;
    ShaderRecord record;
};

class RtShaderTable {
public:
    RtShaderTable();
    ~RtShaderTable();

    RtShaderTable(const RtShaderTable&) = delete;
    RtShaderTable& operator=(const RtShaderTable&) = delete;
    RtShaderTable(RtShaderTable&&) noexcept = default;
    RtShaderTable& operator=(RtShaderTable&&) noexcept = default;

    void initialize(okn::core::u32 record_count);
    void set_ray_gen_record(okn::core::u32 index, const ShaderRecord& record);
    void set_miss_record(okn::core::u32 index, const ShaderRecord& record);
    void set_hit_group_record(okn::core::u32 index, const ShaderRecord& record);
    void commit();
    void shutdown();

    [[nodiscard]] auto ray_gen_count() const noexcept -> okn::core::u32;
    [[nodiscard]] auto miss_count() const noexcept -> okn::core::u32;
    [[nodiscard]] auto hit_group_count() const noexcept -> okn::core::u32;
    [[nodiscard]] auto record_stride() const noexcept -> okn::core::u32;

#if defined(_WIN32)
    [[nodiscard]] auto d3d12_shader_table() const -> ID3D12Resource*;
    [[nodiscard]] auto d3d12_ray_gen_address() const -> okn::core::u64;
    [[nodiscard]] auto d3d12_miss_address() const -> okn::core::u64;
    [[nodiscard]] auto d3d12_hit_group_address() const -> okn::core::u64;
#endif

private:
    std::vector<ShaderRecord> ray_gen_records_;
    std::vector<ShaderRecord> miss_records_;
    std::vector<ShaderRecord> hit_group_records_;
    okn::core::u32 record_stride_ = 0;
#if defined(_WIN32)
    ID3D12Resource* shader_table_buffer_ = nullptr;
    okn::core::u64 ray_gen_gpu_address_ = 0;
    okn::core::u64 miss_gpu_address_ = 0;
    okn::core::u64 hit_group_gpu_address_ = 0;
    okn::core::u32 ray_gen_count_ = 0;
    okn::core::u32 miss_count_ = 0;
    okn::core::u32 hit_group_count_ = 0;
#endif
    bool committed_ = false;
};

} // namespace okn::render
