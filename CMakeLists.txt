cmake_minimum_required(VERSION 3.16)

project(PathfindingVisualizer
    VERSION 1.0.0
    DESCRIPTION "Interactive C++17 Pathfinding Algorithm Visualizer (BFS, DFS, Dijkstra, A*)"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Ensure compatibility with CMake 4.x for third-party subprojects
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 2.6.2
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(SFML)

add_library(pathfinding_core STATIC
    src/Grid.cpp
    src/Pathfinder.cpp
    src/MazeGenerator.cpp
    src/Benchmark.cpp
)

target_include_directories(pathfinding_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(pathfinding_visualizer
    src/main.cpp
    src/Visualizer.cpp
)

target_link_libraries(pathfinding_visualizer PRIVATE
    pathfinding_core
    sfml-graphics
    sfml-window
    sfml-system
)

if(MSVC)
    target_compile_options(pathfinding_core PRIVATE /W4 /permissive-)
    target_compile_options(pathfinding_visualizer PRIVATE /W4 /permissive-)
else()
    target_compile_options(pathfinding_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(pathfinding_visualizer PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(pathfinding_tests
        tests/test_pathfinding.cpp
    )

    target_link_libraries(pathfinding_tests PRIVATE
        pathfinding_core
    )

    if(MSVC)
        target_compile_options(pathfinding_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(pathfinding_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME PathfindingUnitTests COMMAND pathfinding_tests)
endif()
