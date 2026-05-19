#pragma once

#include <okn/core/api/types.hpp>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace okn::render {

enum class GraphResourceType : okn::core::u32 {
    kBuffer = 0,
    kTexture, 
    kAccelerationStructure,
};

enum class GraphResourceState : okn::core::u32 {
    kUndefined = 0,
    kRead,
    kWrite,
    kReadWrite,
};

struct GraphResource {
    std::string name;
    GraphResourceType type = GraphResourceType::kBuffer;
    GraphResourceState state = GraphResourceState::kUndefined;
    okn::core::u64 size = 0;
    okn::core::u64 handle = 0;
    bool is_imported = false;
    bool is_transient = false;
};

struct GraphPassDesc {
    std::string name;
    std::vector<std::string> reads;
    std::vector<std::string> writes;
    std::vector<std::string> create;
    std::vector<std::string> destroy;
};

using GraphPassExecuteFn = std::function<void()>;

class RenderGraph;

class GraphPass {
public:
    explicit GraphPass(GraphPassDesc desc, GraphPassExecuteFn fn);
    ~GraphPass();

    GraphPass(const GraphPass&) = delete;
    GraphPass& operator=(const GraphPass&) = delete;
    GraphPass(GraphPass&&) noexcept = default;
    GraphPass& operator=(GraphPass&&) noexcept = default;

    [[nodiscard]] auto name() const noexcept -> const std::string&;
    [[nodiscard]] auto desc() const noexcept -> const GraphPassDesc&;
    [[nodiscard]] auto index() const noexcept -> okn::core::u32;
    void set_index(okn::core::u32 idx) noexcept;

    void execute();

private:
    GraphPassDesc desc_;
    GraphPassExecuteFn execute_fn_;
    okn::core::u32 index_ = 0;
    friend class RenderGraph;
};

class RenderGraph {
public:
    RenderGraph();
    ~RenderGraph();

    RenderGraph(const RenderGraph&) = delete;
    RenderGraph& operator=(const RenderGraph&) = delete;
    RenderGraph(RenderGraph&&) noexcept = default;
    RenderGraph& operator=(RenderGraph&&) noexcept = default;

    [[nodiscard]] auto add_pass(std::string name, GraphPassExecuteFn fn) -> GraphPass&;
    [[nodiscard]] auto add_pass(GraphPassDesc desc, GraphPassExecuteFn fn) -> GraphPass&;
    void import_resource(std::string name, GraphResourceType type, okn::core::u64 size);
    [[nodiscard]] auto create_resource(std::string name, GraphResourceType type, okn::core::u64 size) -> GraphResource&;

    void compile();
    void execute();
    void reset();

    [[nodiscard]] auto passes() const noexcept -> const std::vector<GraphPass>&;
    [[nodiscard]] auto resources() const noexcept -> const std::unordered_map<std::string, GraphResource>&;
    [[nodiscard]] auto pass_count() const noexcept -> okn::core::usize;
    [[nodiscard]] auto is_compiled() const noexcept -> bool;

private:
    void topological_sort();
    void compute_resource_lifetimes();

    std::vector<GraphPass> passes_;
    std::unordered_map<std::string, GraphResource> resources_;
    std::vector<okn::core::u32> execution_order_;
    bool compiled_ = false;
};

} // namespace okn::render
