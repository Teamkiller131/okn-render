#include <okn/render/graph/render_graph.hpp>
#include <algorithm>
#include <stdexcept>
#include <unordered_set>

namespace okn::render {

GraphPass::GraphPass(GraphPassDesc desc, GraphPassExecuteFn fn)
    : desc_(std::move(desc))
    , execute_fn_(std::move(fn)) {}

GraphPass::~GraphPass() = default;

auto GraphPass::name() const noexcept -> const std::string& { return desc_.name; }
auto GraphPass::desc() const noexcept -> const GraphPassDesc& { return desc_; }
auto GraphPass::index() const noexcept -> okn::core::u32 { return index_; }
void GraphPass::set_index(okn::core::u32 idx) noexcept { index_ = idx; }

void GraphPass::execute() {
    if (execute_fn_) {
        execute_fn_();
    }
}

RenderGraph::RenderGraph() = default;
RenderGraph::~RenderGraph() = default;

auto RenderGraph::add_pass(std::string name, GraphPassExecuteFn fn) -> GraphPass& {
    compiled_ = false;
    GraphPassDesc desc;
    desc.name = std::move(name);
    passes_.emplace_back(std::move(desc), std::move(fn));
    return passes_.back();
}

auto RenderGraph::add_pass(GraphPassDesc desc, GraphPassExecuteFn fn) -> GraphPass& {
    compiled_ = false;
    passes_.emplace_back(std::move(desc), std::move(fn));
    return passes_.back();
}

void RenderGraph::import_resource(std::string name, GraphResourceType type, okn::core::u64 size) {
    GraphResource res;
    res.name = name;
    res.type = type;
    res.size = size;
    res.is_imported = true;
    res.handle = resources_.size();
    resources_.emplace(std::move(name), res);
}

auto RenderGraph::create_resource(std::string name, GraphResourceType type, okn::core::u64 size) -> GraphResource& {
    auto [it, inserted] = resources_.try_emplace(name);
    if (inserted) {
        it->second.name = name;
        it->second.type = type;
        it->second.size = size;
        it->second.is_transient = true;
        it->second.handle = resources_.size() - 1;
    }
    return it->second;
}

void RenderGraph::compile() {
    if (compiled_) return;

    for (auto& pass : passes_) {
        for (const auto& r : pass.desc_.reads) {
            if (!resources_.contains(r)) {
                static_cast<void>(create_resource(r, GraphResourceType::kTexture, 0));
            }
        }
        for (const auto& r : pass.desc_.writes) {
            if (!resources_.contains(r)) {
                static_cast<void>(create_resource(r, GraphResourceType::kTexture, 0));
            }
        }
        for (const auto& r : pass.desc_.create) {
            if (!resources_.contains(r)) {
                static_cast<void>(create_resource(r, GraphResourceType::kTexture, 0));
            }
        }
    }

    topological_sort();
    compute_resource_lifetimes();
    compiled_ = true;
}

void RenderGraph::execute() {
    if (!compiled_) compile();

    for (auto idx : execution_order_) {
        if (idx < passes_.size()) {
            passes_[idx].execute();
        }
    }
}

void RenderGraph::reset() {
    passes_.clear();
    resources_.clear();
    execution_order_.clear();
    compiled_ = false;
}

auto RenderGraph::passes() const noexcept -> const std::vector<GraphPass>& { return passes_; }
auto RenderGraph::resources() const noexcept -> const std::unordered_map<std::string, GraphResource>& { return resources_; }
auto RenderGraph::pass_count() const noexcept -> okn::core::usize { return passes_.size(); }
auto RenderGraph::is_compiled() const noexcept -> bool { return compiled_; }

void RenderGraph::topological_sort() {
    execution_order_.clear();
    execution_order_.reserve(passes_.size());
    for (okn::core::u32 i = 0; i < static_cast<okn::core::u32>(passes_.size()); ++i) {
        execution_order_.push_back(i);
        passes_[i].set_index(i);
    }

    std::vector<okn::core::u32> in_degree(passes_.size(), 0);
    std::vector<std::vector<okn::core::u32>> adjacency(passes_.size());

    for (okn::core::u32 i = 0; i < static_cast<okn::core::u32>(passes_.size()); ++i) {
        for (okn::core::u32 j = 0; j < static_cast<okn::core::u32>(passes_.size()); ++j) {
            if (i == j) continue;
            bool has_dep = false;
            for (const auto& w : passes_[i].desc_.writes) {
                for (const auto& r : passes_[j].desc_.reads) {
                    if (w == r) { has_dep = true; break; }
                }
                if (has_dep) break;
                for (const auto& w2 : passes_[j].desc_.writes) {
                    if (w == w2) { has_dep = true; break; }
                }
                if (has_dep) break;
            }
            if (has_dep) {
                adjacency[i].push_back(j);
                in_degree[j]++;
            }
        }
    }

    std::vector<okn::core::u32> sorted;
    sorted.reserve(passes_.size());
    std::vector<okn::core::u32> queue;
    for (okn::core::u32 i = 0; i < static_cast<okn::core::u32>(passes_.size()); ++i) {
        if (in_degree[i] == 0) queue.push_back(i);
    }

    while (!queue.empty()) {
        okn::core::u32 node = queue.back();
        queue.pop_back();
        sorted.push_back(node);
        for (auto neighbor : adjacency[node]) {
            if (--in_degree[neighbor] == 0) {
                queue.push_back(neighbor);
            }
        }
    }

    execution_order_ = std::move(sorted);
}

void RenderGraph::compute_resource_lifetimes() {
    for (auto& [name, resource] : resources_) {
        if (resource.is_imported) continue;
        resource.state = GraphResourceState::kUndefined;

        okn::core::i32 first_write = -1;
        okn::core::i32 last_read = -1;

        for (okn::core::u32 pi = 0; pi < static_cast<okn::core::u32>(execution_order_.size()); ++pi) {
            auto pass_idx = execution_order_[pi];
            const auto& pass = passes_[pass_idx];

            bool is_write = false;
            for (const auto& w : pass.desc_.writes) {
                if (w == name) { is_write = true; break; }
            }
            if (is_write) {
                if (first_write < 0) first_write = static_cast<okn::core::i32>(pi);
            }

            bool is_read = false;
            for (const auto& r : pass.desc_.reads) {
                if (r == name) { is_read = true; break; }
            }
            if (is_read) {
                last_read = static_cast<okn::core::i32>(pi);
            }
        }

        if (first_write >= 0 && last_read < first_write) {
            last_read = first_write;
        }
    }
}

} // namespace okn::render
