add_executable(tesract_core_tests core.cpp)
target_link_libraries(tesract_core_tests PRIVATE tesract_core)
add_test(NAME core COMMAND tesract_core_tests)

add_executable(tesract_linear_algebra_tests mathematics/linear_algebra.cpp)
target_link_libraries(tesract_linear_algebra_tests PRIVATE tesract_mathematics)
add_test(NAME mathematics.linear_algebra COMMAND tesract_linear_algebra_tests)

add_executable(tesract_quadrature_tests mathematics/quadrature.cpp)
target_link_libraries(tesract_quadrature_tests PRIVATE tesract_mathematics)
add_test(NAME mathematics.quadrature COMMAND tesract_quadrature_tests)

add_executable(tesract_roots_tests mathematics/roots.cpp)
target_link_libraries(tesract_roots_tests PRIVATE tesract_mathematics)
add_test(NAME mathematics.roots COMMAND tesract_roots_tests)

add_executable(tesract_ode_tests mathematics/ode.cpp)
target_link_libraries(tesract_ode_tests PRIVATE tesract_mathematics)
add_test(NAME mathematics.ode COMMAND tesract_ode_tests)

add_executable(tesract_interpolation_tests mathematics/interpolation.cpp)
target_link_libraries(tesract_interpolation_tests PRIVATE tesract_mathematics)
add_test(NAME mathematics.interpolation COMMAND tesract_interpolation_tests)

add_executable(tesract_differentiation_tests mathematics/differentiation.cpp)
target_link_libraries(tesract_differentiation_tests PRIVATE tesract_mathematics)
add_test(NAME mathematics.differentiation COMMAND tesract_differentiation_tests)

add_executable(tesract_physics_tests physics/world.cpp)
target_link_libraries(tesract_physics_tests PRIVATE tesract_physics tesract_mathematics)
add_test(NAME physics.world COMMAND tesract_physics_tests)

add_executable(tesract_collision_tests physics/collisions.cpp)
target_link_libraries(tesract_collision_tests PRIVATE tesract_physics tesract_mathematics)
add_test(NAME physics.collisions COMMAND tesract_collision_tests)

add_executable(tesract_scene_tests scene/scene.cpp)
target_link_libraries(tesract_scene_tests PRIVATE tesract_scene tesract_mathematics)
add_test(NAME scene.hierarchy COMMAND tesract_scene_tests)

add_executable(tesract_runtime_tests integration/runtime.cpp)
target_link_libraries(tesract_runtime_tests PRIVATE tesract_runtime tesract)
add_test(NAME runtime.fixed_step COMMAND tesract_runtime_tests)

add_executable(tesract_resource_cache_tests resources/cache.cpp)
target_link_libraries(tesract_resource_cache_tests PRIVATE tesract)
add_test(NAME resources.cache COMMAND tesract_resource_cache_tests)

add_executable(tesract_measurement_csv_tests resources/csv.cpp)
target_link_libraries(tesract_measurement_csv_tests PRIVATE tesract)
add_test(NAME resources.csv COMMAND tesract_measurement_csv_tests)

add_executable(tesract_headless_tests integration/headless.cpp)
target_link_libraries(tesract_headless_tests PRIVATE tesract)
add_test(NAME integration.headless COMMAND tesract_headless_tests)

add_executable(tesract_configuration_tests integration/configuration.cpp)
target_link_libraries(tesract_configuration_tests PRIVATE tesract)
add_test(NAME integration.configuration COMMAND tesract_configuration_tests)

add_executable(tesract_step_benchmark integration/step_benchmark.cpp)
target_link_libraries(tesract_step_benchmark PRIVATE tesract)

if(TESRACT_BUILD_GUI AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(tesract_platform_tests gui/platform.cpp)
    target_link_libraries(tesract_platform_tests PRIVATE tesract_platform tesract_imgui)
    add_test(NAME gui.platform COMMAND tesract_platform_tests)
    add_executable(tesract_visualization_tests gui/visualization.cpp)
    target_link_libraries(tesract_visualization_tests PRIVATE tesract_visualization)
    add_test(NAME gui.visualization COMMAND tesract_visualization_tests)
    add_executable(tesract_gui_workflow_tests gui/workflow.cpp)
    target_link_libraries(tesract_gui_workflow_tests PRIVATE tesract_gui_ui tesract_imgui)
    add_test(NAME gui.projectile_workflow COMMAND tesract_gui_workflow_tests)
    add_executable(tesract_measurement_plot_tests gui/measurement_plot.cpp)
    target_link_libraries(tesract_measurement_plot_tests PRIVATE tesract_gui_ui)
    add_test(NAME gui.measurement_plot COMMAND tesract_measurement_plot_tests)
    set_tests_properties(gui.platform gui.visualization gui.projectile_workflow PROPERTIES
        ENVIRONMENT "SDL_VIDEODRIVER=offscreen" TIMEOUT 20)
endif()

add_executable(tesract_ccd_tests integration/ccd.cpp)
target_link_libraries(tesract_ccd_tests PRIVATE tesract)
add_test(NAME integration.continuous_collisions COMMAND tesract_ccd_tests)

add_executable(tesract_ccd_benchmark integration/ccd_benchmark.cpp)
target_link_libraries(tesract_ccd_benchmark PRIVATE tesract)
