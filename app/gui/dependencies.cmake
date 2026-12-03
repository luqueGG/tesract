include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(tesract_imgui_source
    URL https://codeload.github.com/ocornut/imgui/tar.gz/refs/tags/v1.92.5
    URL_HASH SHA256=0eb50fe9aeba1a51f96b5843c7f630a32ed2e9362d693c61b87e4fa870cf826d
)
FetchContent_MakeAvailable(tesract_imgui_source)

add_library(tesract_imgui STATIC
    "${tesract_imgui_source_SOURCE_DIR}/imgui.cpp"
    "${tesract_imgui_source_SOURCE_DIR}/imgui_draw.cpp"
    "${tesract_imgui_source_SOURCE_DIR}/imgui_tables.cpp"
    "${tesract_imgui_source_SOURCE_DIR}/imgui_widgets.cpp"
    "${tesract_imgui_source_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp"
    "${tesract_imgui_source_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp"
)
target_include_directories(tesract_imgui SYSTEM PUBLIC "${tesract_imgui_source_SOURCE_DIR}")
target_link_libraries(tesract_imgui PRIVATE tesract_platform)
