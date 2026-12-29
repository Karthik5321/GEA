# GEA

A learning project for game engine development: a place to try different window libraries and graphics APIs side by side.

## Layout

| Path | Purpose |
| --- | --- |
| `experiments/<name>/` | One small program per idea. Each picks its own window library and graphics API. |
| `engine/` | Shared code, once something is worth reusing. Linked into every experiment. |
| `cmake/` | Build helpers. Library versions are pinned in `cmake/Dependencies.cmake`. |
| `third_party/` | Vendored code (the glad OpenGL loader). |

## Choices

| Window | | Graphics | |
| --- | --- | --- | --- |
| `GLFW` | 3.5 | `OPENGL` | 4.6 core, via glad |
| `SDL3` | 3.4 | `VULKAN` | 1.4 headers, via volk |
| `NONE` | raw Win32 / X11 / Cocoa | `D3D11`, `D3D12` | Windows only |
| | | `METAL` | macOS only |
| | | `NONE` | software, or SDL's own renderer |

Libraries are downloaded the first time an experiment asks for them.

macOS only supports OpenGL up to 4.1, and needs MoltenVK for Vulkan.

## Requirements

CMake 3.28+, a C++20 compiler and Ninja (or Visual Studio 2022). On Ubuntu/Debian:

```sh
sudo apt install build-essential cmake ninja-build pkg-config \
    libgl-dev libegl-dev libwayland-dev wayland-protocols libxkbcommon-dev \
    libx11-dev libxext-dev libxrandr-dev libxinerama-dev libxcursor-dev \
    libxi-dev libxfixes-dev libxss-dev libxtst-dev
```

For Vulkan, also install the [Vulkan SDK](https://vulkan.lunarg.com/) to get validation layers and shader compilers.

## Build

```sh
cmake --preset debug
cmake --build --preset debug
```

Programs end up in `build/debug/bin/`. Other presets: `release`, `sanitize`, and on Windows `vs2022`.
On Windows, run the Ninja presets from a Visual Studio developer prompt.

## Add an experiment

Create `experiments/01-triangle/main.cpp` and `experiments/01-triangle/CMakeLists.txt`:

```cmake
gea_add_experiment(01-triangle
    WINDOW   GLFW
    GRAPHICS OPENGL
    SOURCES  main.cpp)
```

It is picked up on the next build. For a Windows-only experiment, add `PLATFORMS Windows` so other systems skip it.
