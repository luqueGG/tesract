#pragma once

#include <tesract/core/error.hpp>

#include <functional>
#include <span>
#include <vector>

namespace tesract::mathematics {

using OdeState = std::vector<double>;
using OdeDerivative = std::function<OdeState(double, std::span<const double>)>;

struct OdeSystem {
    OdeDerivative derivative;
};

using OdeStepper = core::Result<OdeState> (*)(
    const OdeSystem&, double, std::span<const double>, double);

core::Result<OdeState> explicit_euler(
    const OdeSystem& system, double time, std::span<const double> state, double dt);
core::Result<OdeState> rk4(
    const OdeSystem& system, double time, std::span<const double> state, double dt);

} // namespace tesract::mathematics
