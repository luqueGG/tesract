find_package(nlohmann_json 3.12.0 EXACT CONFIG QUIET)
if(NOT nlohmann_json_FOUND)
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    FetchContent_Declare(tesract_json
        URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
        URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
    )
    FetchContent_MakeAvailable(tesract_json)
endif()

add_library(tesract_api OBJECT simulation.cpp projectile.cpp configuration.cpp)
target_include_directories(tesract_api PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(tesract_api PUBLIC tesract_runtime PRIVATE nlohmann_json::nlohmann_json)
