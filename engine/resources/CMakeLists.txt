add_library(tesract_resources OBJECT measurements.cpp cache.cpp document.cpp)
target_compile_features(tesract_resources PUBLIC cxx_std_20)
target_include_directories(tesract_resources PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(tesract_resources PUBLIC tesract_core PRIVATE tesract_platform_filesystem)
