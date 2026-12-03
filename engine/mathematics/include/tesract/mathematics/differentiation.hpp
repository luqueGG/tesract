#pragma once

#include <tesract/core/error.hpp>
#include <tesract/mathematics/scalar_function.hpp>

namespace tesract::mathematics {

// The positive step must produce distinct, finite sample coordinates.
[[nodiscard]] core::Result<double> forward_difference(const ScalarFunction& function, double x, double step);
[[nodiscard]] core::Result<double> central_difference(const ScalarFunction& function, double x, double step);

} // namespace tesract::mathematics
