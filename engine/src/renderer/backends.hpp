#pragma once

#include "gea/renderer.hpp"

namespace gea {

std::unique_ptr<Renderer> createOpenGLRenderer(Window& window);
std::unique_ptr<Renderer> createVulkanRenderer(Window& window);

} // namespace gea
