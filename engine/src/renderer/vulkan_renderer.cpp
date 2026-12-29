// Vulkan 1.3 with dynamic rendering and synchronization2, so there are no VkRenderPass or
// VkFramebuffer objects. In debug builds the validation layer is used if it is installed.
#include "gea/window.hpp"
#include "renderer/backends.hpp"

#include <volk.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace gea {
namespace {

constexpr std::uint32_t kFramesInFlight = 2;
constexpr const char* kValidationLayer = "VK_LAYER_KHRONOS_validation";
constexpr std::uint64_t kNoTimeout = std::numeric_limits<std::uint64_t>::max();

void check(VkResult result, const char* what) {
    if (result != VK_SUCCESS)
        throw std::runtime_error("Vulkan: " + std::string(what) + " failed (VkResult " +
                                 std::to_string(result) + ")");
}

VKAPI_ATTR VkBool32 VKAPI_CALL onValidationMessage(VkDebugUtilsMessageSeverityFlagBitsEXT,
                                                   VkDebugUtilsMessageTypeFlagsEXT,
                                                   const VkDebugUtilsMessengerCallbackDataEXT* data,
                                                   void*) {
    std::cerr << "[vulkan validation] " << data->pMessage << '\n';
    return VK_FALSE;
}

bool validationAvailable() {
#ifdef NDEBUG
    return false;
#else
    std::uint32_t count = 0;
    vkEnumerateInstanceLayerProperties(&count, nullptr);
    std::vector<VkLayerProperties> layers(count);
    vkEnumerateInstanceLayerProperties(&count, layers.data());
    return std::any_of(layers.begin(), layers.end(), [](const VkLayerProperties& layer) {
        return std::strcmp(layer.layerName, kValidationLayer) == 0;
    });
#endif
}

class VulkanRenderer final : public Renderer {
public:
    explicit VulkanRenderer(Window& window) : window_(window) {
        try {
            createInstance();
            surface_ = window_.createVulkanSurface(instance_);
            pickPhysicalDevice();
            createDevice();
            createFrames();
        } catch (...) {
            destroy(); // the destructor does not run when a constructor throws
            throw;
        }
    }

    ~VulkanRenderer() override { destroy(); }

    void drawFrame(const Color& clear) override {
        const Extent size = window_.framebufferSize();
        if (size.width == 0 || size.height == 0)
            return; // minimised

        if (!swapchain_ || size.width != swapchainWindowSize_.width ||
            size.height != swapchainWindowSize_.height) {
            if (!createSwapchain(size))
                return;
        }

        Frame& frame = frames_[frameIndex_];
        check(vkWaitForFences(device_, 1, &frame.done, VK_TRUE, kNoTimeout), "vkWaitForFences");

        std::uint32_t imageIndex = 0;
        const VkResult acquired = vkAcquireNextImageKHR(
            device_, swapchain_, kNoTimeout, frame.imageAvailable, VK_NULL_HANDLE, &imageIndex);
        if (acquired == VK_ERROR_OUT_OF_DATE_KHR) {
            swapchainWindowSize_ = {}; // recreate on the next frame
            return;
        }
        if (acquired != VK_SUBOPTIMAL_KHR)
            check(acquired, "vkAcquireNextImageKHR");

        // Only reset once work is certain to be submitted, or the next wait would never end.
        check(vkResetFences(device_, 1, &frame.done), "vkResetFences");

        const SwapchainImage& image = images_[imageIndex];
        record(frame.commands, image, clear);
        submit(frame, image);

        VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        present.waitSemaphoreCount = 1;
        present.pWaitSemaphores = &image.renderFinished;
        present.swapchainCount = 1;
        present.pSwapchains = &swapchain_;
        present.pImageIndices = &imageIndex;
        const VkResult presented = vkQueuePresentKHR(queue_, &present);
        if (presented == VK_ERROR_OUT_OF_DATE_KHR || presented == VK_SUBOPTIMAL_KHR)
            swapchainWindowSize_ = {};
        else
            check(presented, "vkQueuePresentKHR");

        frameIndex_ = (frameIndex_ + 1) % kFramesInFlight;
    }

private:
    /// What the CPU needs to prepare one frame while the GPU still works on the previous one.
    struct Frame {
        VkCommandPool pool = VK_NULL_HANDLE;
        VkCommandBuffer commands = VK_NULL_HANDLE;
        VkSemaphore imageAvailable = VK_NULL_HANDLE;
        VkFence done = VK_NULL_HANDLE;
    };

