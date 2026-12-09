#pragma once

#include <tesract/core/error.hpp>
#include <tesract/mathematics/linear_algebra.hpp>

#include <optional>

namespace tesract::physics {

enum class CollisionMode { discrete, closed_form, bisection, illinois };

struct SweepHit {
    double fraction; // Fraction of the supplied displacement, in [0, 1].
    mathematics::Vec2 normal; // Points from the obstacle towards the moving circle.
};

// The origin is the obstacle center. Each displacement describes linear motion for one step.
[[nodiscard]] core::Result<std::optional<SweepHit>> sweep_circle(
    mathematics::Vec2 offset, mathematics::Vec2 displacement, double combined_radius, CollisionMode mode);
[[nodiscard]] core::Result<std::optional<SweepHit>> sweep_box(
    mathematics::Vec2 offset, mathematics::Vec2 displacement, double radius,
    mathematics::Vec2 half_extents, CollisionMode mode);

} // namespace tesract::physics
