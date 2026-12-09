#pragma once

#include <tesract/core/error.hpp>
#include <tesract/core/event.hpp>
#include <tesract/physics/sweep.hpp>
#include <tesract/core/id.hpp>
#include <tesract/mathematics/linear_algebra.hpp>
#include <tesract/mathematics/ode.hpp>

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
    double friction = 0.0;
};

struct Spring {
    core::BodyId first;
    core::BodyId second;
    double stiffness;
    double rest_length;
};

struct ForceSettings {
    Vec2 gravity{0.0, -9.81};
    double damping = 0.0;
    std::vector<Spring> springs{};
};

struct Observables {
    Vec2 momentum{};
    double kinetic_energy = 0.0;
    double gravitational_energy = 0.0;
    double elastic_energy = 0.0;
};

struct Contact {
    core::BodyId first;
    core::BodyId second;
    Vec2 point;
    Vec2 normal;
    double penetration;
};

enum class CollisionPhase { enter, stay, exit };

struct Collision {
    CollisionPhase phase;
    Contact contact;
};

using CollisionEvent = core::Event<Collision>;
using ImpactEvent = core::Event<Contact>;

class PhysicsWorld {
public:
    [[nodiscard]] core::Status add_body(Body body);
    [[nodiscard]] core::Status update_body(Body body);
    [[nodiscard]] core::Status remove_body(core::BodyId id);
    [[nodiscard]] const Body* find_body(core::BodyId id) const noexcept;
    [[nodiscard]] std::span<const Body> bodies() const noexcept { return bodies_; }

    [[nodiscard]] core::Status set_forces(ForceSettings settings);
    [[nodiscard]] core::Result<std::vector<Vec2>> accelerations() const;
    [[nodiscard]] core::Result<Observables> observables() const;
    [[nodiscard]] core::Status integrate(mathematics::OdeStepper stepper, double time, double dt);
    [[nodiscard]] core::Status resolve_collisions(double time = 0.0);
    [[nodiscard]] core::Status validate_collision_mode(CollisionMode mode) const;
    [[nodiscard]] core::Status advance_continuous(mathematics::OdeStepper stepper, double time,
        double dt, double next_time, CollisionMode mode);
    [[nodiscard]] std::span<const ImpactEvent> impacts() const noexcept { return impacts_; }
    [[nodiscard]] std::span<const Contact> contacts() const noexcept { return contacts_; }
    [[nodiscard]] std::span<const CollisionEvent> collision_events() const noexcept { return collision_events_; }

private:
    [[nodiscard]] std::vector<Vec2> evaluate_accelerations(std::span<const Body> bodies) const;
    std::vector<Body> bodies_;
    ForceSettings forces_;
    std::vector<Contact> contacts_;
    std::vector<CollisionEvent> collision_events_;
    std::vector<ImpactEvent> impacts_;
};

} // namespace tesract::physics
