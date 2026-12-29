#pragma once

#include <optional>
#include <string_view>
#include <vector>

namespace gea {

enum class WindowBackend { Glfw, Sdl3 };
enum class GraphicsApi { OpenGL, Vulkan };

std::string_view toString(WindowBackend backend);
std::string_view toString(GraphicsApi api);

std::optional<WindowBackend> parseWindowBackend(std::string_view name);
std::optional<GraphicsApi> parseGraphicsApi(std::string_view name);

/// Backends compiled into this build (see the GEA_WINDOW_* and GEA_GFX_* CMake options).
/// Never empty; the first entry is the default.
const std::vector<WindowBackend>& availableWindowBackends();
const std::vector<GraphicsApi>& availableGraphicsApis();

} // namespace gea
