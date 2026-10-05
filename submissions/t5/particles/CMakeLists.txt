add_library(particles STATIC
 "${CMAKE_CURRENT_SOURCE_DIR}/include/particles/particles.h"
 "${CMAKE_CURRENT_SOURCE_DIR}/src/particles.cpp"
)
target_include_directories(particles PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(particles PUBLIC my_math)
