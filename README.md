# GEA

A game engine for learning: a small C++20 core where window libraries and graphics APIs can be
swapped, plus a place for throwaway experiments.

| | OpenGL 3.3 | Vulkan 1.3 |
|---|---|---|
| **GLFW** | yes | yes |
| **SDL3** | yes | yes |

For now the engine opens a window and clears it to a colour.

## Build and run

You need CMake 3.25+, Ninja and a C++20 compiler. The libraries are downloaded on the first
configure; the Vulkan SDK is optional (it adds the validation layer, which debug builds use).

On Ubuntu/Debian:

```sh
sudo apt install build-essential cmake ninja-build xorg-dev libwayland-dev wayland-protocols \
    libxkbcommon-dev libegl-dev libgl-dev vulkan-validationlayers
```

On Windows, use a "Developer PowerShell for VS", or open the folder in Visual Studio.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug

./build/debug/bin/sandbox --window glfw --gfx opengl
./build/debug/bin/sandbox --window sdl3 --gfx vulkan
./build/debug/bin/01_glfw_opengl_triangle
```

macOS is untested, and the Vulkan renderer doesn't support it.

## Layout

```
engine/include/gea/   public interfaces: Window, Renderer, backend names
engine/src/window/    one file per window library
engine/src/renderer/  one file per graphics API
sandbox/              runs the engine; pick backends on the command line
experiments/          standalone programs that use libraries directly
tests/                unit tests
third_party/          generated OpenGL loader
cmake/                dependencies (pinned versions) and warning flags
```

## Experiment

Try something new in `experiments/` first, without worrying about the engine. Make a folder with
a `main.cpp` and add one line to `experiments/CMakeLists.txt`:

```cmake
gea_add_experiment(02_my_idea LIBS SDL3::SDL3 glad)   # or LIBS gea to use the engine
```

When an idea works out, move it into the engine.

## Add a backend

For a window library (say Win32) or a graphics API (say DirectX 12):

1. Add it to the enum and the functions in `backend.hpp` / `backend.cpp`.
2. Add a `GEA_WINDOW_...` or `GEA_GFX_...` option in `CMakeLists.txt`, and its library in
   `cmake/Dependencies.cmake`.
3. Implement `Window` or `Renderer` in a new file, listed in `engine/CMakeLists.txt`.
4. Add it to `backends.hpp` and the `switch` in `window.cpp` or `renderer.cpp`.

A new graphics API also needs each window backend to handle it: check where they test `desc.api`.

## Options

Pass to `cmake --preset debug`, for example `-DGEA_WINDOW_SDL3=OFF` for a faster first build.

| Option | Default | |
|---|---|---|
| `GEA_WINDOW_GLFW`, `GEA_WINDOW_SDL3` | ON | window backends |
| `GEA_GFX_OPENGL`, `GEA_GFX_VULKAN` | ON | graphics backends |
| `GEA_BUILD_EXPERIMENTS`, `GEA_BUILD_TESTS` | ON | |
| `GEA_SMOKE_TESTS` | OFF | `ctest` also runs every backend pair in a real window |
| `GEA_WERROR` | OFF | warnings are errors |
