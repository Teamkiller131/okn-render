#include <okn/render/graph/graph_resources.hpp>
#include <algorithm>
#include <cstring>

namespace okn::render {

GraphResourcePool::GraphResourcePool(okn::core::usize pool_size)
    : buffer_(pool_size)
    , offset_(0) {}

GraphResourcePool::~GraphResourcePool() = default;

GraphResourcePool::GraphResourcePool(GraphResourcePool&& other) noexcept
    : buffer_(std::move(other.buffer_))
    , offset_(other.offset_) {
    other.offset_ = 0;
}

GraphResourcePool& GraphResourcePool::operator=(GraphResourcePool&& other) noexcept {
    if (this != &other) {
        buffer_ = std::move(other.buffer_);
        offset_ = other.offset_;
        other.offset_ = 0;
    }
    return *this;
}

auto GraphResourcePool::allocate(okn::core::usize size) noexcept -> void* {
    return allocate(size, kAlignment);
}

auto GraphResourcePool::allocate(okn::core::usize size, okn::core::usize alignment) noexcept -> void* {
    if (size == 0) return nullptr;
    okn::core::usize aligned = aligned_offset(offset_, alignment);
    if (aligned + size > buffer_.size()) return nullptr;
    offset_ = aligned + size;
    return buffer_.data() + aligned;
}

void GraphResourcePool::reset() noexcept {
    offset_ = 0;
}

auto GraphResourcePool::used() const noexcept -> okn::core::usize { return offset_; }
auto GraphResourcePool::capacity() const noexcept -> okn::core::usize { return buffer_.size(); }
auto GraphResourcePool::is_empty() const noexcept -> bool { return offset_ == 0; }

auto GraphResourcePool::aligned_offset(okn::core::usize offset, okn::core::usize alignment) const noexcept -> okn::core::usize {
    return (offset + alignment - 1) & ~(alignment - 1);
}

} // namespace okn::render
