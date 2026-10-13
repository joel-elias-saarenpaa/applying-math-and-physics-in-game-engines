add_executable(t6 spring_demo.cpp ${GAME_MAT_PHYS_INC_FILES})
target_link_libraries(t6
 glad
 glfw
 imgui
 my_math
 particles
)
target_compile_definitions(t6 PRIVATE
    SUBMISSIONS_DIR_PATH="${CMAKE_SOURCE_DIR}/submissions/t6/"
)
