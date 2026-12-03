#include <tesract/simulation.hpp>

#include <tesract/runtime/runtime.hpp>

#include <utility>

namespace tesract {

class Simulation::Implementation {
public:
    runtime::SimulationRuntime runtime;
};

Simulation::Simulation() : impl_(std::make_unique<Implementation>()) {}
Simulation::~Simulation() = default;

core::Status Simulation::configure(const SimulationConfig& config) { return impl_->runtime.initialize(config); }
core::Status Simulation::queue_change(SceneChange change) { return impl_->runtime.queue_change(std::move(change)); }
core::Status Simulation::start() { return impl_->runtime.start(); }
core::Status Simulation::pause() { return impl_->runtime.pause(); }
core::Status Simulation::resume() { return impl_->runtime.resume(); }
core::Status Simulation::reset() { return impl_->runtime.reset(); }
core::Status Simulation::step() { return impl_->runtime.advance_step(); }
core::Status Simulation::single_step() { return impl_->runtime.single_step(); }
Playback Simulation::playback() const noexcept { return impl_->runtime.playback(); }
SnapshotPtr Simulation::snapshot() const noexcept { return impl_->runtime.snapshot(); }

std::span<const resources::Measurement> Simulation::measurements() const noexcept
{
    return impl_->runtime.measurements();
}

} // namespace tesract
