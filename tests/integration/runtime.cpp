#include "../check.hpp"

#include <tesract/runtime/runtime.hpp>

int main()
{
    using namespace tesract::runtime;
    using tesract::core::Error;
    using tesract::core::BodyId;
    using tesract::physics::Body;
    using tesract::physics::Vec2;

    SimulationRuntime runtime;
    check(std::holds_alternative<Error>(runtime.advance_step()), "Initialize before advancing");
    Config config;
    config.forces.gravity = {};
    check(std::holds_alternative<std::monostate>(runtime.initialize(config)), "Initialize services");
    const SceneObject object{{.id = {1}, .body = BodyId{1}}, Body{.id = {1}}};
    check(std::holds_alternative<std::monostate>(runtime.queue_change(AddObject{object})),
        "Queue an object");
    check(runtime.scene_graph().nodes().empty() && runtime.physics_world().bodies().empty(),
        "The edit stays pending until a step boundary");
    check(std::holds_alternative<std::monostate>(runtime.advance_step())
            && runtime.scene_graph().find({1}) && runtime.physics_world().find_body({1}),
        "A boundary installs matching scene and physics state");

    auto changed = object;
    changed.body->position = {2, 0};
    check(std::holds_alternative<std::monostate>(runtime.queue_change(UpdateObject{changed}))
            && std::holds_alternative<std::monostate>(runtime.queue_change(RemoveObject{{2}})),
        "Queue a valid update followed by an invalid removal");
    check(std::holds_alternative<Error>(runtime.advance_step())
            && runtime.physics_world().find_body({1})->position == Vec2{},
        "A failed edit discards the whole batch");
    check(std::holds_alternative<std::monostate>(runtime.queue_change(UpdateObject{changed}))
            && std::holds_alternative<std::monostate>(runtime.advance_step())
            && runtime.physics_world().find_body({1})->position == Vec2{2, 0}, "An update reaches Physics");
    check(std::holds_alternative<std::monostate>(runtime.queue_change(RemoveObject{{1}}))
            && std::holds_alternative<std::monostate>(runtime.advance_step())
            && runtime.scene_graph().nodes().empty() && runtime.physics_world().bodies().empty(),
        "Removal releases the scene object and body together");
    check(std::holds_alternative<std::monostate>(runtime.shutdown()) && !runtime.initialized(),
        "Shutdown releases services");
}
