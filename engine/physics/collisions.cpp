#include <tesract/physics/world.hpp>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace tesract::physics {
namespace {

struct Contact {
    Vec2 normal;
    double depth;
};

double sign(double coordinate)
{
    return coordinate < 0.0 ? -1.0 : 1.0;
}

std::optional<Contact> contact(Vec2 delta, Circle first, Circle second)
{
    const double distance = mathematics::length(delta);
    const double depth = first.radius + second.radius - distance;
    if (depth < 0.0) {
        return std::nullopt;
    }
    const Vec2 normal = distance == 0.0 ? Vec2{1, 0} : Vec2{delta.x / distance, delta.y / distance};
    return Contact{normal, depth};
}

std::optional<Contact> contact(Vec2 delta, Aabb first, Aabb second)
{
    const double x = first.half_extents.x + second.half_extents.x - std::abs(delta.x);
    const double y = first.half_extents.y + second.half_extents.y - std::abs(delta.y);
    if (x < 0.0 || y < 0.0) {
        return std::nullopt;
    }
    if (x <= y) {
        return Contact{{sign(delta.x), 0}, x};
    }
    return Contact{{0, sign(delta.y)}, y};
}

std::optional<Contact> contact(Vec2 center, Aabb box, Circle circle)
{
    const auto [width, height] = box.half_extents;
    const Vec2 nearest{std::clamp(center.x, -width, width), std::clamp(center.y, -height, height)};
    const auto offset = center - nearest;
    const double distance = mathematics::length(offset);
    if (distance > circle.radius) {
        return std::nullopt;
    }
    if (distance > 0.0) {
        return Contact{{offset.x / distance, offset.y / distance}, circle.radius - distance};
    }
    const double x = width - std::abs(center.x);
    const double y = height - std::abs(center.y);
    if (x <= y) {
        return Contact{{sign(center.x), 0}, x + circle.radius};
    }
    return Contact{{0, sign(center.y)}, y + circle.radius};
}

std::optional<Contact> contact(Vec2 delta, Circle circle, Aabb box)
{
    auto result = contact(delta * -1.0, box, circle);
    if (result) {
        result->normal = result->normal * -1.0;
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

bool resolve(Body& first, Body& second, Contact collision)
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
    }
    return finite(first.position) && finite(second.position)
        && finite(first.velocity) && finite(second.velocity);
}

} // namespace

core::Status PhysicsWorld::resolve_collisions()
{
    auto staged = bodies_;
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
            if (collision && !resolve(first, second, *collision)) {
                return core::Error{core::ErrorCode::non_finite_result, "Collision response overflowed"};
            }
        }
    }
    bodies_ = std::move(staged);
    return std::monostate{};
}

} // namespace tesract::physics
