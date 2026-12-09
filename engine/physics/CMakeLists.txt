add_library(tesract_physics OBJECT world.cpp collisions.cpp sweep.cpp)
target_include_directories(tesract_physics PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(tesract_physics PUBLIC tesract_core tesract_mathematics)
