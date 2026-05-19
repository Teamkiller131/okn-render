#include <okn/render/backend/backend_vulkan.hpp>

#ifdef OKN_RENDER_ENABLE_VULKAN

#ifdef VULKAN_FOUND
#include <vulkan/vulkan.h>
#include <vector>
#endif // VULKAN_FOUND

namespace okn::render {

#ifdef VULKAN_FOUND

class VulkanDevice::Impl {
public:
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physical_device = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    bool valid = false;
};

VulkanDevice::VulkanDevice() : pimpl_(std::make_unique<Impl>()) {}
VulkanDevice::~VulkanDevice() {
    if (pimpl_->device != VK_NULL_HANDLE) {
        vkDestroyDevice(pimpl_->device, nullptr);
    }
    if (pimpl_->instance != VK_NULL_HANDLE) {
        vkDestroyInstance(pimpl_->instance, nullptr);
    }
}

auto VulkanDevice::is_valid() const noexcept -> bool {
    return pimpl_->valid && pimpl_->device != VK_NULL_HANDLE;
}

class VulkanCommandQueue::Impl {
public:
    VkQueue queue = VK_NULL_HANDLE;
    bool valid = false;
};

VulkanCommandQueue::VulkanCommandQueue() : pimpl_(std::make_unique<Impl>()) {}
VulkanCommandQueue::~VulkanCommandQueue() = default;

void VulkanCommandQueue::execute() {
    if (pimpl_->valid) {
        vkQueueSubmit(pimpl_->queue, 0, nullptr, VK_NULL_HANDLE);
    }
}

void VulkanCommandQueue::wait_idle() {
    if (pimpl_->valid) {
        vkQueueWaitIdle(pimpl_->queue);
    }
}

class VulkanSwapChain::Impl {
public:
    VkInstance instance = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkExtent2D extent{};
    u32 buffer_count = 0;
    u32 current_index = 0;
    bool valid = false;
};

VulkanSwapChain::VulkanSwapChain() : pimpl_(std::make_unique<Impl>()) {}
VulkanSwapChain::~VulkanSwapChain() {
    if (pimpl_->swapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(pimpl_->device, pimpl_->swapchain, nullptr);
    }
    if (pimpl_->surface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(pimpl_->instance, pimpl_->surface, nullptr);
    }
}

auto VulkanSwapChain::current_back_buffer_index() const -> u32 {
    return pimpl_->current_index;
}

void VulkanSwapChain::present() {
    if (pimpl_->valid) {
        VkPresentInfoKHR present_info{};
        present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        present_info.swapchainCount = 1;
        present_info.pSwapchains = &pimpl_->swapchain;
        present_info.pImageIndices = &pimpl_->current_index;
        vkQueuePresentKHR(nullptr, &present_info);
    }
}

void VulkanSwapChain::resize(u32 w, u32 h) {
    pimpl_->extent.width = w;
    pimpl_->extent.height = h;
}

auto VulkanSwapChain::width() const -> u32 { return pimpl_->extent.width; }
auto VulkanSwapChain::height() const -> u32 { return pimpl_->extent.height; }

class VulkanBackendFactory::FactoryImpl {
public:
    VkInstance instance = VK_NULL_HANDLE;
    bool initialized = false;
};

VulkanBackendFactory::VulkanBackendFactory() : factory_impl_(std::make_unique<FactoryImpl>()) {
    VkApplicationInfo app_info{};
    app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app_info.pApplicationName = "OmniKillerNexus";
    app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app_info.pEngineName = "okn-render";
    app_info.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    app_info.apiVersion = VK_API_VERSION_1_3;

    VkInstanceCreateInfo create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create_info.pApplicationInfo = &app_info;

    factory_impl_->initialized = vkCreateInstance(&create_info, nullptr, &factory_impl_->instance) == VK_SUCCESS;
}

VulkanBackendFactory::~VulkanBackendFactory() {
    if (factory_impl_->instance != VK_NULL_HANDLE) {
        vkDestroyInstance(factory_impl_->instance, nullptr);
    }
}

auto VulkanBackendFactory::create_device(const BackendCreateInfo& info) -> std::unique_ptr<IDevice> {
    if (!factory_impl_->initialized) return nullptr;
    (void)info;

    auto dev = std::make_unique<VulkanDevice>();
    dev->pimpl_->instance = factory_impl_->instance;

    u32 device_count = 0;
    vkEnumeratePhysicalDevices(factory_impl_->instance, &device_count, nullptr);
    if (device_count == 0) return nullptr;

    std::vector<VkPhysicalDevice> physical_devices(device_count);
    vkEnumeratePhysicalDevices(factory_impl_->instance, &device_count, physical_devices.data());
    dev->pimpl_->physical_device = physical_devices[0];

    float queue_priority = 1.0f;
    VkDeviceQueueCreateInfo queue_create_info{};
    queue_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_create_info.queueFamilyIndex = 0;
    queue_create_info.queueCount = 1;
    queue_create_info.pQueuePriorities = &queue_priority;

    VkDeviceCreateInfo device_create_info{};
    device_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    device_create_info.queueCreateInfoCount = 1;
    device_create_info.pQueueCreateInfos = &queue_create_info;

    dev->pimpl_->valid = vkCreateDevice(dev->pimpl_->physical_device, &device_create_info, nullptr, &dev->pimpl_->device) == VK_SUCCESS;
    if (!dev->pimpl_->valid) return nullptr;
    return dev;
}

auto VulkanBackendFactory::create_queue(IDevice* device) -> std::unique_ptr<ICommandQueue> {
    auto* vk_dev = dynamic_cast<VulkanDevice*>(device);
    if (!vk_dev || !vk_dev->is_valid()) return nullptr;

    auto q = std::make_unique<VulkanCommandQueue>();
    vkGetDeviceQueue(vk_dev->pimpl_->device, 0, 0, &q->pimpl_->queue);
    q->pimpl_->valid = q->pimpl_->queue != VK_NULL_HANDLE;
    if (!q->pimpl_->valid) return nullptr;
    return q;
}

auto VulkanBackendFactory::create_swapchain(IDevice* device, ICommandQueue* queue, const BackendCreateInfo& info) -> std::unique_ptr<ISwapChain> {
    (void)queue;
    auto* vk_dev = dynamic_cast<VulkanDevice*>(device);
    if (!vk_dev || !vk_dev->is_valid()) return nullptr;

    auto sc = std::make_unique<VulkanSwapChain>();
    sc->pimpl_->instance = factory_impl_->instance;
    sc->pimpl_->device = vk_dev->pimpl_->device;
    sc->pimpl_->extent = {info.width, info.height};
    sc->pimpl_->buffer_count = info.buffer_count > 0 ? info.buffer_count : 2;
    sc->pimpl_->valid = true;
    return sc;
}

auto VulkanBackendFactory::backend_type() const noexcept -> Backend { return Backend::kVulkan; }

#else // !VULKAN_FOUND — stub implementation

class VulkanDevice::Impl { public: bool valid = false; };

VulkanDevice::VulkanDevice() : pimpl_(std::make_unique<Impl>()) {}
VulkanDevice::~VulkanDevice() = default;
auto VulkanDevice::is_valid() const noexcept -> bool { return false; }

class VulkanCommandQueue::Impl { public: bool valid = false; };

VulkanCommandQueue::VulkanCommandQueue() : pimpl_(std::make_unique<Impl>()) {}
VulkanCommandQueue::~VulkanCommandQueue() = default;
void VulkanCommandQueue::execute() {}
void VulkanCommandQueue::wait_idle() {}

class VulkanSwapChain::Impl { public: u32 width = 0; u32 height = 0; bool valid = false; };

VulkanSwapChain::VulkanSwapChain() : pimpl_(std::make_unique<Impl>()) {}
VulkanSwapChain::~VulkanSwapChain() = default;
auto VulkanSwapChain::current_back_buffer_index() const -> u32 { return 0; }
void VulkanSwapChain::present() {}
void VulkanSwapChain::resize(u32 w, u32 h) { pimpl_->width = w; pimpl_->height = h; }
auto VulkanSwapChain::width() const -> u32 { return pimpl_->width; }
auto VulkanSwapChain::height() const -> u32 { return pimpl_->height; }

class VulkanBackendFactory::FactoryImpl {};

VulkanBackendFactory::VulkanBackendFactory() : factory_impl_(std::make_unique<FactoryImpl>()) {}
VulkanBackendFactory::~VulkanBackendFactory() = default;

auto VulkanBackendFactory::create_device(const BackendCreateInfo& info) -> std::unique_ptr<IDevice> {
    (void)info;
    return std::make_unique<VulkanDevice>();
}

auto VulkanBackendFactory::create_queue(IDevice* device) -> std::unique_ptr<ICommandQueue> {
    (void)device;
    return std::make_unique<VulkanCommandQueue>();
}

auto VulkanBackendFactory::create_swapchain(IDevice* device, ICommandQueue* queue, const BackendCreateInfo& info) -> std::unique_ptr<ISwapChain> {
    (void)device;
    (void)queue;
    auto sc = std::make_unique<VulkanSwapChain>();
    sc->resize(info.width, info.height);
    return sc;
}

auto VulkanBackendFactory::backend_type() const noexcept -> Backend { return Backend::kVulkan; }

#endif // VULKAN_FOUND

} // namespace okn::render

#endif // OKN_RENDER_ENABLE_VULKAN
