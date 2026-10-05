add_subdirectory("particles")

add_executable(t5 particle_demo.cpp ${GAME_MAT_PHYS_INC_FILES})
target_link_libraries(t5 
	glad
	glfw
	imgui
	my_math
	particles
)
target_compile_definitions(t5 PRIVATE
    SUBMISSIONS_DIR_PATH="${CMAKE_SOURCE_DIR}/submissions/t5/"
)
