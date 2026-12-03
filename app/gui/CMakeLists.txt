add_library(tesract_gui_ui STATIC application.cpp measurement_plot.cpp)
target_include_directories(tesract_gui_ui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(tesract_gui_ui PUBLIC tesract_platform tesract
    PRIVATE tesract_visualization tesract_imgui)

add_executable(tesract_gui main.cpp)
target_link_libraries(tesract_gui PRIVATE tesract_gui_ui)
