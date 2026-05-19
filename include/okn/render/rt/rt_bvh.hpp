#pragma once

#include <okn/core/api/types.hpp>

#if defined(_WIN32)
struct ID3D12Resource;
#endif

namespace okn::render {

struct BvhNode {
    okn::core::u32 left_child = 0;
    okn::core::u32 right_child = 0;
    okn::core::u32 first_primitive = 0;
    okn::core::u32 primitive_count = 0;
    float min_x = 0.0f;
    float min_y = 0.0f;
    float min_z = 0.0f;
    float max_x = 0.0f;
    float max_y = 0.0f;
    float max_z = 0.0f;
    bool is_leaf = false;
};

struct BvhBuildConfig {
    okn::core::u32 max_primitives_per_leaf = 4;
    okn::core::u32 max_depth = 32;
    bool use_sah = true;
};

class RtBvh {
public:
    RtBvh();
    ~RtBvh();

    RtBvh(const RtBvh&) = delete;
    RtBvh& operator=(const RtBvh&) = delete;
    RtBvh(RtBvh&&) noexcept = default;
    RtBvh& operator=(RtBvh&&) noexcept = default;

    void build(const float* vertices, okn::core::u32 vertex_count,
               const okn::core::u32* indices, okn::core::u32 index_count,
               const BvhBuildConfig& config = {});
    void update(const float* vertices, okn::core::u32 vertex_count);
    void shutdown();

    [[nodiscard]] auto nodes() const noexcept -> const std::vector<BvhNode>&;
    [[nodiscard]] auto node_count() const noexcept -> okn::core::usize;
    [[nodiscard]] auto is_built() const noexcept -> bool;

#if defined(_WIN32)
    [[nodiscard]] auto d3d12_resource() const -> ID3D12Resource*;
#endif

private:
    void subdivide(okn::core::u32 node_index, okn::core::u32 depth, const BvhBuildConfig& config);

    std::vector<BvhNode> nodes_;
    okn::core::u32 vertex_count_ = 0;
    okn::core::u32 index_count_ = 0;
#if defined(_WIN32)
    ID3D12Resource* bvh_buffer_ = nullptr;
#endif
    bool built_ = false;
};

} // namespace okn::render
