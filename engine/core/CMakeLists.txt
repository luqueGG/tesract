add_library(tesract_core OBJECT logger.cpp)
target_compile_features(tesract_core PUBLIC cxx_std_20)
target_include_directories(tesract_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
