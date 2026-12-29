#include "gea/window.hpp"
#include "renderer/backends.hpp"

#include <glad/gl.h>

#include <iostream>
#include <stdexcept>

namespace gea {
namespace {

class OpenGLRenderer final : public Renderer {
public:
    explicit OpenGLRenderer(Window& window) : window_(window) {
        if (!gladLoadGL(window.glLoader()))
            throw std::runtime_error("OpenGL: could not load functions");
        std::cout << "OpenGL " << glGetString(GL_VERSION) << " on " << glGetString(GL_RENDERER)
                  << '\n';
    }

    void drawFrame(const Color& clear) override {
        const Extent size = window_.framebufferSize();
        glViewport(0, 0, size.width, size.height);
        glClearColor(clear.r, clear.g, clear.b, clear.a);
        glClear(GL_COLOR_BUFFER_BIT);
        window_.swapBuffers();
    }

private:
    Window& window_;
};

} // namespace

std::unique_ptr<Renderer> createOpenGLRenderer(Window& window) {
    return std::make_unique<OpenGLRenderer>(window);
}

} // namespace gea
