#pragma once

#include "gea/backend.hpp"

#include <memory>

namespace gea {

class Window;

struct Color {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 1.0f;
};

/// Deliberately tiny: it grows as the engine learns to draw things.
class Renderer {
public:
    virtual ~Renderer() = default;
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    /// Clears the window to one colour and presents it. Follows window resizes by itself.
    virtual void drawFrame(const Color& clear) = 0;

protected:
    Renderer() = default;
};

/// The window must have been created for the same API and must outlive the renderer.
/// Throws std::runtime_error if the API is not in this build or can't be initialised.
std::unique_ptr<Renderer> createRenderer(GraphicsApi api, Window& window);

} // namespace gea
