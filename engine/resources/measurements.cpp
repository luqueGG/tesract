#include <tesract/resources/measurements.hpp>

namespace tesract::resources {

void MeasurementRecorder::record(Measurement measurement)
{
    measurements_.push_back(measurement);
}

} // namespace tesract::resources
