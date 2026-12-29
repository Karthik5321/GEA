#include "window/backends.hpp"

#include <stdexcept>

namespace gea {

std::unique_ptr<Window> createWindow(WindowBackend backend, const WindowDesc& desc) {
    switch (backend) {
#ifdef GEA_WINDOW_GLFW
    case WindowBackend::Glfw:
        return createGlfwWindow(desc);
#endif
#ifdef GEA_WINDOW_SDL3
    case WindowBackend::Sdl3:
        return createSdl3Window(desc);
#endif
    default:
        break;
    }
    throw std::runtime_error("window backend not in this build: " + std::string(toString(backend)));
}

} // namespace gea
