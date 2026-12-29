# Code that has outgrown a single experiment goes here:
#   engine/include/gea/*.h   public headers  (#include <gea/...>)
#   engine/src/*.cpp         implementation
file(GLOB_RECURSE engine_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

if(engine_sources)
    add_library(gea_engine STATIC ${engine_sources})
    target_include_directories(gea_engine PUBLIC include PRIVATE src)
    gea_compiler_options(gea_engine)
else()
    # No sources yet: header-only, so the project still configures.
    add_library(gea_engine INTERFACE)
    target_include_directories(gea_engine INTERFACE include)
endif()

add_library(gea::engine ALIAS gea_engine)
