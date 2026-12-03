#pragma once

namespace tesract::core {

template <typename Payload>
struct Event {
    double simulation_time;
    Payload payload;
};

} // namespace tesract::core
