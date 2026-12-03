#include <tesract/physics/world.hpp>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <optional>
#include <utility>

namespace tesract::physics {
namespace {

struct Geometry {
    Vec2 normal;
    double depth;
    Vec2 point;
};

double sign(double coordinate)
{
    return coordinate < 0.0 ? -1.0 : 1.0;
}

std::optional<Geometry> contact(Vec2 delta, Circle first, Circle second)
{
    const double distance = mathematics::length(delta);
    const double depth = first.radius + second.radius - distance;
    if (depth < 0.0) {
        return std::nullopt;
    }
    const Vec2 normal = distance == 0.0 ? Vec2{1, 0} : Vec2{delta.x / distance, delta.y / distance};
    return Geometry{normal, depth, normal * std::midpoint(first.radius, distance - second.radius)};
}

std::optional<Geometry> contact(Vec2 delta, Aabb first, Aabb second)
{
    const double x = first.half_extents.x + second.half_extents.x - std::abs(delta.x);
    const double y = first.half_extents.y + second.half_extents.y - std::abs(delta.y);
    if (x < 0.0 || y < 0.0) {
        return std::nullopt;
    }
    const auto overlap_center = [](double offset, double a, double b) {
        return std::midpoint(std::max(-a, offset - b), std::min(a, offset + b));
    };
    if (x <= y) {
        const double direction = sign(delta.x);
        const double face = std::midpoint(direction * first.half_extents.x, delta.x - direction * second.half_extents.x);
        return Geometry{{direction, 0}, x, {face, overlap_center(delta.y, first.half_extents.y, second.half_extents.y)}};
    }
    const double direction = sign(delta.y);
    const double face = std::midpoint(direction * first.half_extents.y, delta.y - direction * second.half_extents.y);
    return Geometry{{0, direction}, y, {overlap_center(delta.x, first.half_extents.x, second.half_extents.x), face}};
}

std::optional<Geometry> contact(Vec2 center, Aabb box, Circle circle)
{
    const auto [width, height] = box.half_extents;
    const Vec2 nearest{std::clamp(center.x, -width, width), std::clamp(center.y, -height, height)};
    const auto offset = center - nearest;
    const double distance = mathematics::length(offset);
    if (distance > circle.radius) {
        return std::nullopt;
    }
    if (distance > 0.0) {
        return Geometry{{offset.x / distance, offset.y / distance}, circle.radius - distance, nearest};
    }
    const double x = width - std::abs(center.x);
    const double y = height - std::abs(center.y);
    if (x <= y) {
        const double direction = sign(center.x);
        return Geometry{{direction, 0}, x + circle.radius, {direction * width, center.y}};
    }
    const double direction = sign(center.y);
    return Geometry{{0, direction}, y + circle.radius, {center.x, direction * height}};
}

std::optional<Geometry> contact(Vec2 delta, Circle circle, Aabb box)
{
    auto result = contact(delta * -1.0, box, circle);
    if (result) {
        result->normal = result->normal * -1.0;
        result->point = result->point + delta;
    }
    return result;
}

bool finite(Vec2 value)
{
    return std::isfinite(value.x) && std::isfinite(value.y);
}

double first_weight(const Body& first, const Body& second)
{
    if (first.motion == Motion::static_body) {
        return 0.0;
    }
    if (second.motion == Motion::static_body) {
        return 1.0;
    }
    const double scale = std::max(first.mass, second.mass);
    const double a = first.mass / scale;
    const double b = second.mass / scale;
    return b / (a + b);
}

struct ContactMass {
    double inverse_mass;
    double inverse_inertia;
    double lever;
};

ContactMass contact_mass(const Body& body, double direction)
{
    if (body.motion == Motion::static_body) {
        return {};
    }
    // Circular bodies can roll. An AABB retains a fixed collision orientation.
    if (const auto* circle = std::get_if<Circle>(&body.shape)) {
        return {1.0 / body.mass, 1.0 / body.inertia, circle->radius * direction};
    }
    return {1.0 / body.mass, 0.0, 0.0};
}

bool apply_friction(Body& first, Body& second, Vec2 normal, double normal_speed_change)
{
    const double coefficient = std::min(first.friction, second.friction);
    if (coefficient == 0.0) {
        return true;
    }
    const Vec2 tangent{-normal.y, normal.x};
    const auto a = contact_mass(first, 1.0);
    const auto b = contact_mass(second, -1.0);
    const double linear = a.inverse_mass + b.inverse_mass;
    const double effective = linear + a.lever * a.lever * a.inverse_inertia + b.lever * b.lever * b.inverse_inertia;
    const double slip = mathematics::dot(second.velocity - first.velocity, tangent)
        + b.lever * second.angular_velocity - a.lever * first.angular_velocity;
    const double limit = coefficient * (normal_speed_change / linear);
    if (!std::isfinite(effective) || effective <= 0.0 || !std::isfinite(slip) || !std::isfinite(limit)) {
        return false;
    }
    const double impulse = std::clamp(-slip / effective, -limit, limit);
    first.velocity = first.velocity - tangent * (impulse * a.inverse_mass);
    second.velocity = second.velocity + tangent * (impulse * b.inverse_mass);
    first.angular_velocity -= impulse * a.lever * a.inverse_inertia;
    second.angular_velocity += impulse * b.lever * b.inverse_inertia;
    return std::isfinite(first.angular_velocity) && std::isfinite(second.angular_velocity);
}

bool resolve(Body& first, Body& second, Geometry collision)
{
    if (!finite(collision.normal) || !std::isfinite(collision.depth)) {
        return false;
    }
    const auto normal = collision.normal;
    const double weight_a = first_weight(first, second);
    const double weight_b = first_weight(second, first);
    if (collision.depth > 0.0) {
        first.position = first.position - normal * (collision.depth * weight_a);
        second.position = second.position + normal * (collision.depth * weight_b);
    }

    const double approach = mathematics::dot(second.velocity - first.velocity, normal);
    if (!std::isfinite(approach)) {
        return false;
    }
    if (approach < 0.0) {
        const double bounce = 1.0 + std::min(first.restitution, second.restitution);
        first.velocity = first.velocity + normal * ((approach * weight_a) * bounce);
        second.velocity = second.velocity - normal * ((approach * weight_b) * bounce);
        if (!apply_friction(first, second, normal, -approach * bounce)) {
            return false;
        }
    }
    return finite(first.position) && finite(second.position)
        && finite(first.velocity) && finite(second.velocity);
}

auto pair_key(const Contact& contact)
{
    return std::pair{contact.first.value, contact.second.value};
}

std::vector<CollisionEvent> transitions(std::span<const Contact> previous,
    std::span<const Contact> current, double time)
{
    std::vector<CollisionEvent> events;
    auto before = previous.begin();
    auto after = current.begin();
    while (before != previous.end() || after != current.end()) {
        if (after == current.end() || (before != previous.end() && pair_key(*before) < pair_key(*after))) {
            events.push_back({time, {CollisionPhase::exit, *before}});
            ++before;
        } else if (before == previous.end() || pair_key(*after) < pair_key(*before)) {
            events.push_back({time, {CollisionPhase::enter, *after}});
            ++after;
        } else {
            events.push_back({time, {CollisionPhase::stay, *after}});
            ++before;
            ++after;
        }
    }
    return events;
}

} // namespace

core::Status PhysicsWorld::resolve_collisions(double time)
{
    if (!std::isfinite(time)) {
        return core::Error{core::ErrorCode::non_finite_input, "Collision time must be finite"};
    }
    auto staged = bodies_;
    std::vector<Contact> contacts;
    for (std::size_t i = 0; i < staged.size(); ++i) {
        for (std::size_t j = i + 1; j < staged.size(); ++j) {
            auto& first = staged[i];
            auto& second = staged[j];
            if (first.motion == Motion::static_body && second.motion == Motion::static_body) {
                continue;
            }
            const auto delta = second.position - first.position;
            const auto collision = std::visit([&](auto a, auto b) { return contact(delta, a, b); },
                first.shape, second.shape);
            if (!collision) {
                continue;
            }
            const auto point = first.position + collision->point;
            if (!finite(point) || !resolve(first, second, *collision)) {
                return core::Error{core::ErrorCode::non_finite_result, "Collision geometry or response overflowed"};
            }
            if (first.id.value < second.id.value) {
                contacts.push_back({first.id, second.id, point, collision->normal, collision->depth});
            } else {
                contacts.push_back({second.id, first.id, point, collision->normal * -1.0, collision->depth});
            }
        }
    }
    std::ranges::sort(contacts, {}, pair_key);
    auto events = transitions(contacts_, contacts, time);
    bodies_ = std::move(staged);
    contacts_ = std::move(contacts);
    collision_events_ = std::move(events);
    return std::monostate{};
}

} // namespace tesract::physics
