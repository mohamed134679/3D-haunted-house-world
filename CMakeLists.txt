cmake_minimum_required(VERSION 3.16)
project(Project2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glfw3 REQUIRED)
find_package(OpenGL REQUIRED)
find_package(assimp REQUIRED)

add_executable(game main.cpp src/glad.c)
target_include_directories(game PRIVATE . include)
target_link_libraries(game PRIVATE glfw OpenGL::GL assimp::assimp)

# copy the shaders next to the game (re-copied automatically when you edit them)
configure_file(model.vert ${CMAKE_BINARY_DIR}/model.vert COPYONLY)
configure_file(model.frag ${CMAKE_BINARY_DIR}/model.frag COPYONLY)
# copy the models folder next to the game
file(COPY models DESTINATION ${CMAKE_BINARY_DIR})