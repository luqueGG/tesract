#pragma once

#include <tesract/core/error.hpp>

#include <span>
#include <vector>

namespace tesract::mathematics {

struct Knot {
    double x;
    double y;
};

// Knots must be finite and strictly ordered by x.
[[nodiscard]] core::Result<double> interpolate_polynomial(std::span<const Knot> knots, double x);

// The off-diagonals have n - 1 elements. Elimination requires nonzero pivots.
[[nodiscard]] core::Result<std::vector<double>> solve_tridiagonal(
    std::span<const double> lower, std::span<const double> diagonal,
    std::span<const double> upper, std::span<const double> values);

struct SplineSample {
    double value;
    double derivative;
    double second_derivative;
};

class NaturalCubicSpline {
public:
    [[nodiscard]] static core::Result<NaturalCubicSpline> fit(std::span<const Knot> knots);
    [[nodiscard]] core::Result<SplineSample> sample(double x) const;

private:
    struct Segment { double a, b, c, d; };
    std::vector<double> knots_;
    std::vector<Segment> segments_;
};

} // namespace tesract::mathematics
