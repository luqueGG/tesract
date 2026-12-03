#pragma once

#include <tesract/core/error.hpp>
#include <tesract/mathematics/scalar_function.hpp>

#include <cstddef>

namespace tesract::mathematics {

// The subinterval count must be positive and must be even for Simpson.
// Reversing the bounds reverses the sign of the integral.
// Exceptions from the supplied function propagate to the caller.
[[nodiscard]] core::Result<double> composite_trapezoidal(
    const ScalarFunction& function, double lower, double upper, std::size_t subintervals);

[[nodiscard]] core::Result<double> composite_simpson(
    const ScalarFunction& function, double lower, double upper, std::size_t subintervals);

} // namespace tesract::mathematics
