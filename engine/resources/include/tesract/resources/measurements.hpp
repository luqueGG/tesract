#pragma once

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

class MeasurementRecorder {
public:
    void record(Measurement measurement);
    void clear() noexcept { measurements_.clear(); }
    [[nodiscard]] std::span<const Measurement> history() const noexcept { return measurements_; }

private:
    std::vector<Measurement> measurements_;
};

} // namespace tesract::resources
