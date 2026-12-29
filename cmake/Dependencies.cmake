# Window libraries and graphics APIs.
#
# Nothing is downloaded until a target asks for it, so an OpenGL experiment
# never pays for Vulkan, and so on. To try a new library, add a branch to
# gea_use_window() or gea_use_graphics().

include(FetchContent)

FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.5.1
    GIT_SHALLOW    ON
    EXCLUDE_FROM_ALL SYSTEM)

FetchContent_Declare(SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-3.4.22
    GIT_SHALLOW    ON
    EXCLUDE_FROM_ALL SYSTEM)

# Keep these two on the same tag.
FetchContent_Declare(VulkanHeaders
    GIT_REPOSITORY https://github.com/KhronosGroup/Vulkan-Headers.git
    GIT_TAG        vulkan-sdk-1.4.370.0
    GIT_SHALLOW    ON
    EXCLUDE_FROM_ALL SYSTEM)
FetchContent_Declare(volk
    GIT_REPOSITORY https://github.com/zeux/volk.git
    GIT_TAG        vulkan-sdk-1.4.370.0
    GIT_SHALLOW    ON
    EXCLUDE_FROM_ALL SYSTEM)

# gea_use_window(<target> GLFW|SDL3|NONE)
# Also defines GEA_WINDOW_<NAME> for the target.
function(gea_use_window target library)
    if(library STREQUAL "GLFW")
        set(GLFW_BUILD_DOCS OFF)
        set(GLFW_BUILD_TESTS OFF)
        set(GLFW_BUILD_EXAMPLES OFF)
        set(GLFW_INSTALL OFF)
        FetchContent_MakeAvailable(glfw)
        target_link_libraries(${target} PRIVATE glfw)
        # The graphics API headers are included explicitly, not through GLFW.
        target_compile_definitions(${target} PRIVATE GLFW_INCLUDE_NONE)
    elseif(library STREQUAL "SDL3")
        # Static, so there is no DLL to copy next to the executable.
        set(SDL_SHARED OFF)
        set(SDL_STATIC ON)
        set(SDL_TEST_LIBRARY OFF)
        FetchContent_MakeAvailable(SDL3)
        target_link_libraries(${target} PRIVATE SDL3::SDL3)
    elseif(library STREQUAL "NONE")
        # Raw platform code (Win32, X11, Cocoa, ...): link what you need yourself.
    else()
        message(FATAL_ERROR "${target}: unknown window library '${library}' (GLFW, SDL3, NONE)")
    endif()
    target_compile_definitions(${target} PRIVATE GEA_WINDOW_${library})
endfunction()

# gea_use_graphics(<target> OPENGL|VULKAN|D3D11|D3D12|METAL|NONE)
# Also defines GEA_GRAPHICS_<NAME> for the target.
function(gea_use_graphics target api)
    if(api STREQUAL "OPENGL")
        # glad loads OpenGL at run time, so there is no system library to link.
        if(NOT TARGET glad)
            add_library(glad STATIC EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/third_party/glad/src/gl.c")
            target_include_directories(glad SYSTEM PUBLIC "${PROJECT_SOURCE_DIR}/third_party/glad/include")
        endif()
        target_link_libraries(${target} PRIVATE glad)
    elseif(api STREQUAL "VULKAN")
        # volk loads Vulkan at run time; the SDK is only needed for validation
        # layers and shader compilers.
        set(VOLK_PULL_IN_VULKAN OFF)
        FetchContent_MakeAvailable(VulkanHeaders volk)
        target_link_libraries(volk PUBLIC Vulkan::Headers)
        target_link_libraries(${target} PRIVATE volk::volk)
        # Stops GLFW/vulkan.h declaring prototypes that would clash with volk.
        target_compile_definitions(${target} PRIVATE VK_NO_PROTOTYPES)
    elseif(api STREQUAL "D3D11" OR api STREQUAL "D3D12")
        if(NOT WIN32)
            message(FATAL_ERROR "${target}: ${api} is only available on Windows")
        endif()
        string(TOLOWER "${api}" d3d)
        target_link_libraries(${target} PRIVATE ${d3d} dxgi dxguid d3dcompiler)
    elseif(api STREQUAL "METAL")
        if(NOT APPLE)
            message(FATAL_ERROR "${target}: METAL is only available on Apple platforms")
        endif()
        target_link_libraries(${target} PRIVATE
            "-framework Metal" "-framework QuartzCore" "-framework Foundation")
    elseif(api STREQUAL "NONE")
        # Software rendering, or SDL's own renderer / GPU API.
    else()
        message(FATAL_ERROR
            "${target}: unknown graphics API '${api}' (OPENGL, VULKAN, D3D11, D3D12, METAL, NONE)")
    endif()
    target_compile_definitions(${target} PRIVATE GEA_GRAPHICS_${api})
endfunction()
