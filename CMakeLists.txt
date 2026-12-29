cmake_minimum_required(VERSION 3.25)
project(GEA VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# All programs and DLLs in one folder, so that Windows finds SDL3.dll.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Each backend can be switched off to skip downloading and building it.
option(GEA_WINDOW_GLFW "Build the GLFW window backend" ON)
option(GEA_WINDOW_SDL3 "Build the SDL3 window backend" ON)
option(GEA_GFX_OPENGL "Build the OpenGL 3.3 renderer" ON)
option(GEA_GFX_VULKAN "Build the Vulkan 1.3 renderer" ON)

option(GEA_BUILD_EXPERIMENTS "Build the standalone programs in experiments/" ON)
option(GEA_BUILD_TESTS "Build the unit tests" ON)
option(GEA_SMOKE_TESTS "Also run every backend pair in ctest (needs a display and GPU drivers)" OFF)
option(GEA_WERROR "Treat warnings in our own code as errors" OFF)

if(NOT GEA_WINDOW_GLFW AND NOT GEA_WINDOW_SDL3)
    message(FATAL_ERROR "Enable at least one of GEA_WINDOW_GLFW, GEA_WINDOW_SDL3")
endif()
if(NOT GEA_GFX_OPENGL AND NOT GEA_GFX_VULKAN)
    message(FATAL_ERROR "Enable at least one of GEA_GFX_OPENGL, GEA_GFX_VULKAN")
endif()

include(cmake/Warnings.cmake)
include(cmake/Dependencies.cmake)

if(GEA_BUILD_TESTS)
    enable_testing()
endif()

add_subdirectory(engine)
add_subdirectory(sandbox)
if(GEA_BUILD_EXPERIMENTS)
    add_subdirectory(experiments)
endif()
if(GEA_BUILD_TESTS)
    add_subdirectory(tests)
endif()
