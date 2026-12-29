cmake_minimum_required(VERSION 3.28)

project(GEA VERSION 0.1.0 LANGUAGES C CXX)

if(APPLE)
    enable_language(OBJCXX) # needed for Metal
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

option(GEA_WARNINGS_AS_ERRORS "Treat warnings in GEA code as errors" OFF)
option(GEA_SANITIZERS "Build GEA code with address (and, off MSVC, undefined) sanitizers" OFF)

include(cmake/CompilerOptions.cmake)
include(cmake/Dependencies.cmake)
include(cmake/Experiment.cmake)

add_subdirectory(engine)

# Every experiments/<name>/ that has a CMakeLists.txt is picked up automatically.
file(GLOB experiment_files CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/experiments/*/CMakeLists.txt")
foreach(experiment_file IN LISTS experiment_files)
    get_filename_component(experiment_dir "${experiment_file}" DIRECTORY)
    add_subdirectory("${experiment_dir}")
endforeach()