    /// The semaphore is per image, not per frame: presenting gives no signal when it is finished
    /// with it, but getting the same image back means that it is.
    struct SwapchainImage {
        VkImage image = VK_NULL_HANDLE;
        VkImageView view = VK_NULL_HANDLE;
        VkSemaphore renderFinished = VK_NULL_HANDLE;
    };

    void createInstance() {
        check(volkInitialize(), "loading the Vulkan library");
        if (volkGetInstanceVersion() < VK_API_VERSION_1_3)
            throw std::runtime_error("Vulkan: version 1.3 is required");

        std::vector<const char*> extensions = window_.vulkanInstanceExtensions();
        const bool validate = validationAvailable();
        if (validate)
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

        VkDebugUtilsMessengerCreateInfoEXT messenger{
            VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        messenger.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                    VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        messenger.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                                VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        messenger.pfnUserCallback = onValidationMessage;

        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.pApplicationName = "GEA";
        app.apiVersion = VK_API_VERSION_1_3;

        VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        info.pApplicationInfo = &app;
        info.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size());
        info.ppEnabledExtensionNames = extensions.data();
        if (validate) {
            info.pNext = &messenger; // covers vkCreateInstance and vkDestroyInstance themselves
            info.enabledLayerCount = 1;
            info.ppEnabledLayerNames = &kValidationLayer;
        }
        check(vkCreateInstance(&info, nullptr, &instance_), "vkCreateInstance");
        volkLoadInstance(instance_);

        if (validate)
            check(vkCreateDebugUtilsMessengerEXT(instance_, &messenger, nullptr, &messenger_),
                  "vkCreateDebugUtilsMessengerEXT");
        std::cout << "Vulkan validation: " << (validate ? "on" : "off") << '\n';
    }

