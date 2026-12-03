#include "../check.hpp"

#include <tesract/mathematics/interpolation.hpp>

#include <array>
#include <cmath>

int main()
{
    using namespace tesract::mathematics;
    using tesract::core::Error;

    const std::array knots{Knot{-1, 1}, Knot{0, 0}, Knot{2, 4}};
    check(std::get<double>(interpolate_polynomial(knots, 1.5)) == 2.25,
        "The interpolating polynomial reproduces a quadratic");
    check(std::get<double>(interpolate_polynomial(knots, 2)) == 4,
        "Polynomial interpolation reproduces the knot value");
    const std::array duplicate{Knot{0, 1}, Knot{0, 2}};
    check(std::holds_alternative<Error>(interpolate_polynomial(duplicate, 1)),
        "Duplicate knots are rejected");

    const std::array lower{-1.0, -1.0};
    const std::array diagonal{4.0, 4.0, 4.0};
    const std::array rhs{2.0, 4.0, 10.0};
    const auto solved = solve_tridiagonal(lower, diagonal, lower, rhs);
    const auto& x = std::get<std::vector<double>>(solved);
    check(std::abs(x[0] - 1) < 1e-14 && std::abs(x[1] - 2) < 1e-14 && std::abs(x[2] - 3) < 1e-14,
        "Tridiagonal elimination solves the known system");
    const std::array zero{0.0};
    check(std::holds_alternative<Error>(solve_tridiagonal({}, zero, {}, zero)),
        "A zero pivot produces a diagnostic");
    check(std::holds_alternative<Error>(solve_tridiagonal({}, diagonal, lower, rhs)),
        "Incompatible dimensions are rejected");

    const std::array samples{Knot{0.0, 0.0}, Knot{0.2, 0.4}, Knot{0.6, 0.1}, Knot{1.0, 0.5}};
    const auto fitted = NaturalCubicSpline::fit(samples);
    const auto& spline = std::get<NaturalCubicSpline>(fitted);
    for (const auto& knot : samples) {
        const auto exact = std::get<SplineSample>(spline.sample(knot.x));
        check(std::abs(exact.value - knot.y) <= 1e-8, "QA-04 spline interpolates each knot");
    }
    for (std::size_t i = 1; i + 1 < samples.size(); ++i) {
        const auto x0 = samples[i].x;
        const auto left = std::get<SplineSample>(spline.sample(std::nextafter(x0, 0.0)));
        const auto right = std::get<SplineSample>(spline.sample(std::nextafter(x0, 1.0)));
        check(std::abs(left.derivative - right.derivative) <= 1e-8
                && std::abs(left.second_derivative - right.second_derivative) <= 1e-8,
            "QA-04 first and second derivatives agree across interior knots");
    }
    check(std::abs(std::get<SplineSample>(spline.sample(0)).second_derivative) < 1e-12
            && std::abs(std::get<SplineSample>(spline.sample(1)).second_derivative) < 1e-12,
        "Natural spline endpoints have zero curvature");
    check(std::holds_alternative<Error>(spline.sample(-1)), "Spline rejects extrapolation");
    const std::array pair{Knot{0, 0}, Knot{1, 2}};
    const auto line = std::get<NaturalCubicSpline>(NaturalCubicSpline::fit(pair));
    check(std::get<SplineSample>(line.sample(0.5)).value == 1, "Two knots produce a straight line");
}
