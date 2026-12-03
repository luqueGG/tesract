#include "../check.hpp"

#include <tesract/physics/world.hpp>

#include <cmath>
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

    using tesract::mathematics::rk4;
    PhysicsWorld projectile;
    const Body launched{.id = {1}, .position = {0, 100}, .velocity = {8, 15}};
    check(std::holds_alternative<std::monostate>(projectile.add_body(launched)), "Add a projectile");
    for (int i = 0; i < 500; ++i) {
        check(std::holds_alternative<std::monostate>(projectile.integrate(rk4, i * 0.01, 0.01)),
            "Advance the projectile by a fixed step");
    }
    const Vec2 exact{40, 100 + 15 * 5 - 0.5 * 9.81 * 25};
    check(tesract::mathematics::length(projectile.find_body({1})->position - exact) <= 1e-6,
        "QA-03 RK4 projectile position after 5 s");

    check(std::holds_alternative<std::monostate>(spring_world.set_forces({{}, 1, {{{1}, {2}, 4, 1}}})),
        "Use the damped oscillator without gravity");
    const auto initial = std::get<Observables>(spring_world.observables());
    for (int i = 0; i < 100; ++i) {
        check(std::holds_alternative<std::monostate>(spring_world.integrate(rk4, i * 0.01, 0.01)),
            "Advance the spring-mass-damper");
    }
    const auto final = std::get<Observables>(spring_world.observables());
    check(final.elastic_energy + final.kinetic_energy < initial.elastic_energy + initial.kinetic_energy
            && spring_world.find_body({2})->position == anchor.position,
        "Damping dissipates energy and the spring anchor remains fixed");

    PhysicsWorld rotating;
    check(std::holds_alternative<std::monostate>(rotating.add_body(
        Body{.id = {1}, .inertia = 2.0, .applied_torque = 3.0})), "Add a body with applied torque");
    check(std::holds_alternative<std::monostate>(rotating.integrate(rk4, 0.0, 1.0)), "Integrate rotation");
    const auto* rotated = rotating.find_body({1});
    check(std::abs(rotated->angle - 0.75) < 1e-12 && std::abs(rotated->angular_velocity - 1.5) < 1e-12,
        "RK4 agrees with the constant-torque analytical angular motion");
}
