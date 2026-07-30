cmake_minimum_required(VERSION 3.10)

project(EvoCore)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 2.5 REQUIRED COMPONENTS graphics window system)

add_executable(EvoCore
    src/main.cpp
    src/Simulation.cpp
    src/World.cpp
    src/WorldObject.cpp
    src/Test.cpp
    src/Herbivore.cpp
    src/Predator.cpp
    src/Food.cpp
)

target_include_directories(EvoCore PRIVATE include)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(EvoCore PRIVATE -Wall -Wextra -Wpedantic)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    target_compile_options(EvoCore PRIVATE /W4)
endif()

target_link_libraries(EvoCore PRIVATE sfml-graphics sfml-window sfml-system)