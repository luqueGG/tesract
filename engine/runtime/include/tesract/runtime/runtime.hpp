#pragma once

#include <tesract/runtime/config.hpp>
#include <tesract/runtime/snapshot.hpp>

#include <thread>

namespace tesract::runtime {

class SimulationRuntime {
public:
    [[nodiscard]] core::Status initialize(const Config& config);
    [[nodiscard]] core::Status shutdown();
    [[nodiscard]] core::Status queue_change(SceneChange change);
    [[nodiscard]] core::Status start();
    [[nodiscard]] core::Status pause();
    [[nodiscard]] core::Status resume();
    [[nodiscard]] core::Status reset();
    [[nodiscard]] core::Status advance_step();
    [[nodiscard]] core::Status single_step();
    [[nodiscard]] SnapshotPtr snapshot() const noexcept { return snapshot_; }
    [[nodiscard]] std::span<const resources::Measurement> measurements() const noexcept { return recorder_.history(); }
    [[nodiscard]] Playback playback() const noexcept { return playback_; }

    [[nodiscard]] double time() const noexcept { return time_; }
    [[nodiscard]] bool initialized() const noexcept { return state_.has_value(); }
    [[nodiscard]] const physics::PhysicsWorld& physics_world() const { return state_.value().physics; }
    [[nodiscard]] const scene::SceneGraph& scene_graph() const { return state_.value().scene; }

private:
    struct State {
        scene::SceneGraph scene;
        physics::PhysicsWorld physics;
    };

    [[nodiscard]] static core::Result<SnapshotPtr> capture(const State& state, double time);
    [[nodiscard]] static core::Status apply(State& state, const AddObject& change);
    [[nodiscard]] static core::Status apply(State& state, const UpdateObject& change);
    [[nodiscard]] static core::Status apply(State& state, const RemoveObject& change);
    [[nodiscard]] core::Status apply_pending(State& state);
    [[nodiscard]] core::Status transition(Playback from, Playback to);
    [[nodiscard]] core::Status advance();
    [[nodiscard]] bool reached_duration() const noexcept { return duration_ && time_ >= *duration_; }
    [[nodiscard]] bool on_owner() const noexcept { return owner_ == std::this_thread::get_id(); }

    const std::thread::id owner_ = std::this_thread::get_id();
    std::optional<State> baseline_;
    std::optional<State> state_;
    std::vector<SceneChange> pending_;
    mathematics::OdeStepper stepper_ = nullptr;
    physics::CollisionMode collision_mode_ = physics::CollisionMode::discrete;
    double timestep_ = 0.0;
    double time_ = 0.0;
    std::uint64_t steps_ = 0;
    std::optional<double> duration_;
    Playback playback_ = Playback::ready;
    resources::MeasurementRecorder recorder_;
    SnapshotPtr baseline_snapshot_;
    SnapshotPtr snapshot_;
};

} // namespace tesract::runtime
