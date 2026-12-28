cmake_minimum_required(VERSION 3.10)

project(EvoCore)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Bez podanego typu budowania kompilator nie optymalizuje (-O0) i symulacja
# chodzi kilka razy wolniej - domyślnie budujemy więc wersję Release
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Typ budowania" FORCE)
endif()

include(FetchContent)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG        2.6.2
)

# Budujemy tylko to, co potrzebne, jako biblioteki statyczne dla EvoCore
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(SFML)

# Dear ImGui + nakładka dla SFML (panel sterowania symulacją)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.91.1
)
FetchContent_MakeAvailable(imgui)

set(IMGUI_DIR ${imgui_SOURCE_DIR})
set(IMGUI_SFML_FIND_SFML OFF CACHE BOOL "" FORCE)
set(IMGUI_SFML_IMGUI_DEMO OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    imgui-sfml
    GIT_REPOSITORY https://github.com/SFML/imgui-sfml.git
    GIT_TAG        v2.6.1
)
FetchContent_MakeAvailable(imgui-sfml)

add_executable(EvoCore
    src/main.cpp
    src/Simulation.cpp
    src/World.cpp
    src/WorldObject.cpp
    src/Test.cpp
    src/Herbivore.cpp
    src/Predator.cpp
    src/Food.cpp
    src/NeuralNetwork.cpp
)

target_include_directories(EvoCore PRIVATE include)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(EvoCore PRIVATE -Wall -Wextra -Wpedantic)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    target_compile_options(EvoCore PRIVATE /W4)
endif()

target_link_libraries(EvoCore PRIVATE ImGui-SFML::ImGui-SFML sfml-graphics sfml-window sfml-system)