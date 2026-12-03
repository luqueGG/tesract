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
}
