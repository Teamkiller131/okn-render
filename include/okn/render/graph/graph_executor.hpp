#pragma once

#include <okn/core/api/types.hpp>
#include <okn/render/graph/render_graph.hpp>
#include <okn/render/graph/graph_resources.hpp>
#include <memory>
#include <vector>

namespace okn::render {

struct GraphBarrier {
    std::string resource_name;
    GraphResourceState before = GraphResourceState::kUndefined;
    GraphResourceState after = GraphResourceState::kUndefined;
};

class GraphExecutor {
public:
    GraphExecutor();
    ~GraphExecutor();

    GraphExecutor(const GraphExecutor&) = delete;
    GraphExecutor& operator=(const GraphExecutor&) = delete;
    GraphExecutor(GraphExecutor&&) noexcept = default;
    GraphExecutor& operator=(GraphExecutor&&) noexcept = default;

    void prepare(RenderGraph& graph);
    void execute();
    void reset();

    [[nodiscard]] auto barriers() const noexcept -> const std::vector<GraphBarrier>&;
    [[nodiscard]] auto pool() noexcept -> GraphResourcePool&;

private:
    void insert_barriers(okn::core::u32 pass_index);

    RenderGraph* graph_ = nullptr;
    std::unique_ptr<GraphResourcePool> pool_;
    std::vector<GraphBarrier> barriers_;
    std::vector<GraphBarrier> per_pass_barriers_;
    bool prepared_ = false;
};

} // namespace okn::render
