#pragma once

#include <okn/core/api/types.hpp>
#include <okn/math/algebra/mat4.hpp>
#include <vector>

#if defined(_WIN32)
struct ID3D12Resource;
#endif

namespace okn::render {

struct BlasGeometryDesc {
    okn::core::u64 vertex_buffer = 0;
    okn::core::u64 vertex_count = 0;
    okn::core::u64 vertex_stride = 0;
    okn::core::u64 index_buffer = 0;
    okn::core::u64 index_count = 0;
    bool is_opaque = true;
};

struct BlasInstance {
    okn::math::Mat4 transform;
    okn::core::u32 blas_index = 0;
    okn::core::u32 instance_id = 0;
    okn::core::u32 hit_group_index = 0;
    okn::core::u32 flags = 0;
};

struct BlasBuildConfig {
    bool allow_update = false;
    bool allow_compaction = false;
    bool prefer_fast_trace = true;
};

struct TlasBuildConfig {
    okn::core::u32 max_instance_count = 1024;
    bool prefer_fast_trace = true;
};

class RtBlas {
public:
    RtBlas();
    ~RtBlas();

    RtBlas(const RtBlas&) = delete;
    RtBlas& operator=(const RtBlas&) = delete;
    RtBlas(RtBlas&&) noexcept = default;
    RtBlas& operator=(RtBlas&&) noexcept = default;

    void initialize(const BlasBuildConfig& config = {});
    void add_geometry(const BlasGeometryDesc& geo);
    void build();
    void update(const BlasGeometryDesc& geo);
    void shutdown();

    [[nodiscard]] auto is_built() const noexcept -> bool;
    [[nodiscard]] auto geometry_count() const noexcept -> okn::core::u32;

#if defined(_WIN32)
    [[nodiscard]] auto d3d12_resource() const -> ID3D12Resource*;
#endif

private:
    std::vector<BlasGeometryDesc> geometries_;
    BlasBuildConfig config_;
#if defined(_WIN32)
    ID3D12Resource* blas_resource_ = nullptr;
#endif
    bool built_ = false;
};

class RtTlas {
public:
    RtTlas();
    ~RtTlas();

    RtTlas(const RtTlas&) = delete;
    RtTlas& operator=(const RtTlas&) = delete;
    RtTlas(RtTlas&&) noexcept = default;
    RtTlas& operator=(RtTlas&&) noexcept = default;

    void initialize(const TlasBuildConfig& config = {});
    void add_instance(const BlasInstance& instance);
    void build();
    void update(const BlasInstance& instance, okn::core::u32 index);
    void shutdown();

    [[nodiscard]] auto is_built() const noexcept -> bool;
    [[nodiscard]] auto instance_count() const noexcept -> okn::core::u32;

#if defined(_WIN32)
    [[nodiscard]] auto d3d12_resource() const -> ID3D12Resource*;
#endif

private:
    std::vector<BlasInstance> instances_;
    TlasBuildConfig config_;
#if defined(_WIN32)
    ID3D12Resource* tlas_resource_ = nullptr;
#endif
    bool built_ = false;
};

} // namespace okn::render
