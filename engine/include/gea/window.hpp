#pragma once

#include "gea/backend.hpp"

#include <memory>
#include <string>
#include <vector>

// Vulkan handles, declared here so that users of this header don't need the Vulkan headers.
struct VkInstance_T;
struct VkSurfaceKHR_T;

namespace gea {

struct Extent {
    int width = 0;
    int height = 0;
};

struct WindowDesc {
    std::string title = "GEA";
    Extent size{1280, 720};
    /// Windows are created for one graphics API: OpenGL needs a context, Vulkan must not have one.
    GraphicsApi api = GraphicsApi::OpenGL;
};

class Window {
public:
    using GlProc = void (*)();
    using GlLoader = GlProc (*)(const char* name);

    virtual ~Window() = default;
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    virtual void pollEvents() = 0;
    virtual bool shouldClose() const = 0;
    /// Size in pixels, which differs from the window size on high-DPI displays. Zero if minimised.
    virtual Extent framebufferSize() const = 0;

    // Only for windows created with GraphicsApi::OpenGL. The context is current on the thread
    // that created the window.
    virtual GlLoader glLoader() const = 0;
    virtual void swapBuffers() = 0;

    // Only for windows created with GraphicsApi::Vulkan.
    virtual std::vector<const char*> vulkanInstanceExtensions() const = 0;
    virtual VkSurfaceKHR_T* createVulkanSurface(VkInstance_T* instance) const = 0;

protected:
    Window() = default;
};

/// Throws std::runtime_error if the backend is not in this build or the window can't be created.
std::unique_ptr<Window> createWindow(WindowBackend backend, const WindowDesc& desc);

} // namespace gea
