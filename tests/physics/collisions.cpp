#include "../check.hpp"

#include <tesract/physics/world.hpp>

namespace {

void bounce(tesract::physics::Shape moving, tesract::physics::Shape fixed, bool static_first = true)
{
    using namespace tesract::physics;
    PhysicsWorld world;
    const Body wall{.id = {1}, .motion = Motion::static_body, .shape = fixed, .restitution = 1.0};
    const Body ball{.id = {2}, .shape = moving, .position = {0.75, 0}, .velocity = {-2, 0},
        .restitution = 1.0};
    auto one = world.add_body(static_first ? wall : ball);
    auto two = world.add_body(static_first ? ball : wall);
    check(std::holds_alternative<std::monostate>(one) && std::holds_alternative<std::monostate>(two),
        "Set up the collision pair");
    check(std::holds_alternative<std::monostate>(world.resolve_collisions()), "Resolve contact");
    const auto& geometry = world.contacts().front();
    check(geometry.first.value == 1 && geometry.second.value == 2 && geometry.normal == Vec2{1, 0}
            && geometry.penetration == 0.25 && geometry.point.y == 0.0,
        "Contact geometry follows stable ID order even when bodies were inserted in reverse");
    check(world.find_body({1})->position == Vec2{} && world.find_body({1})->velocity == Vec2{},
        "Static bodies are unaffected");
    check(world.find_body({2})->position == Vec2{1, 0} && world.find_body({2})->velocity == Vec2{2, 0},
        "The body separates and bounces along the contact normal");
    check(std::holds_alternative<std::monostate>(world.resolve_collisions())
            && world.find_body({2})->velocity == Vec2{2, 0},
        "Separating contacts do not apply a second impulse");
}

} // namespace

int main()
{
    using namespace tesract::physics;
    bounce(Circle{}, Circle{});
    bounce(Aabb{}, Aabb{});
    bounce(Circle{}, Aabb{});
    bounce(Circle{}, Aabb{}, false);

    PhysicsWorld world;
    check(std::holds_alternative<std::monostate>(world.add_body(
        Body{.id = {1}, .position = {-0.4, 0}, .velocity = {1, 0}, .restitution = 1.0})),
        "Add first dynamic circle");
    check(std::holds_alternative<std::monostate>(world.add_body(
        Body{.id = {2}, .position = {0.4, 0}, .velocity = {-1, 0}, .restitution = 1.0})),
        "Add second dynamic circle");
    check(std::holds_alternative<std::monostate>(world.resolve_collisions()), "Resolve two dynamic circles");
    check(world.find_body({1})->velocity == Vec2{-1, 0} && world.find_body({2})->velocity == Vec2{1, 0},
        "Equal masses exchange normal velocity in an elastic collision");

    PhysicsWorld ordered;
    const auto add = [&](Body body) {
        check(std::holds_alternative<std::monostate>(ordered.add_body(body)), "Add tracked body");
    };
    add({.id = {7}, .position = {8, 0}});
    add({.id = {9}, .velocity = {0, 0}});
    add({.id = {5}, .motion = Motion::static_body, .position = {8, -1}});
    add({.id = {2}, .motion = Motion::static_body, .position = {0, -1}});
    const auto step = [&](double time, CollisionPhase phase) {
        check(std::holds_alternative<std::monostate>(ordered.resolve_collisions(time)), "Track contacts");
        const auto events = ordered.collision_events();
        check(events.size() == 2 && events[0].payload.contact.first.value == 2
                && events[1].payload.contact.first.value == 5 && events[0].simulation_time == time
                && events[1].simulation_time == time && events[0].payload.phase == phase
                && events[1].payload.phase == phase, "Collision transitions are ordered by body IDs and stamped by step");
    };
    step(0.01, CollisionPhase::enter);
    step(0.02, CollisionPhase::stay);
    check(std::holds_alternative<std::monostate>(ordered.remove_body({7}))
            && std::holds_alternative<std::monostate>(ordered.remove_body({9})), "Remove previously contacting bodies");
    step(0.03, CollisionPhase::exit);
    check(ordered.contacts().empty(), "Exit events refer to previous geometry and leave no active contacts");

    PhysicsWorld rolling;
    check(std::holds_alternative<std::monostate>(rolling.add_body(
        Body{.id = {1}, .motion = Motion::static_body, .shape = Aabb{{2, 0.5}},
            .position = {0, -0.5}, .restitution = 0, .friction = 0.5})), "Add a rough stationary surface");
    check(std::holds_alternative<std::monostate>(rolling.add_body(
        Body{.id = {2}, .position = {0, 0.375}, .velocity = {3, -2}, .restitution = 0,
            .inertia = 0.125, .friction = 0.5})), "Add a sliding circle");
    check(std::holds_alternative<std::monostate>(rolling.resolve_collisions()), "Resolve a frictional impact");
    const auto* circle = rolling.find_body({2});
    check(circle->velocity == Vec2{2, 0} && circle->angular_velocity == -4.0,
        "The Coulomb-limited impulse reduces sliding and gives the circle spin");
    check(rolling.find_body({1})->angular_velocity == 0.0, "The static AABB does not spin");
}
