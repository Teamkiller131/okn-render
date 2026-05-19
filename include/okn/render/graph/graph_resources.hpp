#pragma once

#include <okn/core/api/types.hpp>
#include <okn/render/graph/render_graph.hpp>
#include <cstddef>
#include <new>
#include <vector>

namespace okn::render {

class GraphResourcePool {
public:
    static constexpr okn::core::usize kDefaultPoolSize = 64 * 1024 * 1024;
    static constexpr okn::core::usize kAlignment = 256;

    explicit GraphResourcePool(okn::core::usize pool_size = kDefaultPoolSize);
    ~GraphResourcePool();

    GraphResourcePool(const GraphResourcePool&) = delete;
    GraphResourcePool& operator=(const GraphResourcePool&) = delete;
    GraphResourcePool(GraphResourcePool&&) noexcept;
    GraphResourcePool& operator=(GraphResourcePool&&) noexcept;

    [[nodiscard]] auto allocate(okn::core::usize size) noexcept -> void*;
    [[nodiscard]] auto allocate(okn::core::usize size, okn::core::usize alignment) noexcept -> void*;

    template <class T, class... Args>
    [[nodiscard]] auto allocate_obj(Args&&... args) -> T* {
        void* mem = allocate(sizeof(T), alignof(T));
        if (!mem) return nullptr;
        return ::new (mem) T(std::forward<Args>(args)...);
    }

    void reset() noexcept;

    [[nodiscard]] auto used() const noexcept -> okn::core::usize;
    [[nodiscard]] auto capacity() const noexcept -> okn::core::usize;
    [[nodiscard]] auto is_empty() const noexcept -> bool;

private:
    auto aligned_offset(okn::core::usize offset, okn::core::usize alignment) const noexcept -> okn::core::usize;

    std::vector<std::byte> buffer_;
    okn::core::usize offset_ = 0;
};

} // namespace okn::render
