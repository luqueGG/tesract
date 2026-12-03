#include <tesract/mathematics/differentiation.hpp>

#include <cmath>

namespace tesract::mathematics {
namespace {

core::Result<double> difference(const ScalarFunction& function, double x, double step, bool central)
{
    using core::Error;
    using core::ErrorCode;

    if (!std::isfinite(x) || !std::isfinite(step)) {
        return Error{ErrorCode::non_finite_input, "Differentiation coordinate and step must be finite"};
    }
    if (!function || step <= 0.0) {
        return Error{ErrorCode::invalid_argument, "Differentiation requires a function and positive step"};
    }
    const double left = central ? x - step : x;
    const double right = x + step;
    if (!std::isfinite(left) || !std::isfinite(right) || right <= x || (central && left >= x)) {
        return Error{ErrorCode::invalid_argument, "Differentiation step does not give distinct finite samples"};
    }
    const double first = function(left);
    const double last = function(right);
    if (!std::isfinite(first) || !std::isfinite(last)) {
        return Error{ErrorCode::non_finite_result, "Differentiation function returned a non-finite sample"};
    }
    const double span = right - left;
    const double change = last - first;
    const double result = std::isfinite(span) && std::isfinite(change)
        ? change / span : (last * 0.5 - first * 0.5) / (right * 0.5 - left * 0.5);
    if (!std::isfinite(result)) {
        return Error{ErrorCode::non_finite_result, "Finite difference overflowed"};
    }
    return result;
}

} // namespace

core::Result<double> forward_difference(const ScalarFunction& function, double x, double step)
{
    return difference(function, x, step, false);
}

core::Result<double> central_difference(const ScalarFunction& function, double x, double step)
{
    return difference(function, x, step, true);
}

} // namespace tesract::mathematics
