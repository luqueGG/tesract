cmake_minimum_required(VERSION 3.21)

project(TescRacT LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

add_library(tesract_core INTERFACE)
target_compile_features(tesract_core INTERFACE cxx_std_20)

add_library(tesract_mathematics INTERFACE)
target_link_libraries(tesract_mathematics INTERFACE tesract_core)

add_library(tesract INTERFACE)
target_link_libraries(tesract INTERFACE tesract_core tesract_mathematics)
