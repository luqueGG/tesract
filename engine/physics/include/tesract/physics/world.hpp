#pragma once

#include <tesract/core/error.hpp>
#include <tesract/core/id.hpp>
#include <tesract/mathematics/linear_algebra.hpp>

#include <span>
#include <variant>
#include <vector>

namespace tesract::physics {

using mathematics::Vec2;

struct Circle { double radius = 0.5; };
struct Aabb { Vec2 half_extents{0.5, 0.5}; };
using Shape = std::variant<Circle, Aabb>;

enum class Motion { static_body, dynamic_body };

struct Body {
    core::BodyId id;
    Motion motion = Motion::dynamic_body;
    Shape shape = Circle{};
    double mass = 1.0;
    Vec2 position{};
    Vec2 velocity{};
    Vec2 applied_acceleration{};
    Vec2 applied_force{};
    double restitution = 0.5;
    double inertia = 1.0;
    double angle = 0.0;
    double angular_velocity = 0.0;
    double applied_torque = 0.0;
};

class PhysicsWorld {
public:
    [[nodiscard]] core::Status add_body(Body body);
    [[nodiscard]] const Body* find_body(core::BodyId id) const noexcept;
    [[nodiscard]] std::span<const Body> bodies() const noexcept { return bodies_; }

private:
    std::vector<Body> bodies_;
};

} // namespace tesract::physics
