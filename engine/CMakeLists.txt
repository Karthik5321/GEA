add_library(gea STATIC
    src/backend.cpp
    src/window/window.cpp
    src/renderer/renderer.cpp
)
target_include_directories(gea PUBLIC include PRIVATE src)
gea_set_warnings(gea)

if(GEA_WINDOW_GLFW)
    target_sources(gea PRIVATE src/window/glfw_window.cpp)
    target_compile_definitions(gea PRIVATE GEA_WINDOW_GLFW)
    target_link_libraries(gea PRIVATE glfw)
endif()
if(GEA_WINDOW_SDL3)
    target_sources(gea PRIVATE src/window/sdl3_window.cpp)
    target_compile_definitions(gea PRIVATE GEA_WINDOW_SDL3)
    target_link_libraries(gea PRIVATE SDL3::SDL3)
endif()
if(GEA_GFX_OPENGL)
    target_sources(gea PRIVATE src/renderer/opengl_renderer.cpp)
    target_compile_definitions(gea PRIVATE GEA_GFX_OPENGL)
    target_link_libraries(gea PRIVATE glad)
endif()
if(GEA_GFX_VULKAN)
    target_sources(gea PRIVATE src/renderer/vulkan_renderer.cpp)
    target_compile_definitions(gea PRIVATE GEA_GFX_VULKAN VK_NO_PROTOTYPES)
    target_link_libraries(gea PRIVATE volk::volk Vulkan::Headers)
endif()
