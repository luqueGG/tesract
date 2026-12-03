#include "../check.hpp"

#include <tesract/mathematics/ode.hpp>

#include <cmath>
#include <limits>

int main()
{
    using namespace tesract::mathematics;
    using tesract::core::Error;
    using tesract::core::ErrorCode;

    const OdeSystem exponential{[](double, std::span<const double> y) { return OdeState{y[0]}; }};
    const OdeState initial{1.0};
    OdeStepper euler = explicit_euler;
    auto result = euler(exponential, 0.0, initial, 0.1);
    check(std::get<OdeState>(result)[0] == 1.1, "Explicit Euler uses the initial derivative");
    OdeState state = initial;
    for (int i = 0; i < 10; ++i) {
        state = std::get<OdeState>(rk4(exponential, i * 0.1, state, 0.1));
    }
    check(std::abs(state[0] - std::exp(1.0)) < 3e-6, "RK4 approximates the analytical exponential");

    const OdeSystem timed{[](double t, std::span<const double>) { return OdeState{t}; }};
    result = rk4(timed, 2.0, OdeState{0.0}, 0.5);
    check(std::abs(std::get<OdeState>(result)[0] - 1.125) < 1e-14, "RK4 passes the stage times");

    const auto invalid = rk4(exponential, 0.0, initial, 0.0);
    check(std::get<Error>(invalid).code == ErrorCode::invalid_argument, "Zero timestep is rejected");
    const OdeSystem malformed{[](double, std::span<const double>) { return OdeState{}; }};
    check(std::holds_alternative<Error>(rk4(malformed, 0.0, initial, 0.1)), "Derivative dimensions are checked");
    const OdeSystem non_finite{[](double, std::span<const double>) {
        return OdeState{std::numeric_limits<double>::infinity()};
    }};
    check(std::get<Error>(explicit_euler(non_finite, 0.0, initial, 0.1)).code
            == ErrorCode::non_finite_result, "Non-finite derivatives are reported");

    const OdeSystem mechanical{
        [](double, std::span<const double> y) { return OdeState{y[1], -2.0}; },
        [](double, std::span<const double>, std::span<const double>) { return OdeState{-2.0}; }
    };
    const OdeState motion{3.0, 4.0};
    const auto semi = select_stepper(OdeMethod::semi_implicit_euler);
    result = semi(mechanical, 0.0, motion, 0.5);
    check(std::get<OdeState>(result) == OdeState{4.5, 3.0},
        "Semi-implicit Euler drifts with the updated velocity");
    check(std::holds_alternative<Error>(semi(exponential, 0.0, motion, 0.5)),
        "Semi-implicit Euler rejects an ODE without mechanical acceleration");
    check(select_stepper(OdeMethod::rk4) == rk4 && select_stepper(OdeMethod::explicit_euler) == explicit_euler,
        "QA-06 steppers share the same selection interface");
}
