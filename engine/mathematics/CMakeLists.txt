add_library(tesract_mathematics OBJECT
    linear_algebra.cpp
    quadrature.cpp
    roots.cpp
    ode.cpp
    interpolation.cpp
    differentiation.cpp
)
target_link_libraries(tesract_mathematics PUBLIC tesract_core)
target_include_directories(tesract_mathematics PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
