# gea_add_experiment(<folder> LIBS <libraries...>)
# Builds <folder>/*.cpp into a program named after the folder.
function(gea_add_experiment name)
    cmake_parse_arguments(ARG "" "" "LIBS" ${ARGN})
    file(GLOB sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${name}/*.cpp)
    add_executable(${name} ${sources})
    target_link_libraries(${name} PRIVATE ${ARG_LIBS})
    gea_set_warnings(${name})
endfunction()

if(GEA_WINDOW_GLFW AND GEA_GFX_OPENGL)
    gea_add_experiment(01_glfw_opengl_triangle LIBS glfw glad)
endif()
