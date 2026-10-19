add_library(physics STATIC
 "${CMAKE_CURRENT_SOURCE_DIR}/include/physics/physics.h"
 "${CMAKE_CURRENT_SOURCE_DIR}/src/physics.cpp"
)
target_include_directories(physics PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(physics PUBLIC my_math)
