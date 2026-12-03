#include "../check.hpp"

#include <tesract/physics/world.hpp>

#include <limits>

int main()
{
    using namespace tesract::physics;
    using tesract::core::Error;
    using tesract::core::ErrorCode;

    PhysicsWorld world;
    Body dynamic{.id = {1}};
    dynamic.angular_velocity = 2.0;
    dynamic.applied_torque = 3.0;
    check(std::holds_alternative<std::monostate>(world.add_body(dynamic)), "Add a dynamic circle");
    check(world.find_body({1})->applied_torque == 3.0 && world.find_body({1})->angular_velocity == 2.0,
        "Angular state and torque are stored for staged rotational support");

    Body fixed{.id = {2}, .motion = Motion::static_body, .shape = Aabb{}};
    fixed.mass = 0.0;
    fixed.velocity = {1.0, 2.0};
    check(std::holds_alternative<std::monostate>(world.add_body(fixed)) && world.find_body({2})->velocity == Vec2{},
        "Static AABBs remain stationary and accept zero mass");

    auto invalid = dynamic;
    invalid.id = {3};
    invalid.mass = 0.0;
    check(std::get<Error>(world.add_body(invalid)).code == ErrorCode::invalid_argument,
        "QA-05 zero dynamic mass is rejected");
    invalid.mass = 1.0;
    invalid.position.x = std::numeric_limits<double>::infinity();
    check(std::get<Error>(world.add_body(invalid)).code == ErrorCode::non_finite_input,
        "Non-finite body state is rejected");
    check(std::holds_alternative<Error>(world.add_body(dynamic)) && world.bodies().size() == 2,
        "Duplicate identifiers and invalid bodies leave the world unchanged");

    PhysicsWorld spring_world;
    Body moving{.id = {1}, .mass = 2.0, .position = {2, 3}, .velocity = {2, 0}};
    Body anchor{.id = {2}, .motion = Motion::static_body, .position = {0, 3}};
    check(std::holds_alternative<std::monostate>(spring_world.add_body(moving))
            && std::holds_alternative<std::monostate>(spring_world.add_body(anchor)), "Set up a spring");
    auto configured = spring_world.set_forces({{0, -10}, 1, {{{1}, {2}, 4, 1}}});
    check(std::holds_alternative<std::monostate>(configured), "Configure gravity, damping and a spring");
    const auto accelerations = std::get<std::vector<Vec2>>(spring_world.accelerations());
    check(accelerations[0] == Vec2{-3, -10} && accelerations[1] == Vec2{},
        "Gravity, damping and springs contribute to dynamic bodies only");
    const auto measurements = std::get<Observables>(spring_world.observables());
    check(measurements.momentum == Vec2{4, 0} && measurements.kinetic_energy == 4
            && measurements.gravitational_energy == 60 && measurements.elastic_energy == 2,
        "Momentum and supported energies match their analytical values");
    check(std::holds_alternative<Error>(spring_world.set_forces({{}, 0, {{{1}, {3}, 4, 1}}})),
        "Springs must reference existing bodies");
}
