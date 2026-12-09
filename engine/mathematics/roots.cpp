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

core::Result<Root> illinois(const ScalarFunction& function, double lower, double upper,
    BisectionOptions options)
{
    if (!std::isfinite(lower) || !std::isfinite(upper) || !std::isfinite(options.x_tolerance)) {
        return Error{ErrorCode::non_finite_input, "Illinois bounds and tolerance must be finite"};
    }
    if (!function || !(lower < upper) || options.x_tolerance <= 0.0 || options.max_iterations == 0) {
        return Error{ErrorCode::invalid_argument, "Invalid Illinois function, interval, or options"};
    }

    // Keep the latest iterate in b. Depending on its sign, a is replaced or downweighted.
    double a = lower, b = upper;
    double fa = function(a), fb = function(b);
    if (!std::isfinite(fa) || !std::isfinite(fb)) {
        return Error{ErrorCode::non_finite_result, "Root function produced a non-finite endpoint value"};
    }
    if (fa == 0.0) return Root{a, 0.0, 0};
    if (fb == 0.0) return Root{b, 0.0, 0};
    if (std::signbit(fa) == std::signbit(fb)) {
        return Error{ErrorCode::not_bracketed, "Illinois requires opposite signs at the endpoints"};
    }

    for (std::size_t iteration = 0; iteration < options.max_iterations; ++iteration) {
        const double midpoint = std::midpoint(a, b);
        const double scale = std::max(std::abs(fa), std::abs(fb));
        const double left = std::abs(fa) / scale;
        const double right = std::abs(fb) / scale;
        double next = std::lerp(a, b, left / (left + right));
        const bool within_tolerance =
            std::max(std::abs(midpoint - a), std::abs(midpoint - b)) <= options.x_tolerance;
        if (within_tolerance || next == a || next == b) {
            next = midpoint;
        }
        if (!within_tolerance && (next == a || next == b)) {
            return Error{ErrorCode::non_convergence, "Illinois reached floating-point resolution"};
        }
        const double fnext = function(next);
        if (!std::isfinite(fnext)) {
            return Error{ErrorCode::non_finite_result, "Root function produced a non-finite iterate"};
        }
        if (fnext == 0.0 || within_tolerance) {
            return Root{next, std::abs(fnext), iteration + 1};
        }
        if (std::signbit(fnext) == std::signbit(fb)) {
            fa *= 0.5;
        } else {
            a = b;
            fa = fb;
        }
        b = next;
        fb = fnext;
    }
    return Error{ErrorCode::non_convergence, "Illinois reached its iteration limit"};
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
