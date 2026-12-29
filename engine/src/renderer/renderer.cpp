#include "renderer/backends.hpp"

#include <stdexcept>
#include <string>

namespace gea {

std::unique_ptr<Renderer> createRenderer(GraphicsApi api, [[maybe_unused]] Window& window) {
    switch (api) {
#ifdef GEA_GFX_OPENGL
    case GraphicsApi::OpenGL:
        return createOpenGLRenderer(window);
#endif
#ifdef GEA_GFX_VULKAN
    case GraphicsApi::Vulkan:
        return createVulkanRenderer(window);
#endif
    default:
        break;
    }
    throw std::runtime_error("graphics API not in this build: " + std::string(toString(api)));
}

} // namespace gea
