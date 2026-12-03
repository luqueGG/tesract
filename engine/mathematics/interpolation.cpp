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

core::Result<NaturalCubicSpline> NaturalCubicSpline::fit(std::span<const Knot> knots)
{
    if (auto error = validate_knots(knots)) {
        return *error;
    }
    if (knots.size() < 2) {
        return Error{ErrorCode::invalid_argument, "Spline fitting requires at least two knots"};
    }

    std::vector<double> widths;
    std::vector<double> slopes;
    NaturalCubicSpline spline;
    for (const auto& knot : knots) {
        spline.knots_.push_back(knot.x);
    }
    for (std::size_t i = 1; i < knots.size(); ++i) {
        const double width = knots[i].x - knots[i - 1].x;
        const double slope = (knots[i].y - knots[i - 1].y) / width;
        if (!std::isfinite(width) || !std::isfinite(slope)) {
            return Error{ErrorCode::non_finite_result, "Spline interval width or slope overflowed"};
        }
        widths.push_back(width);
        slopes.push_back(slope);
    }

    std::vector<double> second(knots.size(), 0.0);
    const auto interior = knots.size() - 2;
    if (interior != 0) {
        std::vector<double> diagonal(interior);
        std::vector<double> rhs(interior);
        for (std::size_t i = 0; i < interior; ++i) {
            diagonal[i] = 2.0 * (widths[i] + widths[i + 1]);
            rhs[i] = 6.0 * (slopes[i + 1] - slopes[i]);
        }
        const auto off_diagonal = std::span<const double>{widths}.subspan(1, interior - 1);
        auto solved = solve_tridiagonal(off_diagonal, diagonal, off_diagonal, rhs);
        if (const auto* error = std::get_if<Error>(&solved)) {
            return *error;
        }
        std::ranges::copy(std::get<std::vector<double>>(solved), second.begin() + 1);
    }

    for (std::size_t i = 0; i < widths.size(); ++i) {
        const double b = slopes[i] - widths[i] * (second[i] / 3.0 + second[i + 1] / 6.0);
        const double c = second[i] / 2.0;
        const double d = ((second[i + 1] - second[i]) / 6.0) / widths[i];
        if (!std::isfinite(b) || !std::isfinite(d)) {
            return Error{ErrorCode::non_finite_result, "Spline coefficients overflowed"};
        }
        spline.segments_.push_back({knots[i].y, b, c, d});
    }
    return spline;
}

core::Result<SplineSample> NaturalCubicSpline::sample(double x) const
{
    if (!std::isfinite(x)) {
        return Error{ErrorCode::non_finite_input, "Spline argument must be finite"};
    }
    if (segments_.empty() || x < knots_.front() || x > knots_.back()) {
        return Error{ErrorCode::invalid_argument, "Spline argument is outside the knot domain"};
    }
    const auto upper = std::ranges::upper_bound(knots_, x);
    const auto index = upper == knots_.end() ? segments_.size() - 1
        : static_cast<std::size_t>(upper - knots_.begin() - 1);
    const double t = x - knots_[index];
    const auto& [a, b, c, d] = segments_[index];
    const SplineSample result{
        ((d * t + c) * t + b) * t + a,
        (3.0 * (d * t) + 2.0 * c) * t + b,
        6.0 * (d * t) + 2.0 * c,
    };
    if (!std::isfinite(result.value) || !std::isfinite(result.derivative)
        || !std::isfinite(result.second_derivative)) {
        return Error{ErrorCode::non_finite_result, "Spline evaluation overflowed"};
    }
    return result;
}

} // namespace tesract::mathematics
