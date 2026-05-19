#include <okn/render/rt/rt_bvh.hpp>

#if defined(_WIN32)
#include <d3d12.h>
#endif

namespace okn::render {

RtBvh::RtBvh() = default;
RtBvh::~RtBvh() { shutdown(); }

void RtBvh::build(const float* /*vertices*/, okn::core::u32 vertex_count,
                  const okn::core::u32* /*indices*/, okn::core::u32 index_count,
                  const BvhBuildConfig& config) {
    shutdown();

    vertex_count_ = vertex_count;
    index_count_ = index_count;

    okn::core::u32 node_capacity = 2 * vertex_count / config.max_primitives_per_leaf + 1;
    nodes_.reserve(node_capacity);
    nodes_.emplace_back();
    nodes_.back().is_leaf = false;

    subdivide(0, 0, config);

    built_ = true;
}

void RtBvh::update(const float* /*vertices*/, okn::core::u32 /*vertex_count*/) {
    if (!built_) return;
}

void RtBvh::shutdown() {
    nodes_.clear();
    vertex_count_ = 0;
    index_count_ = 0;
#if defined(_WIN32)
    if (bvh_buffer_) {
        bvh_buffer_->Release();
        bvh_buffer_ = nullptr;
    }
#endif
    built_ = false;
}

auto RtBvh::nodes() const noexcept -> const std::vector<BvhNode>& { return nodes_; }
auto RtBvh::node_count() const noexcept -> okn::core::usize { return nodes_.size(); }
auto RtBvh::is_built() const noexcept -> bool { return built_; }

#if defined(_WIN32)
auto RtBvh::d3d12_resource() const -> ID3D12Resource* { return bvh_buffer_; }
#endif

void RtBvh::subdivide(okn::core::u32 node_index, okn::core::u32 depth, const BvhBuildConfig& /*config*/) {
    if (depth > 32 || node_index >= nodes_.size()) return;

    nodes_[node_index].is_leaf = true;
}

} // namespace okn::render
