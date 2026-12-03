#pragma once

#include <tesract/core/error.hpp>

#include <functional>
#include <span>
#include <vector>

namespace tesract::mathematics {

using OdeState = std::vector<double>;
using OdeDerivative = std::function<OdeState(double, std::span<const double>)>;

using OdeAcceleration = std::function<OdeState(
    double, std::span<const double>, std::span<const double>)>;

struct OdeSystem {
    OdeDerivative derivative;
    // Semi-implicit Euler requires a state arranged as positions followed by velocities.
    OdeAcceleration acceleration{};
};

enum class OdeMethod { explicit_euler, semi_implicit_euler, rk4 };

using OdeStepper = core::Result<OdeState> (*)(
    const OdeSystem&, double, std::span<const double>, double);

core::Result<OdeState> explicit_euler(
    const OdeSystem& system, double time, std::span<const double> state, double dt);
[[nodiscard]] OdeStepper select_stepper(OdeMethod method) noexcept;

core::Result<OdeState> semi_implicit_euler(
    const OdeSystem& system, double time, std::span<const double> state, double dt);
core::Result<OdeState> rk4(
    const OdeSystem& system, double time, std::span<const double> state, double dt);

} // namespace tesract::mathematics
