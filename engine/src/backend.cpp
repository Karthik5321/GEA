#include "gea/backend.hpp"

namespace gea {

std::string_view toString(WindowBackend backend) {
    switch (backend) {
    case WindowBackend::Glfw:
        return "glfw";
    case WindowBackend::Sdl3:
        return "sdl3";
    }
    return "unknown";
}

std::string_view toString(GraphicsApi api) {
    switch (api) {
    case GraphicsApi::OpenGL:
        return "opengl";
    case GraphicsApi::Vulkan:
        return "vulkan";
    }
    return "unknown";
}

std::optional<WindowBackend> parseWindowBackend(std::string_view name) {
    for (auto backend : {WindowBackend::Glfw, WindowBackend::Sdl3})
        if (name == toString(backend))
            return backend;
    return std::nullopt;
}

std::optional<GraphicsApi> parseGraphicsApi(std::string_view name) {
    for (auto api : {GraphicsApi::OpenGL, GraphicsApi::Vulkan})
        if (name == toString(api))
            return api;
    return std::nullopt;
}

const std::vector<WindowBackend>& availableWindowBackends() {
    static const std::vector<WindowBackend> backends{
#ifdef GEA_WINDOW_GLFW
        WindowBackend::Glfw,
#endif
#ifdef GEA_WINDOW_SDL3
        WindowBackend::Sdl3,
#endif
    };
    return backends;
}

const std::vector<GraphicsApi>& availableGraphicsApis() {
    static const std::vector<GraphicsApi> apis{
#ifdef GEA_GFX_OPENGL
        GraphicsApi::OpenGL,
#endif
#ifdef GEA_GFX_VULKAN
        GraphicsApi::Vulkan,
#endif
    };
    return apis;
}

} // namespace gea
