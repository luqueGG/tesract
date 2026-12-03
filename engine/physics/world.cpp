#include <tesract/physics/world.hpp>

#include <algorithm>
#include <cmath>
#include <type_traits>
#include <utility>

namespace tesract::physics {
namespace {

using core::Error;
using core::ErrorCode;

bool finite(Vec2 value)
{
    return std::isfinite(value.x) && std::isfinite(value.y);
}

bool valid(const Shape& shape)
{
    return std::visit([](const auto& dimensions) {
        using Dimensions = std::decay_t<decltype(dimensions)>;
        if constexpr (std::is_same_v<Dimensions, Circle>) {
            return std::isfinite(dimensions.radius) && dimensions.radius > 0.0;
        } else {
            return finite(dimensions.half_extents)
                && dimensions.half_extents.x > 0.0 && dimensions.half_extents.y > 0.0;
        }
    }, shape);
}

core::Status validate(const Body& body)
{
    if (!finite(body.position) || !finite(body.velocity) || !finite(body.applied_acceleration)
        || !finite(body.applied_force) || !std::isfinite(body.mass) || !std::isfinite(body.inertia)
        || !std::isfinite(body.angle) || !std::isfinite(body.angular_velocity)
        || !std::isfinite(body.applied_torque) || !std::isfinite(body.restitution) || !std::isfinite(body.friction)) {
        return Error{ErrorCode::non_finite_input, "Body properties must be finite"};
    }
    if (!body.id.valid() || !valid(body.shape)
        || (body.motion != Motion::dynamic_body && body.motion != Motion::static_body)
        || body.mass < 0.0 || body.inertia < 0.0
        || (body.motion == Motion::dynamic_body && (body.mass == 0.0 || body.inertia == 0.0))
        || body.restitution < 0.0 || body.restitution > 1.0 || body.friction < 0.0) {
        return Error{ErrorCode::invalid_argument, "Invalid body identifier, motion, dimensions, mass, inertia, restitution or friction"};
    }
    return std::monostate{};
}

void make_stationary(Body& body)
{
    if (body.motion == Motion::static_body) {
        body.velocity = {};
        body.angular_velocity = 0.0;
    }
}

} // namespace

core::Status PhysicsWorld::add_body(Body body)
{
    auto validated = validate(body);
    if (std::holds_alternative<Error>(validated)) {
        return validated;
    }
    if (find_body(body.id)) {
        return Error{ErrorCode::invalid_argument, "Body identifier is already in use"};
    }
    make_stationary(body);
    bodies_.push_back(body);
    return std::monostate{};
}

core::Status PhysicsWorld::update_body(Body body)
{
    const auto found = std::ranges::find(bodies_, body.id, &Body::id);
    if (found == bodies_.end()) {
        return Error{ErrorCode::invalid_argument, "Body to update does not exist"};
    }
    auto validated = validate(body);
    if (std::holds_alternative<Error>(validated)) {
        return validated;
    }
    make_stationary(body);
    *found = body;
    return std::monostate{};
}

core::Status PhysicsWorld::remove_body(core::BodyId id)
{
    const auto found = std::ranges::find(bodies_, id, &Body::id);
    if (found == bodies_.end()) {
        return Error{ErrorCode::invalid_argument, "Body to remove does not exist"};
    }
    std::erase_if(forces_.springs, [&](const Spring& spring) { return spring.first == id || spring.second == id; });
    bodies_.erase(found);
    return std::monostate{};
}

const Body* PhysicsWorld::find_body(core::BodyId id) const noexcept
{
    const auto found = std::ranges::find(bodies_, id, &Body::id);
    return found == bodies_.end() ? nullptr : &*found;
}

core::Status PhysicsWorld::set_forces(ForceSettings settings)
{
    if (!finite(settings.gravity) || !std::isfinite(settings.damping) || settings.damping < 0.0) {
        return Error{ErrorCode::invalid_argument, "Gravity must be finite and damping nonnegative"};
    }
    for (const auto& spring : settings.springs) {
        if (!std::isfinite(spring.stiffness) || !std::isfinite(spring.rest_length)
            || spring.stiffness < 0.0 || spring.rest_length < 0.0 || spring.first == spring.second
            || !find_body(spring.first) || !find_body(spring.second)) {
            return Error{ErrorCode::invalid_argument, "Invalid spring properties or body identifiers"};
        }
    }
    forces_ = std::move(settings);
    return std::monostate{};
}

std::vector<Vec2> PhysicsWorld::evaluate_accelerations(std::span<const Body> bodies) const
{
    std::vector<Vec2> result(bodies.size());
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        const auto& body = bodies[i];
        if (body.motion == Motion::dynamic_body) {
            const Vec2 force = body.applied_force - body.velocity * forces_.damping;
            result[i] = forces_.gravity + body.applied_acceleration
                + Vec2{force.x / body.mass, force.y / body.mass};
        }
    }
    for (const auto& spring : forces_.springs) {
        const auto first = std::ranges::find(bodies, spring.first, &Body::id);
        const auto second = std::ranges::find(bodies, spring.second, &Body::id);
        const auto delta = second->position - first->position;
        const auto distance = mathematics::length(delta);
        if (distance == 0.0 || spring.stiffness == 0.0) {
            continue;
        }
        const double magnitude = spring.stiffness * (distance - spring.rest_length);
        const Vec2 force{(delta.x / distance) * magnitude, (delta.y / distance) * magnitude};
        const auto first_index = static_cast<std::size_t>(first - bodies.begin());
        const auto second_index = static_cast<std::size_t>(second - bodies.begin());
        if (first->motion == Motion::dynamic_body) {
            result[first_index] = result[first_index] + Vec2{force.x / first->mass, force.y / first->mass};
        }
        if (second->motion == Motion::dynamic_body) {
            result[second_index] = result[second_index] - Vec2{force.x / second->mass, force.y / second->mass};
        }
    }
    return result;
}

