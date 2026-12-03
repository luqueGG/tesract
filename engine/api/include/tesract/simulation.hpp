#pragma once

#include <tesract/runtime/config.hpp>
#include <tesract/runtime/snapshot.hpp>

namespace tesract {

using SimulationConfig = runtime::Config;
using runtime::Playback;
using runtime::SceneChange;
using runtime::SnapshotPtr;

// Drive each Simulation from the thread that constructed it.
class Simulation {
public:
    Simulation();
    ~Simulation();

    Simulation(const Simulation&) = delete;
    Simulation& operator=(const Simulation&) = delete;

    [[nodiscard]] core::Status configure(const SimulationConfig& config);
    [[nodiscard]] core::Status queue_change(SceneChange change);
    [[nodiscard]] core::Status start();
    [[nodiscard]] core::Status pause();
    [[nodiscard]] core::Status resume();
    [[nodiscard]] core::Status reset();
    [[nodiscard]] core::Status step();
    [[nodiscard]] core::Status single_step();
    [[nodiscard]] Playback playback() const noexcept;
    [[nodiscard]] SnapshotPtr snapshot() const noexcept;

    // The view is valid until the next simulation mutation.
    [[nodiscard]] std::span<const resources::Measurement> measurements() const noexcept;

private:
    class Implementation;
    std::unique_ptr<Implementation> impl_;
};

} // namespace tesract
