add_executable(sandbox main.cpp)
target_link_libraries(sandbox PRIVATE gea)
gea_set_warnings(sandbox)
