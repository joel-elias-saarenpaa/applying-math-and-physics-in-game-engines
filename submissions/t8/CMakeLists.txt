add_executable(t8 car_demo.cpp ${GAME_MAT_PHYS_INC_FILES})
target_link_libraries(t8
 glad
 glfw
 imgui
 my_math
)
target_compile_definitions(t8 PRIVATE
    SUBMISSIONS_DIR_PATH="${CMAKE_SOURCE_DIR}/submissions/t8/"
)
