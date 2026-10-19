add_subdirectory("physics")

add_executable(physics_demo physics_demo.cpp ${GAME_MAT_PHYS_INC_FILES})
target_link_libraries(physics_demo
 glad
 glfw
 imgui
 my_math
 physics
)
target_compile_definitions(physics_demo PRIVATE
    SUBMISSIONS_DIR_PATH="${CMAKE_SOURCE_DIR}/submissions/physics_demo/"
)
