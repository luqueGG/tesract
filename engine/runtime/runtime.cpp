#include <tesract/runtime/runtime.hpp>

#include <tesract/core/logger.hpp>

#include <cmath>
#include <iostream>
#include <utility>

namespace tesract::runtime {
namespace {

using core::Error;
using core::ErrorCode;

bool failed(const core::Status& status)
{
    return std::holds_alternative<Error>(status);
}

core::Status report(core::Status status)
{
    if (const auto* error = std::get_if<Error>(&status)) {
        core::Logger(std::clog).log(core::LogLevel::error, error->message);
    }
    return status;
}

bool matching_body(const SceneObject& object)
{
    return object.body ? object.node.body == object.body->id : !object.node.body;
}

} // namespace

core::Status SimulationRuntime::apply(State& state, const AddObject& change)
{
    const auto& object = change.object;
    if (!matching_body(object)) {
        return Error{ErrorCode::invalid_argument, "Scene and physics identifiers must match"};
    }
    auto status = state.scene.add_node(object.node);
    if (!failed(status) && object.body) {
        return state.physics.add_body(*object.body);
    }
    return status;
}

core::Status SimulationRuntime::apply(State& state, const UpdateObject& change)
{
    const auto& object = change.object;
    const auto* existing = state.scene.find(object.node.id);
    if (!existing || existing->body != object.node.body || (object.body && !matching_body(object))) {
        return Error{ErrorCode::invalid_argument, "Update requires an existing node and its original body association"};
    }
    auto status = state.scene.update_node(object.node);
    if (!failed(status) && object.body) {
        return state.physics.update_body(*object.body);
    }
    return status;
}

core::Status SimulationRuntime::apply(State& state, const RemoveObject& change)
{
    const auto* node = state.scene.find(change.id);
    const auto body = node ? node->body : std::nullopt;
    auto status = state.scene.remove_node(change.id);
    if (!failed(status) && body) {
        return state.physics.remove_body(*body);
    }
    return status;
}

core::Status SimulationRuntime::initialize(const Config& config)
{
    if (!on_owner()) {
        return Error{ErrorCode::invalid_argument, "Initialize from the simulation owner thread"};
    }
    const auto stepper = mathematics::select_stepper(config.method);
    if (!std::isfinite(config.timestep) || config.timestep <= 0.0 || !stepper) {
        return report(Error{ErrorCode::invalid_argument, "Invalid fixed timestep or ODE method"});
    }

    State staged;
    for (const auto& object : config.objects) {
        auto status = apply(staged, AddObject{object});
        if (failed(status)) {
            return report(std::move(status));
        }
    }
    auto forces = staged.physics.set_forces(config.forces);
    if (failed(forces)) {
        return report(std::move(forces));
    }

    state_ = std::move(staged);
    stepper_ = stepper;
    timestep_ = config.timestep;
    time_ = 0.0;
    pending_.clear();
    return std::monostate{};
}

core::Status SimulationRuntime::shutdown()
{
    if (!on_owner()) {
        return Error{ErrorCode::invalid_argument, "Shut down from the simulation owner thread"};
    }
    pending_.clear();
    state_.reset();
    stepper_ = nullptr;
    timestep_ = 0.0;
    time_ = 0.0;
    return std::monostate{};
}

core::Status SimulationRuntime::queue_change(SceneChange change)
{
    if (!on_owner() || !state_) {
        return Error{ErrorCode::invalid_argument, "Queue changes on the initialized simulation owner thread"};
    }
    pending_.push_back(std::move(change));
    return std::monostate{};
}

core::Status SimulationRuntime::apply_pending(State& state)
{
    // A rejected batch is consumed so the client can correct and submit new edits.
    const auto changes = std::exchange(pending_, {});
    for (const auto& change : changes) {
        auto status = std::visit([&](const auto& edit) { return apply(state, edit); }, change);
        if (failed(status)) {
            return status;
        }
    }
    return std::monostate{};
}

core::Status SimulationRuntime::advance_step()
{
    if (!on_owner() || !state_) {
        return Error{ErrorCode::invalid_argument, "Advance on the initialized simulation owner thread"};
    }
    auto staged = *state_;
    auto status = apply_pending(staged);
    if (failed(status)) {
        return report(std::move(status));
    }
    status = staged.physics.integrate(stepper_, time_, timestep_);
    if (failed(status)) {
        return report(std::move(status));
    }
    status = staged.physics.resolve_collisions();
    if (failed(status)) {
        return report(std::move(status));
    }
    state_ = std::move(staged);
    time_ += timestep_;
    return std::monostate{};
}

} // namespace tesract::runtime
