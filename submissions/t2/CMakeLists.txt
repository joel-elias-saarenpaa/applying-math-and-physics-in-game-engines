add_executable(t2 test_integration.cpp ${GAME_MAT_PHYS_INC_FILES})
target_link_libraries(t2 mikroplot glm)
target_compile_definitions(t2 PRIVATE
    SUBMISSIONS_DIR_PATH="${CMAKE_SOURCE_DIR}/submissions/t2/"
)