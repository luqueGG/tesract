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
}
