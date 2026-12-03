#include "measurement_plot.hpp"

#include <imgui.h>

#include <algorithm>
#include <cmath>

namespace tesract::gui {
namespace {

double recorded_value(const resources::Measurement& row, Quantity quantity, double previous_time)
{
    switch (quantity) {
    case Quantity::kinetic: return row.kinetic_energy;
    case Quantity::gravitational: return row.gravitational_energy;
    case Quantity::elastic: return row.elastic_energy;
    case Quantity::momentum_x: return row.momentum_x;
    case Quantity::momentum_y: return row.momentum_y;
    case Quantity::timestep: return row.time - previous_time;
    }
    return 0.0;
}

} // namespace

PlotSeries measurement_series(std::span<const resources::Measurement> history, Quantity quantity)
{
    constexpr std::size_t max_samples = 600;
    if (history.empty()) {
        return {};
    }

    const auto first = history.size() - std::min(history.size(), max_samples);
    std::vector<double> values;
    values.reserve(history.size() - first);
    double previous_time = first == 0 ? 0.0 : history[first - 1].time;
    for (const auto& row : history.subspan(first)) {
        values.push_back(recorded_value(row, quantity, previous_time));
        previous_time = row.time;
    }

    const auto [minimum, maximum] = std::ranges::minmax(values);
    PlotSeries series{{}, history[first].time, history.back().time, minimum, maximum};
    series.ordinates.reserve(values.size());
    const double width = maximum - minimum;
    for (const double value : values) {
        double ordinate = 0.5;
        if (width > 0.0) {
            ordinate = std::isfinite(width)
                ? (value - minimum) / width : (value * 0.5 - minimum * 0.5) / (maximum * 0.5 - minimum * 0.5);
        }
        series.ordinates.push_back(static_cast<float>(ordinate));
    }
    return series;
}

void draw_measurements(std::span<const resources::Measurement> history, int& selection)
{
    if (!ImGui::CollapsingHeader("Measurements")) {
        return;
    }
    if (history.empty()) {
        ImGui::TextUnformatted("Run or step to record measurements.");
        return;
    }
    const char* labels[]{"Kinetic energy (J)", "Gravitational energy (J)", "Elastic energy (J)",
        "Momentum x (kg m/s)", "Momentum y (kg m/s)", "Numerical timestep (s)"};
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::Combo("##measurement", &selection, labels, IM_ARRAYSIZE(labels));
    const auto series = measurement_series(history, static_cast<Quantity>(selection));
    ImGui::Text("Range: %.6g to %.6g", series.minimum, series.maximum);
    if (series.ordinates.size() >= 2) {
        ImGui::PlotLines("##history", series.ordinates.data(), static_cast<int>(series.ordinates.size()),
            0, nullptr, 0.0f, 1.0f, {-1.0f, 130.0f});
    }
    ImGui::Text("Time: %.4g to %.4g s", series.first_time, series.last_time);
}

} // namespace tesract::gui
