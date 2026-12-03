add_executable(tesract_core_tests core.cpp)
target_link_libraries(tesract_core_tests PRIVATE tesract_core)
add_test(NAME core COMMAND tesract_core_tests)
