add_library(tesract_scene OBJECT scene.cpp)
target_include_directories(tesract_scene PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(tesract_scene PUBLIC tesract_core tesract_mathematics)
