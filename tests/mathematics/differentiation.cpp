#include "../check.hpp"

#include <tesract/mathematics/differentiation.hpp>

#include <cmath>
#include <limits>

int main()
{
    using namespace tesract::mathematics;
    using tesract::core::Error;
    using tesract::core::ErrorCode;
    const auto sine = [](double x) { return std::sin(x); };
    const double derivative = std::cos(0.7);
    const auto forward = std::get<double>(forward_difference(sine, 0.7, 1e-4));
    const auto central = std::get<double>(central_difference(sine, 0.7, 1e-4));
    check(std::abs(forward - derivative) < 4e-5, "Forward difference approximates cosine");
    check(std::abs(central - derivative) < 2e-9, "Central difference approximates cosine");
    check(std::get<double>(central_difference([](double x) { return x; }, 0.0, 1e308)) == 1.0,
        "Finite endpoints can yield a finite derivative even when their difference overflows");
    check(std::get<Error>(forward_difference(sine, 1.0, 0.0)).code == ErrorCode::invalid_argument,
        "A nonpositive step is rejected");
    check(std::get<Error>(central_difference(sine, 1e20, 0.1)).code == ErrorCode::invalid_argument,
        "A step smaller than floating-point resolution is rejected");
    const auto infinity = [](double) { return std::numeric_limits<double>::infinity(); };
    check(std::get<Error>(central_difference(infinity, 1.0, 0.01)).code == ErrorCode::non_finite_result,
        "A non-finite sample produces a diagnostic");
}
