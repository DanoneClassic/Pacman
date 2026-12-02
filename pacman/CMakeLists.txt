cmake_minimum_required(VERSION 3.16)
project(pacman_pcc VERSION 1.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(Threads REQUIRED)

add_compile_options(-Wall -Wextra -Wpedantic)

# Game rules: no I/O, no threads.
add_library(pacman_core STATIC
        src/core/GameState.cpp
        src/core/LevelGenerator.cpp
        src/core/Maze.cpp
)
target_include_directories(pacman_core PUBLIC src)

add_executable(pacman_pcc
        src/main.cpp
        src/app/Game.cpp
        src/io/Renderer.cpp
        src/io/Terminal.cpp
)
target_link_libraries(pacman_pcc PRIVATE pacman_core Threads::Threads)
target_compile_definitions(pacman_pcc PRIVATE PACMAN_VERSION="${PROJECT_VERSION}")

include(CTest)
if(BUILD_TESTING)
    add_executable(pacman_core_tests tests/core_tests.cpp)
    target_link_libraries(pacman_core_tests PRIVATE pacman_core)
    add_test(NAME core COMMAND pacman_core_tests)
endif()
