add_library(tesract_runtime OBJECT runtime.cpp)
target_include_directories(tesract_runtime PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(tesract_runtime PUBLIC tesract_scene tesract_physics tesract_core tesract_resources)
