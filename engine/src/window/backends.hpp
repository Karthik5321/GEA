#pragma once

#include "gea/window.hpp"

namespace gea {

std::unique_ptr<Window> createGlfwWindow(const WindowDesc& desc);
std::unique_ptr<Window> createSdl3Window(const WindowDesc& desc);

} // namespace gea
