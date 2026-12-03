#include <tesract/resources/measurements.hpp>
#include <tesract/resources/document.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>

namespace tesract::resources {

void MeasurementRecorder::record(Measurement measurement)
{
    measurements_.push_back(measurement);
}

core::Status export_measurements_csv(const std::filesystem::path& path,
    std::span<const Measurement> measurements)
{
    std::ostringstream csv;
    csv.imbue(std::locale::classic());
    csv << std::setprecision(std::numeric_limits<double>::max_digits10)
        << "time_s,momentum_x_kg_m_s,momentum_y_kg_m_s,kinetic_energy_j,gravitational_energy_j,elastic_energy_j\n";
    for (const auto& row : measurements) {
        const std::array values{row.time, row.momentum_x, row.momentum_y, row.kinetic_energy,
            row.gravitational_energy, row.elastic_energy};
        if (!std::ranges::all_of(values, [](double value) { return std::isfinite(value); })) {
            return core::Error{core::ErrorCode::non_finite_input, "CSV measurements must be finite"};
        }
        csv << values.front();
        for (std::size_t i = 1; i < values.size(); ++i) {
            csv << ',' << values[i];
        }
        csv << '\n';
    }
    return save_document(path, csv.str());
}

} // namespace tesract::resources
