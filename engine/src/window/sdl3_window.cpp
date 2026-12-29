#include "window/backends.hpp"

#include <SDL3/SDL.h>
#ifdef GEA_GFX_VULKAN
#include <vulkan/vulkan.h>
#endif
#include <SDL3/SDL_vulkan.h>

#include <stdexcept>

namespace gea {
namespace {

[[noreturn]] void fail(const std::string& what) {
    throw std::runtime_error("SDL3: " + what + ": " + SDL_GetError());
}

/// Its own class so that SDL is shut down even if creating the window throws.
struct SdlLibrary {
    SdlLibrary() {
        if (!SDL_Init(SDL_INIT_VIDEO))
            fail("init failed");
    }
    ~SdlLibrary() { SDL_Quit(); } // also destroys the window
    SdlLibrary(const SdlLibrary&) = delete;
    SdlLibrary& operator=(const SdlLibrary&) = delete;
};

class Sdl3Window final : public Window {
public:
    explicit Sdl3Window(const WindowDesc& desc) {
        SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
        if (desc.api == GraphicsApi::OpenGL) {
            flags |= SDL_WINDOW_OPENGL;
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        } else {
            flags |= SDL_WINDOW_VULKAN;
        }
        window_ = SDL_CreateWindow(desc.title.c_str(), desc.size.width, desc.size.height, flags);
        if (!window_)
            fail("window creation failed");

        if (desc.api == GraphicsApi::OpenGL) {
            context_ = SDL_GL_CreateContext(window_); // also makes it current
            if (!context_)
                fail("OpenGL context creation failed");
            SDL_GL_SetSwapInterval(1);
        }
    }

    ~Sdl3Window() override {
        if (context_)
            SDL_GL_DestroyContext(context_);
    }

    void pollEvents() override {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
                shouldClose_ = true;
        }
    }
    bool shouldClose() const override { return shouldClose_; }

    Extent framebufferSize() const override {
        // Unlike GLFW, SDL keeps reporting the old size while minimised.
        if (SDL_GetWindowFlags(window_) & SDL_WINDOW_MINIMIZED)
            return {};
        Extent size;
        SDL_GetWindowSizeInPixels(window_, &size.width, &size.height);
        return size;
    }

    GlLoader glLoader() const override { return SDL_GL_GetProcAddress; }
    void swapBuffers() override { SDL_GL_SwapWindow(window_); }

    std::vector<const char*> vulkanInstanceExtensions() const override {
        Uint32 count = 0;
        const char* const* names = SDL_Vulkan_GetInstanceExtensions(&count);
        if (!names)
            fail("Vulkan is not available");
        return {names, names + count};
    }

    VkSurfaceKHR_T* createVulkanSurface(VkInstance_T* instance) const override {
        VkSurfaceKHR surface = nullptr;
        if (!SDL_Vulkan_CreateSurface(window_, instance, nullptr, &surface))
            fail("Vulkan surface creation failed");
        return surface;
    }

private:
    SdlLibrary library_;
    SDL_Window* window_ = nullptr;
    SDL_GLContext context_ = nullptr;
    bool shouldClose_ = false;
};

} // namespace

std::unique_ptr<Window> createSdl3Window(const WindowDesc& desc) {
    return std::make_unique<Sdl3Window>(desc);
}

} // namespace gea
