#include <tesract/physics/world.hpp>

#include <algorithm>
#include <cmath>
#include <type_traits>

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
        || !std::isfinite(body.applied_torque) || !std::isfinite(body.restitution)) {
        return Error{ErrorCode::non_finite_input, "Body properties must be finite"};
    }
    if (!body.id.valid() || !valid(body.shape)
        || (body.motion != Motion::dynamic_body && body.motion != Motion::static_body)
        || body.mass < 0.0 || body.inertia < 0.0
        || (body.motion == Motion::dynamic_body && (body.mass == 0.0 || body.inertia == 0.0))
        || body.restitution < 0.0 || body.restitution > 1.0) {
        return Error{ErrorCode::invalid_argument, "Invalid body identifier, motion, dimensions, mass, inertia or restitution"};
    }
    return std::monostate{};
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
    if (body.motion == Motion::static_body) {
        body.velocity = {};
        body.angular_velocity = 0.0;
    }
    bodies_.push_back(body);
    return std::monostate{};
}

const Body* PhysicsWorld::find_body(core::BodyId id) const noexcept
{
    const auto found = std::ranges::find(bodies_, id, &Body::id);
    return found == bodies_.end() ? nullptr : &*found;
}

} // namespace tesract::physics
