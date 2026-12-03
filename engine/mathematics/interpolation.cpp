#include <tesract/mathematics/interpolation.hpp>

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

std::optional<Error> validate_knots(std::span<const Knot> knots)
{
    if (knots.empty()) {
        return Error{ErrorCode::invalid_argument, "Interpolation requires knots"};
    }
    for (std::size_t i = 0; i < knots.size(); ++i) {
        if (!std::isfinite(knots[i].x) || !std::isfinite(knots[i].y)) {
            return Error{ErrorCode::non_finite_input, "Interpolation knots must be finite"};
        }
        if (i != 0 && knots[i].x <= knots[i - 1].x) {
            return Error{ErrorCode::invalid_argument, "Interpolation knots must have strictly increasing x"};
        }
    }
    return std::nullopt;
}

} // namespace

core::Result<double> interpolate_polynomial(std::span<const Knot> knots, double x)
{
    if (auto error = validate_knots(knots)) {
        return *error;
    }
    if (!std::isfinite(x)) {
        return Error{ErrorCode::non_finite_input, "Interpolation argument must be finite"};
    }

    double value = 0.0;
    for (std::size_t i = 0; i < knots.size(); ++i) {
        double term = knots[i].y;
        for (std::size_t j = 0; j < knots.size(); ++j) {
            if (i != j) {
                term *= (x - knots[j].x) / (knots[i].x - knots[j].x);
            }
        }
        value += term;
    }
    if (!std::isfinite(value)) {
        return Error{ErrorCode::non_finite_result, "Polynomial interpolation overflowed"};
    }
    return value;
}

core::Result<std::vector<double>> solve_tridiagonal(
    std::span<const double> lower, std::span<const double> diagonal,
    std::span<const double> upper, std::span<const double> values)
{
    const auto size = diagonal.size();
    if (size == 0 || values.size() != size || lower.size() != size - 1 || upper.size() != size - 1) {
        return Error{ErrorCode::invalid_argument, "Incompatible tridiagonal system dimensions"};
    }
    if (!finite(lower) || !finite(diagonal) || !finite(upper) || !finite(values)) {
        return Error{ErrorCode::non_finite_input, "Tridiagonal data must be finite"};
    }

    std::vector<double> pivots(diagonal.begin(), diagonal.end());
    std::vector<double> solution(values.begin(), values.end());
    for (std::size_t i = 0; i < size; ++i) {
        if (pivots[i] == 0.0) {
            return Error{ErrorCode::non_convergence, "Tridiagonal elimination encountered a zero pivot"};
        }
        if (!std::isfinite(pivots[i]) || !std::isfinite(solution[i])) {
            return Error{ErrorCode::non_finite_result, "Tridiagonal elimination overflowed"};
        }
        if (i + 1 < size) {
            const double multiplier = lower[i] / pivots[i];
            pivots[i + 1] = std::fma(-multiplier, upper[i], pivots[i + 1]);
            solution[i + 1] = std::fma(-multiplier, solution[i], solution[i + 1]);
        }
    }
    solution.back() /= pivots.back();
    for (std::size_t i = size - 1; i > 0; --i) {
        solution[i - 1] = std::fma(-upper[i - 1], solution[i], solution[i - 1]) / pivots[i - 1];
    }
    if (!finite(solution)) {
        return Error{ErrorCode::non_finite_result, "Tridiagonal solution must be finite"};
    }
    return solution;
}

} // namespace tesract::mathematics
