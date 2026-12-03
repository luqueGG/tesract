add_library(tesract_api OBJECT simulation.cpp projectile.cpp)
target_include_directories(tesract_api PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(tesract_api PUBLIC tesract_runtime)
