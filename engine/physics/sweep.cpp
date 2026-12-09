#include <tesract/physics/sweep.hpp>

#include <tesract/mathematics/roots.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numeric>

namespace tesract::physics {
namespace {

using mathematics::Vec2;
using mathematics::dot;
using Hit = std::optional<SweepHit>;
using core::Error;
using core::ErrorCode;

Vec2 at(Vec2 point, Vec2 delta, double fraction)
{
    return {std::fma(fraction, delta.x, point.x), std::fma(fraction, delta.y, point.y)};
}

double magnitude_scale(Vec2 point, Vec2 delta, double radius)
{
    return std::max({std::abs(point.x), std::abs(point.y), std::abs(delta.x), std::abs(delta.y), radius});
}

bool valid(Vec2 value)
{
    return std::isfinite(value.x) && std::isfinite(value.y);
}

bool continuous(CollisionMode mode)
{
    return mode == CollisionMode::closed_form || mode == CollisionMode::bisection || mode == CollisionMode::illinois;
}

// On this interval the vector from the closest feature to the moving point is affine.
core::Result<Hit> first_contact(Vec2 point, Vec2 delta, double radius, double limit, CollisionMode mode)
{
    const double scale = magnitude_scale(point, delta, radius);
    point = {point.x / scale, point.y / scale};
    delta = {delta.x / scale, delta.y / scale};
    radius /= scale;
    const double radius_squared = radius * radius;
    const double a = dot(delta, delta);
    const double b = dot(point, delta);
    const double c = dot(point, point) - radius_squared;
    const double slop = 8.0 * std::numeric_limits<double>::epsilon() * radius_squared;
    const auto hit = [&](double fraction) -> Hit {
        const auto normal = at(point, delta, fraction);
        const double length = mathematics::length(normal);
        return SweepHit{fraction, length == 0.0 ? Vec2{1.0, 0.0}
                                               : Vec2{normal.x / length, normal.y / length}};
    };
    if (b >= 0.0 || a == 0.0) {
        return Hit{};
    }
    if (c <= slop) {
        return hit(0.0);
    }
    const double closest = std::min(-b / a, limit);
    const auto residual = [&](double t) {
        const auto separation = at(point, delta, t);
        return dot(separation, separation) - radius_squared;
    };
    const double minimum = residual(closest);
    if (minimum > slop) {
        return Hit{};
    }
    if (minimum >= -slop) {
        return hit(closest);
    }

    if (mode == CollisionMode::closed_form) {
        if (point.y == 0.0 && delta.y == 0.0) {
            return hit(std::clamp((std::copysign(radius, point.x) - point.x) / delta.x, 0.0, limit));
        }
        if (point.x == 0.0 && delta.x == 0.0) {
            return hit(std::clamp((std::copysign(radius, point.y) - point.y) / delta.y, 0.0, limit));
        }
        // Evaluate the discriminant geometrically at the unconstrained closest point.
        // Using the complementary root formula avoids subtracting close numbers.
        const double margin = -residual(-b / a);
        const double entry = c / (-b + std::sqrt(a * std::max(0.0, margin)));
        return hit(std::clamp(entry, 0.0, closest));
    }

    // Fractional tolerance, shared by both iterative methods.
    constexpr mathematics::BisectionOptions options{1e-12, 100};
    auto root = mode == CollisionMode::bisection
        ? mathematics::bisection(residual, 0.0, closest, options)
        : mathematics::illinois(residual, 0.0, closest, options);
    if (const auto* error = std::get_if<Error>(&root)) {
        return *error;
    }
    return hit(std::get<mathematics::Root>(root).value);
}

double feature(double midpoint, double extent)
{
    return midpoint < -extent ? -extent : midpoint > extent ? extent : 0.0;
}

} // namespace

core::Result<std::optional<SweepHit>> sweep_circle(Vec2 offset, Vec2 displacement,
    double combined_radius, CollisionMode mode)
{
    if (!valid(offset) || !valid(displacement) || !std::isfinite(combined_radius)
        || combined_radius <= 0.0 || !continuous(mode)) {
        return Error{ErrorCode::invalid_argument, "A sweep requires finite geometry and a continuous mode"};
    }
    return first_contact(offset, displacement, combined_radius, 1.0, mode);
}

core::Result<std::optional<SweepHit>> sweep_box(Vec2 offset, Vec2 displacement,
    double radius, Vec2 half_extents, CollisionMode mode)
{
    if (!valid(offset) || !valid(displacement) || !valid(half_extents)
        || !std::isfinite(radius) || radius <= 0.0 || half_extents.x <= 0.0 || half_extents.y <= 0.0
        || !continuous(mode)) {
        return Error{ErrorCode::invalid_argument, "A sweep requires finite geometry and a continuous mode"};
    }
    const auto end = offset + displacement;
    if (!valid(end)) {
        return Error{ErrorCode::non_finite_result, "Swept position overflowed"};
    }
    if (std::min(offset.x, end.x) > half_extents.x + radius
        || std::max(offset.x, end.x) < -half_extents.x - radius
        || std::min(offset.y, end.y) > half_extents.y + radius
        || std::max(offset.y, end.y) < -half_extents.y - radius) {
        return Hit{};
    }

    std::array<double, 6> boundaries{0.0, 1.0, 1.0, 1.0, 1.0, 1.0};
    std::size_t count = 2;
    const auto cut = [&](double position, double travel, double extent) {
        if (travel == 0.0) return;
        for (const double face : {-extent, extent}) {
            const double t = (face - position) / travel;
            if (t > 0.0 && t < 1.0) boundaries[count++] = t;
        }
    };
    cut(offset.x, displacement.x, half_extents.x);
    cut(offset.y, displacement.y, half_extents.y);
    std::ranges::sort(boundaries);
    for (std::size_t i = 1; i < boundaries.size(); ++i) {
        const double lower = boundaries[i - 1];
        const double upper = boundaries[i];
        if (lower == upper) continue;
        const auto middle = at(offset, displacement, std::midpoint(lower, upper));
        const auto start = at(offset, displacement, lower);
        const bool outside_x = std::abs(middle.x) > half_extents.x;
        const bool outside_y = std::abs(middle.y) > half_extents.y;
        const Vec2 point{outside_x ? start.x - feature(middle.x, half_extents.x) : 0.0,
            outside_y ? start.y - feature(middle.y, half_extents.y) : 0.0};
        const Vec2 delta{outside_x ? displacement.x : 0.0, outside_y ? displacement.y : 0.0};
        auto result = first_contact(point, delta, radius, upper - lower, mode);
        if (auto* hit = std::get_if<Hit>(&result)) {
            if (!*hit) continue;
            (*hit)->fraction += lower;
        }
        return result;
    }
    return Hit{};
}

} // namespace tesract::physics
