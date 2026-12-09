#include "../check.hpp"

#include <tesract/mathematics/roots.hpp>

#include <cmath>
#include <limits>

namespace {

using tesract::core::Error;
using tesract::core::ErrorCode;
using tesract::core::Result;
using tesract::mathematics::Root;

void check_error(const Result<Root>& result, ErrorCode code, std::string_view message,
    std::source_location location = std::source_location::current())
{
    const auto* error = std::get_if<Error>(&result);
    check(error != nullptr && error->code == code && !error->message.empty(), message, location);
}

} // namespace

int main()
{
    using namespace tesract::mathematics;

    const auto quadratic = [](double x) { return x * x - 2.0; };
    const auto derivative = [](double x) { return 2.0 * x; };
    const auto identity = [](double x) { return x; };
    const double expected = std::sqrt(2.0);
    const double infinity = std::numeric_limits<double>::infinity();

    const auto bisected = bisection(quadratic, 1.0, 2.0, {1e-6, 100});
    const auto* root = std::get_if<Root>(&bisected);
    check(root != nullptr && std::abs(root->value - expected) <= 1e-6 && root->iterations <= 100,
        "QA-02 bisection converges to the root of x squared minus 2");

    const auto endpoint = bisection(identity, -1.0, 0.0);
    root = std::get_if<Root>(&endpoint);
    check(root != nullptr && root->value == 0.0 && root->iterations == 0,
        "Bisection accepts an exact endpoint root");

    const double largest = std::numeric_limits<double>::max();
    const auto wide = bisection(identity, -largest, largest);
    root = std::get_if<Root>(&wide);
    check(root != nullptr && root->value == 0.0, "Bisection computes an overflow-safe midpoint");

    check_error(bisection(quadratic, 2.0, 3.0), ErrorCode::not_bracketed,
        "QA-05 bisection rejects a non-bracketing interval");
    check_error(bisection(quadratic, 2.0, 1.0), ErrorCode::invalid_argument,
        "Bisection rejects reversed bounds");
    check_error(bisection(quadratic, 1.0, infinity), ErrorCode::non_finite_input,
        "Bisection rejects non-finite bounds");
    check_error(bisection([infinity](double x) { return x == 0.0 ? infinity : x; }, -1.0, 1.0),
        ErrorCode::non_finite_result, "Bisection reports a non-finite midpoint evaluation");
    check_error(bisection(quadratic, 1.0, 2.0, {1e-12, 1}), ErrorCode::non_convergence,
        "Bisection reports iteration-limit exhaustion");

    const auto interpolated = illinois([](double x) { return std::pow(x, 10) - 1; }, 0.0, 2.0, {1e-12, 100});
    root = std::get_if<Root>(&interpolated);
    check(root && std::abs(root->value - 1.0) <= 1e-12,
        "Illinois converges even when ordinary false position keeps an endpoint");
    check_error(illinois(quadratic, 2.0, 3.0), ErrorCode::not_bracketed,
        "Illinois rejects a non-bracketing interval");
    check_error(illinois(quadratic, 1.0, 2.0, {1e-12, 1}), ErrorCode::non_convergence,
        "Illinois reports iteration-limit exhaustion");

    const auto newton = newton_raphson(quadratic, derivative, 1.0, {1e-12, 100});
    root = std::get_if<Root>(&newton);
    check(root != nullptr && std::abs(root->value - expected) <= 1e-12
            && root->residual <= 1e-12 && root->iterations > 0,
        "Newton–Raphson meets the configured residual tolerance");

    const auto initial = newton_raphson(identity, derivative, 0.0);
    root = std::get_if<Root>(&initial);
    check(root != nullptr && root->iterations == 0, "Newton accepts an exact initial root");

    check_error(newton_raphson(quadratic, derivative, 0.0), ErrorCode::zero_derivative,
        "Newton reports a zero derivative before dividing");
    check_error(newton_raphson(quadratic, derivative, 1.0, {0.0, 100}), ErrorCode::invalid_argument,
        "Newton requires a positive tolerance");
    check_error(newton_raphson(quadratic, [infinity](double) { return infinity; }, 1.0),
        ErrorCode::non_finite_result, "Newton rejects a non-finite derivative");
    check_error(newton_raphson(quadratic, derivative, 1.0, {1e-12, 1}), ErrorCode::non_convergence,
        "Newton reports iteration-limit exhaustion");
}
