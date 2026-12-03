cmake_minimum_required(VERSION 3.20)
project(Maze LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(maze_core
    Maze/Enemy.cpp
    Maze/Game.cpp
    Maze/InputHandler.cpp
    Maze/MainMenu.cpp
    Maze/Maze.cpp
    Maze/Player.cpp
    Maze/Renderer.cpp
    Maze/WorldGenerator.cpp
)
target_include_directories(maze_core PUBLIC Maze)

if(MSVC)
    target_compile_options(maze_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(maze_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(maze Maze/main.cpp)
target_link_libraries(maze PRIVATE maze_core)
if(WIN32)
    target_link_libraries(maze_core PUBLIC user32)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(maze_tests tests/GameLogicTests.cpp)
    target_link_libraries(maze_tests PRIVATE maze_core)
    add_test(NAME maze_logic COMMAND maze_tests)
    add_test(NAME maze_generation_seed_sweep COMMAND maze_tests --generation-seed-sweep)
endif()
