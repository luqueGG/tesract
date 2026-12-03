#include <tesract/mathematics/ode.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

namespace tesract::mathematics {
namespace {

using core::Error;
using core::ErrorCode;

bool finite(std::span<const double> values)
{
    return std::ranges::all_of(values, [](double value) { return std::isfinite(value); });
}

std::optional<Error> validate(double time, std::span<const double> state, double dt)
{
    if (!std::isfinite(time) || !std::isfinite(dt) || !finite(state)) {
        return Error{ErrorCode::non_finite_input, "ODE time, timestep and state must be finite"};
    }
    if (state.empty() || dt <= 0 || !std::isfinite(time + dt) || time + dt <= time) {
        return Error{ErrorCode::invalid_argument, "ODE requires a nonempty state and a positive advancing timestep"};
    }
    return std::nullopt;
}

core::Result<OdeState> evaluate(const OdeSystem& system, double time, std::span<const double> state)
{
    if (!finite(state)) {
        return Error{ErrorCode::non_finite_result, "ODE produced a non-finite intermediate state"};
    }
    OdeState rate = system.derivative(time, state);
    if (rate.size() != state.size()) {
        return Error{ErrorCode::invalid_argument, "ODE derivative size differs from state size"};
    }
    if (!finite(rate)) {
        return Error{ErrorCode::non_finite_result, "ODE derivative must be finite"};
    }
    return rate;
}

OdeState advance(std::span<const double> state, const OdeState& rate, double dt)
{
    OdeState next(state.size());
    for (std::size_t i = 0; i < state.size(); ++i) {
        next[i] = std::fma(dt, rate[i], state[i]);
    }
    return next;
}

} // namespace

core::Result<OdeState> explicit_euler(
    const OdeSystem& system, double time, std::span<const double> state, double dt)
{
    if (auto error = validate(time, state, dt)) {
        return *error;
    }
    if (!system.derivative) {
        return Error{ErrorCode::invalid_argument, "ODE derivative is required"};
    }
    auto rate = evaluate(system, time, state);
    if (const auto* error = std::get_if<Error>(&rate)) {
        return *error;
    }
    auto next = advance(state, std::get<OdeState>(rate), dt);
    if (!finite(next)) {
        return Error{ErrorCode::non_finite_result, "Euler produced a non-finite state"};
    }
    return next;
}

core::Result<OdeState> rk4(
    const OdeSystem& system, double time, std::span<const double> state, double dt)
{
    if (auto error = validate(time, state, dt)) {
        return *error;
    }
    if (!system.derivative) {
        return Error{ErrorCode::invalid_argument, "ODE derivative is required"};
    }

    OdeState trial(state.begin(), state.end());
    OdeState average(state.size(), 0.0);
    const double offsets[]{0.0, 0.5, 0.5, 1.0};
    const double weights[]{1.0 / 6.0, 1.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0};
    for (std::size_t stage = 0; stage < 4; ++stage) {
        auto evaluated = evaluate(system, time + dt * offsets[stage], trial);
        if (const auto* error = std::get_if<Error>(&evaluated)) {
            return *error;
        }
        const auto& rate = std::get<OdeState>(evaluated);
        for (std::size_t i = 0; i < rate.size(); ++i) {
            average[i] = std::fma(weights[stage], rate[i], average[i]);
        }
        if (stage < 3) {
            trial = advance(state, rate, dt * offsets[stage + 1]);
        }
    }
    auto next = advance(state, average, dt);
    if (!finite(next)) {
        return Error{ErrorCode::non_finite_result, "RK4 produced a non-finite state"};
    }
    return next;
}

} // namespace tesract::mathematics
