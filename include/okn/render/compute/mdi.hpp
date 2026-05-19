#pragma once

#include <okn/core/api/types.hpp>
#include <vector>

#if defined(_WIN32)
struct ID3D12Resource;
struct ID3D12CommandSignature;
#endif

namespace okn::render {

struct IndirectDrawArgs {
    okn::core::u32 vertex_count = 0;
    okn::core::u32 instance_count = 1;
    okn::core::u32 first_vertex = 0;
    okn::core::u32 first_instance = 0;
};

struct IndirectDrawIndexedArgs {
    okn::core::u32 index_count = 0;
    okn::core::u32 instance_count = 1;
    okn::core::u32 first_index = 0;
    okn::core::u32 vertex_offset = 0;
    okn::core::u32 first_instance = 0;
};

struct IndirectDispatchArgs {
    okn::core::u32 group_count_x = 1;
    okn::core::u32 group_count_y = 1;
    okn::core::u32 group_count_z = 1;
};

struct MdiConfig {
    okn::core::u32 max_draw_count = 1024;
    bool use_count_buffer = false;
    okn::core::u64 count_buffer_offset = 0;
};

class Mdi {
public:
    Mdi();
    ~Mdi();

    Mdi(const Mdi&) = delete;
    Mdi& operator=(const Mdi&) = delete;
    Mdi(Mdi&&) noexcept = default;
    Mdi& operator=(Mdi&&) noexcept = default;

    void initialize(const MdiConfig& config = {});
    void set_argument_buffer(okn::core::u64 gpu_address, okn::core::u64 size);
    void set_count_buffer(okn::core::u64 gpu_address);
    void execute_indirect_draw(okn::core::u32 max_count);
    void execute_indirect_draw_indexed(okn::core::u32 max_count);
    void execute_indirect_dispatch(okn::core::u32 max_count);
    void shutdown();

    [[nodiscard]] auto config() const noexcept -> const MdiConfig&;
    [[nodiscard]] auto is_initialized() const noexcept -> bool;

#if defined(_WIN32)
    [[nodiscard]] auto d3d12_command_signature_draw() const -> ID3D12CommandSignature*;
    [[nodiscard]] auto d3d12_command_signature_draw_indexed() const -> ID3D12CommandSignature*;
    [[nodiscard]] auto d3d12_command_signature_dispatch() const -> ID3D12CommandSignature*;
#endif

private:
    MdiConfig config_;
    okn::core::u64 argument_buffer_ = 0;
    okn::core::u64 argument_buffer_size_ = 0;
    okn::core::u64 count_buffer_ = 0;
#if defined(_WIN32)
    ID3D12CommandSignature* cmd_sig_draw_ = nullptr;
    ID3D12CommandSignature* cmd_sig_draw_indexed_ = nullptr;
    ID3D12CommandSignature* cmd_sig_dispatch_ = nullptr;
#endif
    bool initialized_ = false;
};

} // namespace okn::render
