#include <okn/render/rt/rt_shader_table.hpp>

#if defined(_WIN32)
#include <d3d12.h>
#endif

namespace okn::render {

RtShaderTable::RtShaderTable() = default;
RtShaderTable::~RtShaderTable() { shutdown(); }

void RtShaderTable::initialize(okn::core::u32 /*record_count*/) {
    shutdown();
    record_stride_ = 64;
    ray_gen_records_.reserve(1);
    miss_records_.reserve(8);
    hit_group_records_.reserve(64);
}

void RtShaderTable::set_ray_gen_record(okn::core::u32 /*index*/, const ShaderRecord& record) {
    ray_gen_records_.push_back(record);
}

void RtShaderTable::set_miss_record(okn::core::u32 /*index*/, const ShaderRecord& record) {
    miss_records_.push_back(record);
}

void RtShaderTable::set_hit_group_record(okn::core::u32 /*index*/, const ShaderRecord& record) {
    hit_group_records_.push_back(record);
}

void RtShaderTable::commit() {
    committed_ = true;
}

void RtShaderTable::shutdown() {
    ray_gen_records_.clear();
    miss_records_.clear();
    hit_group_records_.clear();
#if defined(_WIN32)
    ray_gen_count_ = 0;
    miss_count_ = 0;
    hit_group_count_ = 0;
    ray_gen_gpu_address_ = 0;
    miss_gpu_address_ = 0;
    hit_group_gpu_address_ = 0;
    if (shader_table_buffer_) {
        shader_table_buffer_->Release();
        shader_table_buffer_ = nullptr;
    }
#endif
    record_stride_ = 0;
    committed_ = false;
}

auto RtShaderTable::ray_gen_count() const noexcept -> okn::core::u32 {
    return static_cast<okn::core::u32>(ray_gen_records_.size());
}

auto RtShaderTable::miss_count() const noexcept -> okn::core::u32 {
    return static_cast<okn::core::u32>(miss_records_.size());
}

auto RtShaderTable::hit_group_count() const noexcept -> okn::core::u32 {
    return static_cast<okn::core::u32>(hit_group_records_.size());
}

auto RtShaderTable::record_stride() const noexcept -> okn::core::u32 {
    return record_stride_;
}

#if defined(_WIN32)
auto RtShaderTable::d3d12_shader_table() const -> ID3D12Resource* { return shader_table_buffer_; }
auto RtShaderTable::d3d12_ray_gen_address() const -> okn::core::u64 { return ray_gen_gpu_address_; }
auto RtShaderTable::d3d12_miss_address() const -> okn::core::u64 { return miss_gpu_address_; }
auto RtShaderTable::d3d12_hit_group_address() const -> okn::core::u64 { return hit_group_gpu_address_; }
#endif

} // namespace okn::render
