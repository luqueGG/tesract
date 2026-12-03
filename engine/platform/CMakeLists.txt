find_package(SDL3 3.4.22 EXACT CONFIG REQUIRED)

add_library(tesract_platform STATIC window.cpp)
target_compile_features(tesract_platform PUBLIC cxx_std_20)
target_include_directories(tesract_platform PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(tesract_platform PUBLIC SDL3::SDL3)
