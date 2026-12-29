#include "window/backends.hpp"

#ifdef GEA_GFX_VULKAN
#include <vulkan/vulkan.h> // before GLFW, which then declares its Vulkan functions
#endif
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <stdexcept>

namespace gea {
namespace {

[[noreturn]] void fail(const std::string& what) {
    const char* reason = nullptr;
    glfwGetError(&reason);
    throw std::runtime_error("GLFW: " + what + ": " + (reason ? reason : "unknown error"));
}

/// Its own class so that GLFW is shut down even if creating the window throws.
struct GlfwLibrary {
    GlfwLibrary() {
        if (!glfwInit())
            fail("init failed");
    }
    ~GlfwLibrary() { glfwTerminate(); } // also destroys the window and its context
    GlfwLibrary(const GlfwLibrary&) = delete;
    GlfwLibrary& operator=(const GlfwLibrary&) = delete;
};

class GlfwWindow final : public Window {
public:
    explicit GlfwWindow(const WindowDesc& desc) {
        if (desc.api == GraphicsApi::OpenGL) {
            glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
            glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
            glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
            glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE); // required on macOS
        } else {
            glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        }
        window_ = glfwCreateWindow(desc.size.width, desc.size.height, desc.title.c_str(), nullptr,
                                   nullptr);
        if (!window_)
            fail("window creation failed");

        if (desc.api == GraphicsApi::OpenGL) {
            glfwMakeContextCurrent(window_);
            glfwSwapInterval(1);
        }
    }

    void pollEvents() override { glfwPollEvents(); }
    bool shouldClose() const override { return glfwWindowShouldClose(window_); }

    Extent framebufferSize() const override {
        Extent size;
        glfwGetFramebufferSize(window_, &size.width, &size.height);
        return size;
    }

    GlLoader glLoader() const override { return glfwGetProcAddress; }
    void swapBuffers() override { glfwSwapBuffers(window_); }

    std::vector<const char*> vulkanInstanceExtensions() const override {
        std::uint32_t count = 0;
        const char** names = glfwGetRequiredInstanceExtensions(&count);
        if (!names)
            fail("Vulkan is not available");
        return {names, names + count};
    }

    VkSurfaceKHR_T* createVulkanSurface([[maybe_unused]] VkInstance_T* instance) const override {
#ifdef GEA_GFX_VULKAN
        VkSurfaceKHR surface = VK_NULL_HANDLE;
        if (glfwCreateWindowSurface(instance, window_, nullptr, &surface) != VK_SUCCESS)
            fail("Vulkan surface creation failed");
        return surface;
#else
        throw std::runtime_error("Vulkan is not in this build");
#endif
    }

private:
    GlfwLibrary library_;
    GLFWwindow* window_ = nullptr;
};

} // namespace

std::unique_ptr<Window> createGlfwWindow(const WindowDesc& desc) {
    return std::make_unique<GlfwWindow>(desc);
}

} // namespace gea
