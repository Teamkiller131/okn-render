#include <okn/render/compute/mdi.hpp>

#if defined(_WIN32)
#include <d3d12.h>
#endif

namespace okn::render {

Mdi::Mdi() = default;
Mdi::~Mdi() { shutdown(); }

void Mdi::initialize(const MdiConfig& config) {
    shutdown();
    config_ = config;
    initialized_ = true;
}

void Mdi::set_argument_buffer(okn::core::u64 gpu_address, okn::core::u64 size) {
    argument_buffer_ = gpu_address;
    argument_buffer_size_ = size;
}

void Mdi::set_count_buffer(okn::core::u64 gpu_address) {
    count_buffer_ = gpu_address;
    config_.use_count_buffer = (gpu_address != 0);
}

void Mdi::execute_indirect_draw(okn::core::u32 /*max_count*/) {
    if (!initialized_) return;
}

void Mdi::execute_indirect_draw_indexed(okn::core::u32 /*max_count*/) {
    if (!initialized_) return;
}

void Mdi::execute_indirect_dispatch(okn::core::u32 /*max_count*/) {
    if (!initialized_) return;
}

void Mdi::shutdown() {
    argument_buffer_ = 0;
    argument_buffer_size_ = 0;
    count_buffer_ = 0;
#if defined(_WIN32)
    if (cmd_sig_draw_) {
        cmd_sig_draw_->Release();
        cmd_sig_draw_ = nullptr;
    }
    if (cmd_sig_draw_indexed_) {
        cmd_sig_draw_indexed_->Release();
        cmd_sig_draw_indexed_ = nullptr;
    }
    if (cmd_sig_dispatch_) {
        cmd_sig_dispatch_->Release();
        cmd_sig_dispatch_ = nullptr;
    }
#endif
    initialized_ = false;
}

auto Mdi::config() const noexcept -> const MdiConfig& { return config_; }
auto Mdi::is_initialized() const noexcept -> bool { return initialized_; }

#if defined(_WIN32)
auto Mdi::d3d12_command_signature_draw() const -> ID3D12CommandSignature* { return cmd_sig_draw_; }
auto Mdi::d3d12_command_signature_draw_indexed() const -> ID3D12CommandSignature* { return cmd_sig_draw_indexed_; }
auto Mdi::d3d12_command_signature_dispatch() const -> ID3D12CommandSignature* { return cmd_sig_dispatch_; }
#endif

} // namespace okn::render
