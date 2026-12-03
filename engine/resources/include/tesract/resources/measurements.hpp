#pragma once

#include <tesract/core/error.hpp>

#include <filesystem>
#include <span>
#include <vector>

namespace tesract::resources {

struct Measurement {
    double time;
    double momentum_x;
    double momentum_y;
    double kinetic_energy;
    double gravitational_energy;
    double elastic_energy;

    bool operator==(const Measurement&) const noexcept = default;
};

[[nodiscard]] core::Status export_measurements_csv(const std::filesystem::path& path,
    std::span<const Measurement> measurements);

class MeasurementRecorder {
public:
    void record(Measurement measurement);
    void clear() noexcept { measurements_.clear(); }
    [[nodiscard]] std::span<const Measurement> history() const noexcept { return measurements_; }

private:
    std::vector<Measurement> measurements_;
};

} // namespace tesract::resources
