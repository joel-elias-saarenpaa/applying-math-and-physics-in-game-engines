add_subdirectory("my_math")

add_executable(t3 test_math.cpp ${GAME_MAT_PHYS_INC_FILES})
target_link_libraries(t3 mikroplot glm my_math)
target_compile_definitions(t3 PRIVATE
    SUBMISSIONS_DIR_PATH="${CMAKE_SOURCE_DIR}/submissions/t3/"
)