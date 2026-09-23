add_subdirectory("sat")

add_executable(t4 test_sat.cpp ${GAME_MAT_PHYS_INC_FILES})
target_link_libraries(t4 mikroplot glm sat my_math)
target_compile_definitions(t4 PRIVATE
    SUBMISSIONS_DIR_PATH="${CMAKE_SOURCE_DIR}/submissions/t4/"
)
