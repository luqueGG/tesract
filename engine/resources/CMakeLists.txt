add_library(tesract_resources OBJECT measurements.cpp)
target_compile_features(tesract_resources PUBLIC cxx_std_20)
target_include_directories(tesract_resources PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
