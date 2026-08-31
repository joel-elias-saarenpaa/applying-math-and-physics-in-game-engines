add_executable(hello_world main_hello_world.cpp ${GAME_MAT_PHYS_INC_FILES})
target_link_libraries(hello_world mikroplot)

add_executable(test_imgui test_imgui.cpp ${GAME_MAT_PHYS_INC_FILES})
target_link_libraries(test_imgui mikroplot glm imgui)