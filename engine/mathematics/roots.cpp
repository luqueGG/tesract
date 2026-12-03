#include <tesract/mathematics/roots.hpp>

#include <algorithm>
#include <cmath>
#include <numeric>

namespace tesract::mathematics {

using core::Error;
using core::ErrorCode;

core::Result<Root> bisection(const ScalarFunction& function, double lower, double upper,
    BisectionOptions options)
{
    if (!std::isfinite(lower) || !std::isfinite(upper) || !std::isfinite(options.x_tolerance)) {
        return Error{ErrorCode::non_finite_input, "Bisection bounds and tolerance must be finite"};
    }
    if (!function || !(lower < upper) || options.x_tolerance <= 0.0 || options.max_iterations == 0) {
        return Error{ErrorCode::invalid_argument, "Invalid bisection function, interval, or options"};
    }

    double at_lower = function(lower);
    const double at_upper = function(upper);
    if (!std::isfinite(at_lower) || !std::isfinite(at_upper)) {
        return Error{ErrorCode::non_finite_result, "Root function produced a non-finite endpoint value"};
    }
    if (at_lower == 0.0) {
        return Root{lower, 0.0, 0};
    }
    if (at_upper == 0.0) {
        return Root{upper, 0.0, 0};
    }
    if (std::signbit(at_lower) == std::signbit(at_upper)) {
        return Error{ErrorCode::not_bracketed, "Bisection requires opposite signs at the endpoints"};
    }

    for (std::size_t iteration = 0; iteration < options.max_iterations; ++iteration) {
        const double midpoint = std::midpoint(lower, upper);
        const double value = function(midpoint);
        if (!std::isfinite(value)) {
            return Error{ErrorCode::non_finite_result, "Root function produced a non-finite midpoint value"};
        }
        const double error_bound = std::max(midpoint - lower, upper - midpoint);
        if (value == 0.0 || error_bound <= options.x_tolerance) {
            return Root{midpoint, std::abs(value), iteration + 1};
        }
        if (midpoint == lower || midpoint == upper) {
            return Error{ErrorCode::non_convergence, "Bisection reached floating-point resolution"};
        }
        if (std::signbit(value) == std::signbit(at_lower)) {
            lower = midpoint;
            at_lower = value;
        } else {
            upper = midpoint;
        }
    }
    return Error{ErrorCode::non_convergence, "Bisection reached its iteration limit"};
}

core::Result<Root> newton_raphson(const ScalarFunction& function, const ScalarFunction& derivative,
    double initial, NewtonOptions options)
{
    if (!std::isfinite(initial) || !std::isfinite(options.residual_tolerance)) {
        return Error{ErrorCode::non_finite_input, "Newton initial guess and tolerance must be finite"};
    }
    if (!function || !derivative || options.residual_tolerance <= 0.0 || options.max_iterations == 0) {
        return Error{ErrorCode::invalid_argument, "Invalid Newton function, derivative, or options"};
    }

    double x = initial;
    double value = function(x);
    if (!std::isfinite(value)) {
        return Error{ErrorCode::non_finite_result, "Root function produced a non-finite initial value"};
    }
    if (std::abs(value) <= options.residual_tolerance) {
        return Root{x, std::abs(value), 0};
    }

    for (std::size_t iteration = 0; iteration < options.max_iterations; ++iteration) {
        const double slope = derivative(x);
        if (!std::isfinite(slope)) {
            return Error{ErrorCode::non_finite_result, "Newton derivative is non-finite"};
        }
        if (slope == 0.0) {
            return Error{ErrorCode::zero_derivative, "Newton cannot advance with a zero derivative"};
        }

        const double next = x - value / slope;
        if (!std::isfinite(next)) {
            return Error{ErrorCode::non_finite_result, "Newton produced a non-finite iterate"};
        }
        if (next == x) {
            return Error{ErrorCode::non_convergence, "Newton iterate stagnated above the residual tolerance"};
        }
        x = next;
        value = function(x);
        if (!std::isfinite(value)) {
            return Error{ErrorCode::non_finite_result, "Root function produced a non-finite value"};
        }
        if (std::abs(value) <= options.residual_tolerance) {
            return Root{x, std::abs(value), iteration + 1};
        }
    }
    return Error{ErrorCode::non_convergence, "Newton reached its iteration limit"};
}

} // namespace tesract::mathematics
