#include <tesract/mathematics/quadrature.hpp>

#include <cmath>

namespace tesract::mathematics {

namespace {

enum class Rule { trapezoidal, simpson };

core::Result<double> integrate(const ScalarFunction& function, double lower, double upper,
    std::size_t subintervals, Rule rule)
{
    using core::Error;
    using core::ErrorCode;

    const bool simpson = rule == Rule::simpson;
    if (!function || subintervals == 0 || (simpson && subintervals % 2 != 0)) {
        return Error{ErrorCode::invalid_argument, "Invalid integrand or subinterval count"};
    }
    if (!std::isfinite(lower) || !std::isfinite(upper)) {
        return Error{ErrorCode::non_finite_input, "Quadrature bounds must be finite"};
    }
    if (lower == upper) {
        return 0.0;
    }

    const double count = static_cast<double>(subintervals);
    const double width = upper - lower;
    const double step = std::isfinite(width) ? width / count : upper / count - lower / count;
    if (!std::isfinite(step) || step == 0.0) {
        return Error{ErrorCode::invalid_argument, "Quadrature step is outside the representable range"};
    }

    const double first = function(lower);
    const double last = function(upper);
    if (!std::isfinite(first) || !std::isfinite(last)) {
        return Error{ErrorCode::non_finite_result, "Integrand produced a non-finite endpoint sample"};
    }

    const double endpoint_weight = simpson ? 1.0 / 3.0 : 0.5;
    double integral = (endpoint_weight * first) * step + (endpoint_weight * last) * step;
    for (std::size_t i = 1; i < subintervals; ++i) {
        const double x = std::lerp(lower, upper, static_cast<double>(i) / count);
        const double sample = function(x);
        if (!std::isfinite(sample)) {
            return Error{ErrorCode::non_finite_result, "Integrand produced a non-finite interior sample"};
        }
        const double weight = simpson ? (i % 2 == 0 ? 2.0 / 3.0 : 4.0 / 3.0) : 1.0;
        integral += (sample * step) * weight;
    }

    if (!std::isfinite(integral)) {
        return Error{ErrorCode::non_finite_result, "Quadrature produced a non-finite integral"};
    }
    return integral;
}

} // namespace

core::Result<double> composite_trapezoidal(const ScalarFunction& function, double lower, double upper,
    std::size_t subintervals)
{
    return integrate(function, lower, upper, subintervals, Rule::trapezoidal);
}

core::Result<double> composite_simpson(const ScalarFunction& function, double lower, double upper,
    std::size_t subintervals)
{
    return integrate(function, lower, upper, subintervals, Rule::simpson);
}

} // namespace tesract::mathematics
