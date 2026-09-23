add_library(sat STATIC
 "${CMAKE_CURRENT_SOURCE_DIR}/include/sat/sat.h"
 "${CMAKE_CURRENT_SOURCE_DIR}/src/sat.cpp"
)
target_include_directories(sat PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(sat PUBLIC my_math)
