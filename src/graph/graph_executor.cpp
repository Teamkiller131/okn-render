#include <okn/render/graph/graph_executor.hpp>

namespace okn::render {

GraphExecutor::GraphExecutor() = default;
GraphExecutor::~GraphExecutor() = default;

void GraphExecutor::prepare(RenderGraph& graph) {
    graph_ = &graph;
    graph_->compile();

    barriers_.clear();
    per_pass_barriers_.clear();

    if (!pool_) {
        pool_ = std::make_unique<GraphResourcePool>();
    }
    pool_->reset();

    for (const auto& [name, resource] : graph_->resources()) {
        if (resource.is_transient) {
            static_cast<void>(pool_->allocate(resource.size));
        }
    }

    prepared_ = true;
}

void GraphExecutor::execute() {
    if (!prepared_ || !graph_) return;
    graph_->execute();
}

void GraphExecutor::reset() {
    graph_ = nullptr;
    barriers_.clear();
    per_pass_barriers_.clear();
    if (pool_) pool_->reset();
    prepared_ = false;
}

auto GraphExecutor::barriers() const noexcept -> const std::vector<GraphBarrier>& {
    return barriers_;
}

auto GraphExecutor::pool() noexcept -> GraphResourcePool& {
    if (!pool_) pool_ = std::make_unique<GraphResourcePool>();
    return *pool_;
}

void GraphExecutor::insert_barriers(okn::core::u32 pass_index) {
    if (!graph_) return;

    const auto& passes = graph_->passes();
    if (pass_index >= passes.size()) return;

    per_pass_barriers_.clear();

    const auto& pass = passes[pass_index];
    for (const auto& read_res : pass.desc().reads) {
        GraphBarrier b;
        b.resource_name = read_res;
        b.before = GraphResourceState::kRead;
        b.after = GraphResourceState::kRead;
        barriers_.push_back(b);
    }
    for (const auto& write_res : pass.desc().writes) {
        GraphBarrier b;
        b.resource_name = write_res;
        b.before = GraphResourceState::kRead;
        b.after = GraphResourceState::kWrite;
        barriers_.push_back(b);
    }
}

} // namespace okn::render
