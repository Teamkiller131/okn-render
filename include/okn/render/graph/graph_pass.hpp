#pragma once

#include <okn/render/graph/render_graph.hpp>
#include <string>
#include <string_view>

namespace okn::render {

class GraphPassBuilder {
public:
    explicit GraphPassBuilder(RenderGraph& graph, std::string pass_name);
    ~GraphPassBuilder();

    GraphPassBuilder(const GraphPassBuilder&) = delete;
    GraphPassBuilder& operator=(const GraphPassBuilder&) = delete;
    GraphPassBuilder(GraphPassBuilder&&) noexcept = default;
    GraphPassBuilder& operator=(GraphPassBuilder&&) noexcept = delete;

    auto read(std::string resource) -> GraphPassBuilder&;
    auto write(std::string resource) -> GraphPassBuilder&;
    auto create(std::string resource) -> GraphPassBuilder&;
    auto destroy(std::string resource) -> GraphPassBuilder&;
    auto read_write(std::string resource) -> GraphPassBuilder&;

    auto build(GraphPassExecuteFn fn) -> GraphPass&;

    [[nodiscard]] auto name() const noexcept -> const std::string&;

private:
    RenderGraph* graph_;
    std::string pass_name_;
    std::vector<std::string> reads_;
    std::vector<std::string> writes_;
    std::vector<std::string> creates_;
    std::vector<std::string> destroys_;
};

} // namespace okn::render
