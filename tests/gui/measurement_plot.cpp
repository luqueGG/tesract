#include "../check.hpp"

#include "measurement_plot.hpp"

#include <array>
#include <limits>

int main()
{
    using namespace tesract::gui;
    using tesract::resources::Measurement;
    const std::array rows{Measurement{0.125, -2, 0, 2, 0, 0}, Measurement{0.25, 0, 0, 0, 2, 0},
        Measurement{0.5, 2, 0, 2, 0, 0}};
    const auto momentum = measurement_series(rows, Quantity::momentum_x);
    check(momentum.first_time == 0.125 && momentum.last_time == 0.5
            && momentum.minimum == -2 && momentum.maximum == 2
            && momentum.ordinates == std::vector<float>{0, 0.5f, 1},
        "The plot preserves timestamp range and normalizes signed physical values in sequence");
    const auto steps = measurement_series(rows, Quantity::timestep);
    check(steps.minimum == 0.125 && steps.maximum == 0.25
            && steps.ordinates == std::vector<float>{0, 0, 1}, "Plot numerical step sizes from recorded timestamps");
    const auto zero = measurement_series(rows, Quantity::elastic);
    check(zero.ordinates == std::vector<float>{0.5f, 0.5f, 0.5f}, "A constant range renders horizontally");
    check(measurement_series({}, Quantity::elastic).ordinates.empty(), "An empty history yields no plot");

    auto extremes = rows;
    extremes.front().momentum_x = -std::numeric_limits<double>::max();
    extremes.back().momentum_x = std::numeric_limits<double>::max();
    check(measurement_series(extremes, Quantity::momentum_x).ordinates == std::vector<float>{0, 0.5f, 1},
        "A finite range wider than double remains plottable");

    std::vector<Measurement> longer(601, rows[0]);
    for (std::size_t i = 0; i < longer.size(); ++i) {
        longer[i].time = 0.125 * static_cast<double>(i + 1);
    }
    const auto latest = measurement_series(longer, Quantity::timestep);
    check(latest.ordinates.size() == 600 && latest.first_time == 0.25 && latest.minimum == 0.125
            && latest.maximum == 0.125, "The rolling window retains the preceding sample for timestep calculation");
}
