add_executable(t7 collision_demo.cpp ${GAME_MAT_PHYS_INC_FILES})
target_link_libraries(t7
 glad
 glfw
 imgui
 my_math
)
target_compile_definitions(t7 PRIVATE
    SUBMISSIONS_DIR_PATH="${CMAKE_SOURCE_DIR}/submissions/t7/"
)