core::Result<std::vector<Vec2>> PhysicsWorld::accelerations() const
{
    auto result = evaluate_accelerations(bodies_);
    if (!std::ranges::all_of(result, finite)) {
        return Error{ErrorCode::non_finite_result, "Force evaluation produced non-finite acceleration"};
    }
    return result;
}

core::Result<Observables> PhysicsWorld::observables() const
{
    Observables result;
    for (const auto& body : bodies_) {
        if (body.motion == Motion::dynamic_body) {
            result.momentum = result.momentum + body.velocity * body.mass;
            result.kinetic_energy += 0.5 * body.mass * mathematics::dot(body.velocity, body.velocity)
                + (0.5 * body.inertia * body.angular_velocity) * body.angular_velocity;
            result.gravitational_energy -= body.mass * mathematics::dot(forces_.gravity, body.position);
        }
    }
    for (const auto& spring : forces_.springs) {
        if (spring.stiffness == 0.0) {
            continue;
        }
        const Vec2 displacement = find_body(spring.second)->position - find_body(spring.first)->position;
        const double stretch = mathematics::length(displacement) - spring.rest_length;
        result.elastic_energy += 0.5 * spring.stiffness * stretch * stretch;
    }
    if (!finite(result.momentum) || !std::isfinite(result.kinetic_energy)
        || !std::isfinite(result.gravitational_energy) || !std::isfinite(result.elastic_energy)) {
        return Error{ErrorCode::non_finite_result, "Physical measurements overflowed"};
    }
    return result;
}

core::Status PhysicsWorld::integrate(mathematics::OdeStepper stepper, double time, double dt)
{
    using mathematics::OdeState;

    if (!stepper || !std::isfinite(time) || !std::isfinite(dt) || dt <= 0.0
        || !std::isfinite(time + dt) || time + dt <= time) {
        return Error{ErrorCode::invalid_argument, "Physics requires a solver and a finite advancing timestep"};
    }
    if (bodies_.empty()) {
        return std::monostate{};
    }

    constexpr std::size_t coordinates = 3;
    const auto dimensions = bodies_.size() * coordinates;
    OdeState initial(dimensions * 2);
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        const auto index = coordinates * i;
        const auto& body = bodies_[i];
        initial[index] = body.position.x;
        initial[index + 1] = body.position.y;
        initial[index + 2] = body.angle;
        initial[dimensions + index] = body.velocity.x;
        initial[dimensions + index + 1] = body.velocity.y;
        initial[dimensions + index + 2] = body.angular_velocity;
    }

    auto trial = bodies_;
    const auto unpack = [&](std::span<const double> positions, std::span<const double> velocities) {
        for (std::size_t i = 0; i < trial.size(); ++i) {
            if (trial[i].motion == Motion::dynamic_body) {
                const auto index = coordinates * i;
                trial[i].position = {positions[index], positions[index + 1]};
                trial[i].angle = positions[index + 2];
                trial[i].velocity = {velocities[index], velocities[index + 1]};
                trial[i].angular_velocity = velocities[index + 2];
            }
        }
    };
    const auto acceleration = [&](double, std::span<const double> positions, std::span<const double> velocities) {
        unpack(positions, velocities);
        const auto values = evaluate_accelerations(trial);
        OdeState result;
        result.reserve(dimensions);
        for (std::size_t i = 0; i < values.size(); ++i) {
            result.push_back(values[i].x);
            result.push_back(values[i].y);
            const auto& body = trial[i];
            result.push_back(body.motion == Motion::dynamic_body ? body.applied_torque / body.inertia : 0.0);
        }
        return result;
    };
    const mathematics::OdeSystem system{
        [&](double at_time, std::span<const double> state) {
            const auto velocities = state.last(dimensions);
            auto change = acceleration(at_time, state.first(dimensions), velocities);
            change.insert(change.begin(), velocities.begin(), velocities.end());
            return change;
        },
        acceleration,
    };
    auto result = stepper(system, time, initial, dt);
    if (const auto* error = std::get_if<Error>(&result)) {
        return *error;
    }
    const auto state = std::span<const double>{std::get<OdeState>(result)};
    if (state.size() != initial.size()
        || !std::ranges::all_of(state, [](double value) { return std::isfinite(value); })) {
        return Error{ErrorCode::non_finite_result, "Solver returned an invalid body state"};
    }
    unpack(state.first(dimensions), state.last(dimensions));
    bodies_ = std::move(trial);
    return std::monostate{};
}

} // namespace tesract::physics
