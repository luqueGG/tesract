#include "../check.hpp"

#include <tesract/runtime/runtime.hpp>

#include <cmath>
#include <limits>

int main()
{
    using namespace tesract::runtime;
    using tesract::core::Error;
    using tesract::core::BodyId;
    using tesract::physics::Body;
    using tesract::physics::Vec2;

    SimulationRuntime runtime;
    check(std::holds_alternative<Error>(runtime.single_step()), "Initialize before advancing");
    Config config;
    config.forces.gravity = {};
    check(std::holds_alternative<std::monostate>(runtime.initialize(config)), "Initialize services");
    const SceneObject object{{.id = {1}, .body = BodyId{1}}, Body{.id = {1}}};
    check(std::holds_alternative<std::monostate>(runtime.queue_change(AddObject{object})),
        "Queue an object");
    check(runtime.scene_graph().nodes().empty() && runtime.physics_world().bodies().empty(),
        "The edit stays pending until a step boundary");
    check(std::holds_alternative<std::monostate>(runtime.single_step())
            && runtime.scene_graph().find({1}) && runtime.physics_world().find_body({1}),
        "A boundary installs matching scene and physics state");

    auto changed = object;
    changed.body->position = {2, 0};
    check(std::holds_alternative<std::monostate>(runtime.queue_change(UpdateObject{changed}))
            && std::holds_alternative<std::monostate>(runtime.queue_change(RemoveObject{{2}})),
        "Queue a valid update followed by an invalid removal");
    check(std::holds_alternative<Error>(runtime.single_step())
            && runtime.physics_world().find_body({1})->position == Vec2{},
        "A failed edit discards the whole batch");
    check(std::holds_alternative<std::monostate>(runtime.queue_change(UpdateObject{changed}))
            && std::holds_alternative<std::monostate>(runtime.single_step())
            && runtime.physics_world().find_body({1})->position == Vec2{2, 0}, "An update reaches Physics");
    check(std::holds_alternative<std::monostate>(runtime.queue_change(RemoveObject{{1}}))
            && std::holds_alternative<std::monostate>(runtime.single_step())
            && runtime.scene_graph().nodes().empty() && runtime.physics_world().bodies().empty(),
        "Removal releases the scene object and body together");
    Config invalid = config;
    invalid.timestep = 0.0;
    const double valid_time = runtime.time();
    check(std::holds_alternative<Error>(runtime.initialize(invalid)) && runtime.time() == valid_time,
        "QA-05 invalid timestep leaves the valid runtime intact");
    invalid = config;
    invalid.objects = {object};
    invalid.objects.front().body->mass = 0.0;
    check(std::holds_alternative<Error>(runtime.initialize(invalid)) && runtime.time() == valid_time,
        "QA-05 invalid mass leaves the valid runtime intact");

    Config unstable = config;
    unstable.timestep = 4.0;
    unstable.objects = {object};
    check(std::holds_alternative<std::monostate>(runtime.initialize(unstable)), "Initialize a valid resting body");
    const auto initial_snapshot = runtime.snapshot();
    auto overflow = object;
    overflow.body->applied_acceleration.x = std::numeric_limits<double>::max();
    check(std::holds_alternative<std::monostate>(runtime.queue_change(UpdateObject{overflow})),
        "The candidate acceleration is finite before the step");
    check(std::holds_alternative<Error>(runtime.single_step()) && runtime.time() == 0.0
            && runtime.physics_world().find_body({1})->applied_acceleration == Vec2{},
        "A failed step preserves the clock and last valid body state");
    check(runtime.snapshot() == initial_snapshot && runtime.measurements().empty(),
        "A failed step preserves the previous snapshot and emits no measurement");
    check(std::holds_alternative<std::monostate>(runtime.single_step()) && runtime.time() == 4.0,
        "A valid step can follow the rejected batch");
    check(runtime.snapshot() != initial_snapshot && initial_snapshot->measurement.time == 0.0
            && runtime.snapshot()->measurement.time == 4.0 && runtime.measurements().size() == 1
            && runtime.measurements().front() == runtime.snapshot()->measurement,
        "A valid step records a measurement and publishes a new immutable snapshot");
    check(std::holds_alternative<std::monostate>(runtime.start())
            && std::holds_alternative<std::monostate>(runtime.advance_step()) && runtime.time() == 8.0,
        "Start enables running steps");
    check(std::holds_alternative<std::monostate>(runtime.pause())
            && std::holds_alternative<Error>(runtime.advance_step()) && runtime.time() == 8.0,
        "Pause stops automatic advancement");
    check(std::holds_alternative<std::monostate>(runtime.single_step()) && runtime.time() == 12.0
            && runtime.playback() == Playback::paused, "Single step preserves pause");
    check(std::holds_alternative<std::monostate>(runtime.resume())
            && std::holds_alternative<std::monostate>(runtime.advance_step()) && runtime.time() == 16.0,
        "Resume restores continuous stepping");
    check(std::holds_alternative<std::monostate>(runtime.reset()) && runtime.time() == 0.0
            && runtime.playback() == Playback::ready && runtime.physics_world().find_body({1})->position == Vec2{},
        "Reset restores the original body state and clock");
    check(runtime.snapshot() == initial_snapshot && runtime.measurements().empty(),
        "Reset restores the original snapshot and clears measurements");
    Config limited = config;
    limited.timestep = 0.1;
    limited.duration = 0.25;
    limited.time_scale = 2.0;
    check(std::holds_alternative<std::monostate>(runtime.initialize(limited))
            && std::holds_alternative<std::monostate>(runtime.start()), "Configure a bounded simulation");
    for (int i = 0; i < 3; ++i) {
        check(std::holds_alternative<std::monostate>(runtime.advance_step()), "Advance the bounded simulation");
    }
    check(std::abs(runtime.time() - 0.3) < 1e-15 && runtime.playback() == Playback::paused
            && std::holds_alternative<Error>(runtime.resume())
            && std::holds_alternative<Error>(runtime.single_step()),
        "Running stops at the first whole step at or after the limit");
    limited.time_scale = 0.0;
    check(std::holds_alternative<Error>(runtime.initialize(limited)) && runtime.measurements().size() == 3,
        "An invalid time scale preserves completed measurements");
    check(std::holds_alternative<std::monostate>(runtime.reset()) && runtime.time() == 0.0,
        "Reset clears elapsed duration");
    check(std::holds_alternative<std::monostate>(runtime.shutdown()) && !runtime.initialized(),
        "Shutdown releases services");
}
