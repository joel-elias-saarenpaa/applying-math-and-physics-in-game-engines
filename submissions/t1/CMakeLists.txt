add_executable(t1 test_draw_functions.cpp ${GAME_MAT_PHYS_INC_FILES})
target_link_libraries(t1 mikroplot glm)