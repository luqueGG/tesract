#pragma once

#include <tesract/runtime/config.hpp>

#include <thread>

namespace tesract::runtime {

class SimulationRuntime {
public:
    [[nodiscard]] core::Status initialize(const Config& config);
    [[nodiscard]] core::Status shutdown();
    [[nodiscard]] core::Status queue_change(SceneChange change);
    [[nodiscard]] core::Status advance_step();

    [[nodiscard]] bool initialized() const noexcept { return state_.has_value(); }
    [[nodiscard]] const physics::PhysicsWorld& physics_world() const { return state_.value().physics; }
    [[nodiscard]] const scene::SceneGraph& scene_graph() const { return state_.value().scene; }

private:
    struct State {
        scene::SceneGraph scene;
        physics::PhysicsWorld physics;
    };

    [[nodiscard]] static core::Status apply(State& state, const AddObject& change);
    [[nodiscard]] static core::Status apply(State& state, const UpdateObject& change);
    [[nodiscard]] static core::Status apply(State& state, const RemoveObject& change);
    [[nodiscard]] core::Status apply_pending(State& state);
    [[nodiscard]] bool on_owner() const noexcept { return owner_ == std::this_thread::get_id(); }

    const std::thread::id owner_ = std::this_thread::get_id();
    std::optional<State> state_;
    std::vector<SceneChange> pending_;
};

} // namespace tesract::runtime
