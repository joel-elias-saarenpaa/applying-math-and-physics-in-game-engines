add_library(my_math STATIC
 "${CMAKE_CURRENT_SOURCE_DIR}/include/math/math.h"
 "${CMAKE_CURRENT_SOURCE_DIR}/src/math.cpp"
)
target_include_directories(my_math PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
