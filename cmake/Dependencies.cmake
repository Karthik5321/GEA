# Third-party libraries, pinned by version and hash, downloaded at configure time.
# Only what the enabled backends need is fetched.
include(FetchContent)

function(gea_fetch name url sha256)
    FetchContent_Declare(${name} URL ${url} URL_HASH SHA256=${sha256} SYSTEM)
    FetchContent_MakeAvailable(${name})
endfunction()

if(GEA_WINDOW_GLFW)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    gea_fetch(glfw
        https://github.com/glfw/glfw/archive/refs/tags/3.5.1.tar.gz
        5234f4f29473e9a06bc7847d8371858dd135d38466eeeaa652fdc9f8f9ff0c20)
endif()

if(GEA_WINDOW_SDL3)
    # Shared, because static SDL3 and GLFW both define the same Wayland protocol symbols.
    set(SDL_SHARED ON CACHE BOOL "" FORCE)
    set(SDL_STATIC OFF CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    # SDL is only used for windows so far. Defaults rather than FORCE, so a subsystem can be
    # turned on for an experiment, e.g. -DSDL_AUDIO=ON or -DSDL_GPU=ON.
    set(SDL_AUDIO OFF CACHE BOOL "SDL audio subsystem")
    set(SDL_CAMERA OFF CACHE BOOL "SDL camera subsystem")
    set(SDL_GPU OFF CACHE BOOL "SDL GPU API")
    set(SDL_RENDER OFF CACHE BOOL "SDL 2D renderer")
    gea_fetch(SDL3
        https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.4.22.tar.gz
        57f2e10625fcc9190e3393d1c28dc9162e86c72414c50fff679d3e3c3519c349)
endif()

if(GEA_GFX_OPENGL)
    # OpenGL function loader. Generated code, checked in; see third_party/glad/README.md.
    add_library(glad STATIC ${PROJECT_SOURCE_DIR}/third_party/glad/src/gl.c)
    target_include_directories(glad SYSTEM PUBLIC ${PROJECT_SOURCE_DIR}/third_party/glad/include)
endif()

if(GEA_GFX_VULKAN)
    # Headers plus volk (loads Vulkan at run time), so building needs no Vulkan SDK.
    gea_fetch(VulkanHeaders
        https://github.com/KhronosGroup/Vulkan-Headers/archive/refs/tags/vulkan-sdk-1.4.370.0.tar.gz
        e5c30210ffe513138552c12f5e3cc98224c9982df6ed93a4b7c76e7a8524ac1e)
    gea_fetch(volk
        https://github.com/zeux/volk/archive/refs/tags/vulkan-sdk-1.4.370.0.tar.gz
        95a1baa6c87a59da748f16a8aa96e44e6b2a5ae37d5e4969d6a00f39a0024292)
endif()

if(GEA_BUILD_TESTS)
    set(DOCTEST_NO_INSTALL ON CACHE BOOL "" FORCE)
    gea_fetch(doctest
        https://github.com/doctest/doctest/archive/refs/tags/v2.5.3.tar.gz
        174ebc4e769928959614789c5b4e9c3d0a0f81a62bb608756b127bfebfb21331)
endif()
