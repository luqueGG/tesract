cmake_minimum_required(VERSION 3.21)

project(TescRacT LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(engine/core)

add_library(tesract_mathematics INTERFACE)
target_link_libraries(tesract_mathematics INTERFACE tesract_core)

add_library(tesract STATIC)
target_link_libraries(tesract PRIVATE tesract_core tesract_mathematics)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
