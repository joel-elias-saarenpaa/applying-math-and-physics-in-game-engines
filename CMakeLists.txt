# Specify minimum supported cmake version
cmake_minimum_required(VERSION 3.10)

# Project TTV22SPMatematiikkaaJaFysiikkaaPeliohjelmoijille
project(TTV22SPMatematiikkaaJaFysiikkaaPeliohjelmoijille)

## Use C++20:
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Ulkoiset kirjastot:
set(MIKROPLOT_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory("ext/mikroplot-main")

# Include polut + filet:
include_directories("include")
file(GLOB_RECURSE GAME_MAT_PHYS_INC_FILES "./include/*.h")

# suoritattavat sovellukset:
add_executable(hello_world notebooks/main_hello_world.cpp ${GAME_MAT_PHYS_INC_FILES})
target_link_libraries(hello_world mikroplot)

