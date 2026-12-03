#pragma once

#include <tesract/resources/measurements.hpp>

#include <vector>

namespace tesract::gui {

enum class Quantity { kinetic, gravitational, elastic, momentum_x, momentum_y, timestep };

struct PlotSeries {
    std::vector<float> ordinates;
    double first_time = 0.0;
    double last_time = 0.0;
    double minimum = 0.0;
    double maximum = 0.0;
};

[[nodiscard]] PlotSeries measurement_series(std::span<const resources::Measurement> history, Quantity quantity);
void draw_measurements(std::span<const resources::Measurement> history, int& selection);

} // namespace tesract::gui
