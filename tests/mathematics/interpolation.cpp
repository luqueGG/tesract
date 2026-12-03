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
}
