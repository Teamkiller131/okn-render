#include <okn/render/graph/graph_pass.hpp>

namespace okn::render {

GraphPassBuilder::GraphPassBuilder(RenderGraph& graph, std::string pass_name)
    : graph_(&graph)
    , pass_name_(std::move(pass_name)) {}

GraphPassBuilder::~GraphPassBuilder() = default;

auto GraphPassBuilder::read(std::string resource) -> GraphPassBuilder& {
    reads_.push_back(std::move(resource));
    return *this;
}

auto GraphPassBuilder::write(std::string resource) -> GraphPassBuilder& {
    writes_.push_back(std::move(resource));
    return *this;
}

auto GraphPassBuilder::create(std::string resource) -> GraphPassBuilder& {
    creates_.push_back(std::move(resource));
    return *this;
}

auto GraphPassBuilder::destroy(std::string resource) -> GraphPassBuilder& {
    destroys_.push_back(std::move(resource));
    return *this;
}

auto GraphPassBuilder::read_write(std::string resource) -> GraphPassBuilder& {
    reads_.push_back(resource);
    writes_.push_back(std::move(resource));
    return *this;
}

auto GraphPassBuilder::build(GraphPassExecuteFn fn) -> GraphPass& {
    GraphPassDesc desc;
    desc.name = std::move(pass_name_);
    desc.reads = std::move(reads_);
    desc.writes = std::move(writes_);
    desc.create = std::move(creates_);
    desc.destroy = std::move(destroys_);
    return graph_->add_pass(std::move(desc), std::move(fn));
}

auto GraphPassBuilder::name() const noexcept -> const std::string& {
    return pass_name_;
}

} // namespace okn::render
