#include "../check.hpp"

#include <tesract/mathematics/quadrature.hpp>

#include <cmath>
#include <limits>

int main()
{
    using tesract::core::Error;
    using tesract::core::ErrorCode;
    using namespace tesract::mathematics;

    const auto square = [](double x) { return x * x; };
    const auto simpson = composite_simpson(square, 0.0, 1.0, 100);
    const auto* integral = std::get_if<double>(&simpson);
    check(integral != nullptr && std::abs(*integral - 1.0 / 3.0) <= 1e-9,
        "QA-01 composite Simpson integration of x squared");

    const auto trapezoidal = composite_trapezoidal(square, 0.0, 1.0, 100);
    integral = std::get_if<double>(&trapezoidal);
    check(integral != nullptr && std::abs(*integral - (1.0 / 3.0 + 1.0 / 60000.0)) <= 1e-14,
        "Composite trapezoidal integration matches the expected discretization error");

    const auto reversed = composite_simpson(square, 1.0, 0.0, 100);
    integral = std::get_if<double>(&reversed);
    check(integral != nullptr && std::abs(*integral + 1.0 / 3.0) <= 1e-9,
        "Reversing the integration bounds changes the sign");

    const auto zero_width = composite_trapezoidal(square, 1.0, 1.0, 1);
    integral = std::get_if<double>(&zero_width);
    check(integral != nullptr && *integral == 0.0, "Equal bounds produce a zero integral");

    const auto odd_count = composite_simpson(square, 0.0, 1.0, 3);
    const auto* error = std::get_if<Error>(&odd_count);
    check(error != nullptr && error->code == ErrorCode::invalid_argument,
        "Composite Simpson requires an even subinterval count");

    const auto invalid_bound = composite_trapezoidal(
        square, 0.0, std::numeric_limits<double>::infinity(), 100);
    error = std::get_if<Error>(&invalid_bound);
    check(error != nullptr && error->code == ErrorCode::non_finite_input,
        "Quadrature rejects non-finite bounds");

    const auto invalid_sample = composite_simpson([](double x) {
        return x == 0.5 ? std::numeric_limits<double>::quiet_NaN() : x;
    }, 0.0, 1.0, 2);
    error = std::get_if<Error>(&invalid_sample);
    check(error != nullptr && error->code == ErrorCode::non_finite_result,
        "Quadrature reports a non-finite integrand sample");
}
