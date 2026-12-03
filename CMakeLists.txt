cmake_minimum_required(VERSION 3.21)

project(TescRacT LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
option(TESRACT_BUILD_GUI "Build the interactive SDL3 application" OFF)

add_subdirectory(engine/core)
add_subdirectory(engine/mathematics)
add_subdirectory(engine/physics)
add_subdirectory(engine/scene)
add_subdirectory(engine/platform)
add_subdirectory(engine/resources)
add_subdirectory(engine/runtime)
add_subdirectory(engine/api)

add_library(tesract STATIC)
target_link_libraries(tesract PRIVATE tesract_core tesract_mathematics tesract_physics tesract_scene tesract_platform_filesystem tesract_resources tesract_runtime
    PUBLIC tesract_api)

add_subdirectory(examples/headless)

if(TESRACT_BUILD_GUI)
    include(app/gui/dependencies.cmake)
    add_subdirectory(engine/visualization)
    add_subdirectory(app/gui)
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
