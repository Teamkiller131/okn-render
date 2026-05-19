#pragma once

#include <okn/render/backend/backend.hpp>
#include <memory>

namespace okn::render {

class NullDevice : public IDevice {
public:
    [[nodiscard]] auto is_valid() const noexcept -> bool override { return true; }
};

class NullCommandQueue : public ICommandQueue {
public:
    void execute() override {}
    void wait_idle() override {}
};

class NullSwapChain : public ISwapChain {
public:
    [[nodiscard]] auto current_back_buffer_index() const -> u32 override { return 0; }
    void present() override {}
    void resize(u32 w, u32 h) override { width_ = w; height_ = h; }
    [[nodiscard]] auto width() const -> u32 override { return width_; }
    [[nodiscard]] auto height() const -> u32 override { return height_; }
private:
    u32 width_ = 0;
    u32 height_ = 0;
};

class NullBackendFactory : public IBackendFactory {
public:
    [[nodiscard]] auto create_device(const BackendCreateInfo& info) -> std::unique_ptr<IDevice> override;
    [[nodiscard]] auto create_queue(IDevice* device) -> std::unique_ptr<ICommandQueue> override;
    [[nodiscard]] auto create_swapchain(IDevice* device, ICommandQueue* queue, const BackendCreateInfo& info) -> std::unique_ptr<ISwapChain> override;
    [[nodiscard]] auto backend_type() const noexcept -> Backend override { return Backend::kNull; }
};

} // namespace okn::render
