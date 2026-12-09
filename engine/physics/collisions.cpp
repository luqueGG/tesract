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

namespace tesract::physics {
namespace {

using core::Error;
using core::ErrorCode;

Vec2 moving_velocity(const Body& body)
{
    return body.motion == Motion::dynamic_body ? body.velocity : Vec2{};
}

core::Result<std::optional<SweepHit>> sweep(const Body& first, const Body& second,
    double duration, CollisionMode mode)
{
    const Vec2 offset = second.position - first.position;
    const Vec2 travel = (moving_velocity(second) - moving_velocity(first)) * duration;
    const auto* circle_first = std::get_if<Circle>(&first.shape);
    if (const auto* circle_second = std::get_if<Circle>(&second.shape)) {
        if (circle_first) {
            return sweep_circle(offset, travel, circle_first->radius + circle_second->radius, mode);
        }
        return sweep_box(offset, travel, circle_second->radius, std::get<Aabb>(first.shape).half_extents, mode);
    }
    auto result = sweep_box(offset * -1.0, travel * -1.0, circle_first->radius,
        std::get<Aabb>(second.shape).half_extents, mode);
    if (auto* hit = std::get_if<std::optional<SweepHit>>(&result); hit && *hit) {
        (*hit)->normal = (*hit)->normal * -1.0;
    }
    return result;
}

Contact impact_contact(const Body& first, const Body& second, Vec2 normal)
{
    const auto depth = std::visit([&](auto a, auto b) {
        const auto geometry = contact(second.position - first.position, a, b);
        return geometry ? geometry->depth : 0.0;
    }, first.shape, second.shape);
    Vec2 point;
    if (const auto* circle = std::get_if<Circle>(&first.shape)) {
        point = first.position + normal * circle->radius;
    } else {
        point = second.position - normal * std::get<Circle>(second.shape).radius;
    }
    if (first.id.value < second.id.value) {
        return {first.id, second.id, point, normal, depth};
    }
    return {second.id, first.id, point, normal * -1.0, depth};
}

struct Candidate {
    std::size_t first, second;
    SweepHit hit;
};

} // namespace

core::Status PhysicsWorld::validate_collision_mode(CollisionMode mode) const
{
    if (mode == CollisionMode::discrete) return std::monostate{};
    if (mode != CollisionMode::closed_form && mode != CollisionMode::bisection
        && mode != CollisionMode::illinois) {
        return Error{ErrorCode::invalid_argument, "Unknown collision mode"};
    }
    if (forces_.gravity != Vec2{} || forces_.damping != 0.0 || !forces_.springs.empty()) {
        return Error{ErrorCode::invalid_argument, "Continuous collisions require force-free translation"};
    }
    for (const auto& body : bodies_) {
        if (body.motion == Motion::static_body && body.velocity != Vec2{}) {
            return Error{ErrorCode::invalid_argument, "Continuous collisions require stationary static bodies"};
        }
        if (body.motion == Motion::dynamic_body && (!std::holds_alternative<Circle>(body.shape)
                || body.applied_acceleration != Vec2{} || body.applied_force != Vec2{})) {
            return Error{ErrorCode::invalid_argument, "Continuous collisions require unaccelerated dynamic circles"};
        }
    }
    return std::monostate{};
}

core::Status PhysicsWorld::advance_continuous(mathematics::OdeStepper stepper, double time,
    double dt, double next_time, CollisionMode mode)
{
    if (mode == CollisionMode::discrete || !stepper || !std::isfinite(time) || !std::isfinite(next_time)
        || next_time <= time || !std::isfinite(dt) || dt <= 0.0) {
        return Error{ErrorCode::invalid_argument, "Continuous collisions require a finite advancing step"};
    }
    if (auto status = validate_collision_mode(mode); std::holds_alternative<Error>(status)) {
        return status;
    }
    auto staged = *this;
    staged.impacts_.clear();
    double elapsed = 0.0;
    constexpr std::size_t max_impacts = 64;
    // Ignore a duplicate contact at the same numerical instant after applying its response.
    constexpr double same_time_fraction = 4e-12;
    while (elapsed < dt) {
        const double remaining = dt - elapsed;
        std::optional<Candidate> earliest;
        for (std::size_t i = 0; i < staged.bodies_.size(); ++i) {
            const auto& first = staged.bodies_[i];
            for (std::size_t j = i + 1; j < staged.bodies_.size(); ++j) {
                const auto& second = staged.bodies_[j];
                if (first.motion == Motion::static_body && second.motion == Motion::static_body) continue;
                auto query = sweep(first, second, remaining, mode);
                if (const auto* error = std::get_if<Error>(&query)) return *error;
                const auto& hit = std::get<std::optional<SweepHit>>(query);
                if (!hit || (earliest && hit->fraction >= earliest->hit.fraction)) continue;
                const double impact_time = time + (elapsed + remaining * hit->fraction);
                if (std::ranges::any_of(staged.impacts_, [&](const ImpactEvent& previous) {
                    const auto& pair = previous.payload;
                    const bool same_pair = (pair.first == first.id && pair.second == second.id)
                        || (pair.first == second.id && pair.second == first.id);
                    return same_pair && std::abs(impact_time - previous.simulation_time) <= same_time_fraction * dt;
                })) continue;
                earliest = Candidate{i, j, *hit};
            }
        }
        const double advance = earliest ? remaining * earliest->hit.fraction : remaining;
        if (advance > 0.0 && time + elapsed + advance > time + elapsed) {
            auto status = staged.integrate(stepper, time + elapsed, advance);
            if (std::holds_alternative<Error>(status)) return status;
        }
        elapsed = advance == remaining ? dt : elapsed + advance;
        if (!earliest) break;
        if (staged.impacts_.size() == max_impacts) {
            return Error{ErrorCode::non_convergence, "Continuous collision step exceeded its impact limit"};
        }
        auto& first = staged.bodies_[earliest->first];
        auto& second = staged.bodies_[earliest->second];
        const auto normal = earliest->hit.normal;
        const auto geometry = impact_contact(first, second, normal);
        if (!finite(geometry.point) || !resolve(first, second, {normal, geometry.penetration, geometry.point})) {
            return Error{ErrorCode::non_finite_result, "Continuous collision response overflowed"};
        }
        staged.impacts_.push_back({std::min(time + elapsed, next_time), geometry});
    }
    if (auto status = staged.resolve_collisions(next_time); std::holds_alternative<Error>(status)) {
        return status;
    }
    *this = std::move(staged);
    return std::monostate{};
}

} // namespace tesract::physics