    /// A queue family that can both draw and present to our surface, or -1.
    int findQueueFamily(VkPhysicalDevice gpu) const {
        std::uint32_t count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, nullptr);
        std::vector<VkQueueFamilyProperties> families(count);
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, families.data());
        for (std::uint32_t i = 0; i < count; ++i) {
            VkBool32 canPresent = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(gpu, i, surface_, &canPresent);
            if (canPresent && (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT))
                return static_cast<int>(i);
        }
        return -1;
    }

    static bool hasSwapchainExtension(VkPhysicalDevice gpu) {
        std::uint32_t count = 0;
        vkEnumerateDeviceExtensionProperties(gpu, nullptr, &count, nullptr);
        std::vector<VkExtensionProperties> extensions(count);
        vkEnumerateDeviceExtensionProperties(gpu, nullptr, &count, extensions.data());
        return std::any_of(extensions.begin(), extensions.end(), [](const auto& extension) {
            return std::strcmp(extension.extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0;
        });
    }

    void pickPhysicalDevice() {
        std::uint32_t count = 0;
        check(vkEnumeratePhysicalDevices(instance_, &count, nullptr), "vkEnumeratePhysicalDevices");
        std::vector<VkPhysicalDevice> gpus(count);
        check(vkEnumeratePhysicalDevices(instance_, &count, gpus.data()),
              "vkEnumeratePhysicalDevices");

        std::string name;
        int bestScore = 0;
        for (VkPhysicalDevice gpu : gpus) {
            VkPhysicalDeviceProperties properties;
            vkGetPhysicalDeviceProperties(gpu, &properties);
            // Version 1.3 guarantees dynamic rendering and synchronization2.
            if (properties.apiVersion < VK_API_VERSION_1_3 || !hasSwapchainExtension(gpu))
                continue;
            const int family = findQueueFamily(gpu);
            if (family < 0)
                continue;

            int score = 1;
            if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
                score = 3;
            if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
                score = 2;
            if (score > bestScore) {
                bestScore = score;
                gpu_ = gpu;
                queueFamily_ = static_cast<std::uint32_t>(family);
                name = properties.deviceName;
            }
        }
        if (!gpu_)
            throw std::runtime_error("Vulkan: no GPU with Vulkan 1.3 can draw to this window");
        std::cout << "Vulkan on " << name << '\n';
    }

    void createDevice() {
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo queue{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        queue.queueFamilyIndex = queueFamily_;
        queue.queueCount = 1;
        queue.pQueuePriorities = &priority;

        VkPhysicalDeviceVulkan13Features features{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        features.dynamicRendering = VK_TRUE;
        features.synchronization2 = VK_TRUE;

        const char* extension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        info.pNext = &features;
        info.queueCreateInfoCount = 1;
        info.pQueueCreateInfos = &queue;
        info.enabledExtensionCount = 1;
        info.ppEnabledExtensionNames = &extension;
        check(vkCreateDevice(gpu_, &info, nullptr, &device_), "vkCreateDevice");
        volkLoadDevice(device_);
        vkGetDeviceQueue(device_, queueFamily_, 0, &queue_);
    }

    VkSemaphore createSemaphore() const {
        const VkSemaphoreCreateInfo info{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VkSemaphore semaphore = VK_NULL_HANDLE;
        check(vkCreateSemaphore(device_, &info, nullptr, &semaphore), "vkCreateSemaphore");
        return semaphore;
    }

    void createFrames() {
        for (Frame& frame : frames_) {
            VkCommandPoolCreateInfo pool{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
            pool.queueFamilyIndex = queueFamily_;
            check(vkCreateCommandPool(device_, &pool, nullptr, &frame.pool), "vkCreateCommandPool");

            VkCommandBufferAllocateInfo commands{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
            commands.commandPool = frame.pool;
            commands.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
            commands.commandBufferCount = 1;
            check(vkAllocateCommandBuffers(device_, &commands, &frame.commands),
                  "vkAllocateCommandBuffers");

            frame.imageAvailable = createSemaphore();

            VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
            fence.flags = VK_FENCE_CREATE_SIGNALED_BIT; // the first wait must not block
            check(vkCreateFence(device_, &fence, nullptr, &frame.done), "vkCreateFence");
        }
    }

    VkSurfaceFormatKHR chooseSurfaceFormat() const {
        std::uint32_t count = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(gpu_, surface_, &count, nullptr);
        std::vector<VkSurfaceFormatKHR> formats(count);
        vkGetPhysicalDeviceSurfaceFormatsKHR(gpu_, surface_, &count, formats.data());
        if (formats.empty())
            throw std::runtime_error("Vulkan: the surface has no formats");
        // UNORM, so that colours look the same as with the OpenGL renderer.
        for (const VkSurfaceFormatKHR& format : formats)
            if (format.format == VK_FORMAT_B8G8R8A8_UNORM ||
                format.format == VK_FORMAT_R8G8B8A8_UNORM)
                return format;
        return formats.front();
    }

    /// Returns false if the window has no area right now.
    bool createSwapchain(Extent size) {
        VkSurfaceCapabilitiesKHR caps;
        check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu_, surface_, &caps),
              "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");
        VkExtent2D extent = caps.currentExtent;
        if (extent.width == std::numeric_limits<std::uint32_t>::max()) { // e.g. Wayland: we choose
            extent.width = std::clamp(static_cast<std::uint32_t>(size.width),
                                      caps.minImageExtent.width, caps.maxImageExtent.width);
            extent.height = std::clamp(static_cast<std::uint32_t>(size.height),
                                       caps.minImageExtent.height, caps.maxImageExtent.height);
        }
        if (extent.width == 0 || extent.height == 0)
            return false;

        // Simple rather than fast: resizing is rare.
        check(vkDeviceWaitIdle(device_), "vkDeviceWaitIdle");
        destroySwapchain();

        std::uint32_t imageCount = caps.minImageCount + 1;
        if (caps.maxImageCount > 0)
            imageCount = std::min(imageCount, caps.maxImageCount);
        const VkSurfaceFormatKHR format = chooseSurfaceFormat();

        VkSwapchainCreateInfoKHR info{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
        info.surface = surface_;
        info.minImageCount = imageCount;
        info.imageFormat = format.format;
        info.imageColorSpace = format.colorSpace;
        info.imageExtent = extent;
        info.imageArrayLayers = 1;
        info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        info.preTransform = caps.currentTransform;
        info.compositeAlpha = (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)
                                  ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR
                                  : VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
        info.presentMode = VK_PRESENT_MODE_FIFO_KHR; // vsync; the only mode always supported
        info.clipped = VK_TRUE;
        check(vkCreateSwapchainKHR(device_, &info, nullptr, &swapchain_), "vkCreateSwapchainKHR");

        std::uint32_t count = 0;
        check(vkGetSwapchainImagesKHR(device_, swapchain_, &count, nullptr),
              "vkGetSwapchainImagesKHR");
        std::vector<VkImage> images(count);
        check(vkGetSwapchainImagesKHR(device_, swapchain_, &count, images.data()),
              "vkGetSwapchainImagesKHR");

        images_.resize(count);
        for (std::uint32_t i = 0; i < count; ++i) {
            images_[i].image = images[i];
            VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
            view.image = images[i];
            view.viewType = VK_IMAGE_VIEW_TYPE_2D;
            view.format = format.format;
            view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
            check(vkCreateImageView(device_, &view, nullptr, &images_[i].view),
                  "vkCreateImageView");
            images_[i].renderFinished = createSemaphore();
        }
        extent_ = extent;
        swapchainWindowSize_ = size;
        return true;
    }

    void record(VkCommandBuffer commands, const SwapchainImage& target, const Color& clear) const {
        check(vkResetCommandPool(device_, frames_[frameIndex_].pool, 0), "vkResetCommandPool");
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        check(vkBeginCommandBuffer(commands, &begin), "vkBeginCommandBuffer");

        VkImageMemoryBarrier2 barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = target.image;
        barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dependency.imageMemoryBarrierCount = 1;
        dependency.pImageMemoryBarriers = &barrier;

        // Whatever the image held -> something we can draw to.
        barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_NONE;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        vkCmdPipelineBarrier2(commands, &dependency);

        VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        color.imageView = target.view;
        color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        color.clearValue.color = {{clear.r, clear.g, clear.b, clear.a}};
        VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
        rendering.renderArea.extent = extent_;
        rendering.layerCount = 1;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments = &color;
        vkCmdBeginRendering(commands, &rendering);
        // Draw calls will go here.
        vkCmdEndRendering(commands);

        // Drawn -> ready to present.
        barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        barrier.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
        barrier.dstAccessMask = VK_ACCESS_2_NONE;
        vkCmdPipelineBarrier2(commands, &dependency);

        check(vkEndCommandBuffer(commands), "vkEndCommandBuffer");
    }

    void submit(const Frame& frame, const SwapchainImage& image) const {
        VkSemaphoreSubmitInfo wait{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
        wait.semaphore = frame.imageAvailable;
        wait.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSemaphoreSubmitInfo signal{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
        signal.semaphore = image.renderFinished;
        signal.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        VkCommandBufferSubmitInfo commands{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
        commands.commandBuffer = frame.commands;

        VkSubmitInfo2 info{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
        info.waitSemaphoreInfoCount = 1;
        info.pWaitSemaphoreInfos = &wait;
        info.commandBufferInfoCount = 1;
        info.pCommandBufferInfos = &commands;
        info.signalSemaphoreInfoCount = 1;
        info.pSignalSemaphoreInfos = &signal;
        check(vkQueueSubmit2(queue_, 1, &info, frame.done), "vkQueueSubmit2");
    }

    void destroySwapchain() {
        for (const SwapchainImage& image : images_) {
            vkDestroySemaphore(device_, image.renderFinished, nullptr);
            vkDestroyImageView(device_, image.view, nullptr);
        }
        images_.clear();
        if (swapchain_)
            vkDestroySwapchainKHR(device_, swapchain_, nullptr);
        swapchain_ = VK_NULL_HANDLE;
    }

    /// Safe on a partly constructed renderer: destroying a null handle does nothing.
    void destroy() {
        if (device_) {
            vkDeviceWaitIdle(device_);
            destroySwapchain();
            for (const Frame& frame : frames_) {
                vkDestroyFence(device_, frame.done, nullptr);
                vkDestroySemaphore(device_, frame.imageAvailable, nullptr);
                vkDestroyCommandPool(device_, frame.pool, nullptr);
            }
            vkDestroyDevice(device_, nullptr);
        }
        if (instance_) {
            if (surface_)
                vkDestroySurfaceKHR(instance_, surface_, nullptr);
            if (messenger_)
                vkDestroyDebugUtilsMessengerEXT(instance_, messenger_, nullptr);
            vkDestroyInstance(instance_, nullptr);
        }
    }

    Window& window_;
    VkInstance instance_ = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT messenger_ = VK_NULL_HANDLE;
    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
    VkPhysicalDevice gpu_ = VK_NULL_HANDLE;
    std::uint32_t queueFamily_ = 0;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue queue_ = VK_NULL_HANDLE;

    VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;
    VkExtent2D extent_{};
    Extent swapchainWindowSize_; // window size the swapchain was made for; zero forces a new one
    std::vector<SwapchainImage> images_;

    std::array<Frame, kFramesInFlight> frames_{};
    std::uint32_t frameIndex_ = 0;
};

} // namespace

std::unique_ptr<Renderer> createVulkanRenderer(Window& window) {
    return std::make_unique<VulkanRenderer>(window);
}

} // namespace gea
