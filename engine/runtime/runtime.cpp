#include <tesract/runtime/runtime.hpp>

#include <tesract/core/logger.hpp>

#include <cmath>
#include <iostream>
#include <limits>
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

    if ((config.duration && (!std::isfinite(*config.duration) || *config.duration <= 0.0))
        || !std::isfinite(config.time_scale) || config.time_scale <= 0.0) {
        return report(Error{ErrorCode::invalid_argument, "Duration and time scale must be positive and finite"});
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

    auto collision_mode = staged.physics.validate_collision_mode(config.collision_mode);
    if (failed(collision_mode)) {
        return report(std::move(collision_mode));
    }

    auto captured = capture(staged, 0.0);
    if (const auto* error = std::get_if<Error>(&captured)) {
        return report(*error);
    }
    auto baseline = staged;
    baseline_ = std::move(baseline);
    state_ = std::move(staged);
    baseline_snapshot_ = std::get<SnapshotPtr>(std::move(captured));
    snapshot_ = baseline_snapshot_;
    recorder_.clear();
    playback_ = Playback::ready;
    stepper_ = stepper;
    collision_mode_ = config.collision_mode;
    timestep_ = config.timestep;
    duration_ = config.duration;
    steps_ = 0;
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
    baseline_.reset();
    snapshot_.reset();
    baseline_snapshot_.reset();
    recorder_.clear();
    playback_ = Playback::ready;
    stepper_ = nullptr;
    timestep_ = 0.0;
    duration_.reset();
    steps_ = 0;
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

core::Status SimulationRuntime::transition(Playback from, Playback to)
{
    if (!on_owner() || !state_ || playback_ != from) {
        return Error{ErrorCode::invalid_argument, "Simulation control is unavailable in the current state"};
    }
    if (to == Playback::running && reached_duration()) {
        return Error{ErrorCode::invalid_argument, "Reset before running past the configured duration"};
    }
    playback_ = to;
    return std::monostate{};
}

core::Status SimulationRuntime::start()
{
    return transition(Playback::ready, Playback::running);
}

core::Status SimulationRuntime::pause()
{
    return transition(Playback::running, Playback::paused);
}

core::Status SimulationRuntime::resume()
{
    return transition(Playback::paused, Playback::running);
}

core::Status SimulationRuntime::reset()
{
    if (!on_owner() || !baseline_) {
        return Error{ErrorCode::invalid_argument, "Reset requires an initialized simulation on its owner thread"};
    }
    auto restored = *baseline_;
    state_ = std::move(restored);
    snapshot_ = baseline_snapshot_;
    recorder_.clear();
    pending_.clear();
    steps_ = 0;
    time_ = 0.0;
    playback_ = Playback::ready;
    return std::monostate{};
}

core::Status SimulationRuntime::advance_step()
{
    if (!on_owner() || playback_ != Playback::running) {
        return Error{ErrorCode::invalid_argument, "Start or resume before advancing a running simulation"};
    }
    return advance();
}

core::Status SimulationRuntime::single_step()
{
    if (!on_owner() || playback_ == Playback::running) {
        return Error{ErrorCode::invalid_argument, "Pause before requesting a single step"};
    }
    return advance();
}

core::Status SimulationRuntime::advance()
{
    if (!state_) {
        return Error{ErrorCode::invalid_argument, "Advance on the initialized simulation owner thread"};
    }
    if (reached_duration()) {
        return Error{ErrorCode::invalid_argument, "The simulation reached its configured duration"};
    }
    if (steps_ == std::numeric_limits<std::uint64_t>::max()) {
        return report(Error{ErrorCode::non_finite_result, "Simulation step counter overflowed"});
    }
    const double next_time = static_cast<double>(steps_ + 1) * timestep_;
    if (!std::isfinite(next_time) || next_time <= time_) {
        return report(Error{ErrorCode::non_finite_result, "Simulation time cannot represent the next step"});
    }

    auto staged = *state_;
    auto status = apply_pending(staged);
    if (failed(status)) {
        return report(std::move(status));
    }
    if (collision_mode_ == physics::CollisionMode::discrete) {
        status = staged.physics.integrate(stepper_, time_, timestep_);
        if (!failed(status)) {
            status = staged.physics.resolve_collisions(next_time);
        }
    } else {
        status = staged.physics.advance_continuous(stepper_, time_, timestep_, next_time, collision_mode_);
    }
    if (failed(status)) {
        return report(std::move(status));
    }
    auto captured = capture(staged, next_time);
    if (const auto* error = std::get_if<Error>(&captured)) {
        return report(*error);
    }
    auto next = std::get<SnapshotPtr>(std::move(captured));
    recorder_.record(next->measurement);
    state_ = std::move(staged);
    snapshot_ = std::move(next);
    time_ = next_time;
    ++steps_;
    if (reached_duration()) {
        playback_ = Playback::paused;
    }
    return std::monostate{};
}

core::Result<SnapshotPtr> SimulationRuntime::capture(const State& state, double time)
{
    const auto measured = state.physics.observables();
    if (const auto* error = std::get_if<Error>(&measured)) {
        return *error;
    }
    const auto acceleration = state.physics.accelerations();
    if (const auto* error = std::get_if<Error>(&acceleration)) {
        return *error;
    }

    const auto& values = std::get<physics::Observables>(measured);
    const auto& vectors = std::get<std::vector<mathematics::Vec2>>(acceleration);
    auto snapshot = std::make_shared<Snapshot>();
    snapshot->measurement = {time, values.momentum.x, values.momentum.y, values.kinetic_energy,
        values.gravitational_energy, values.elastic_energy};
    const auto nodes = state.scene.nodes();
    snapshot->nodes.assign(nodes.begin(), nodes.end());
    const auto contacts = state.physics.contacts();
    snapshot->contacts.assign(contacts.begin(), contacts.end());
    const auto events = state.physics.collision_events();
    snapshot->collision_events.assign(events.begin(), events.end());
    const auto impacts = state.physics.impacts();
    snapshot->impacts.assign(impacts.begin(), impacts.end());

    const auto bodies = state.physics.bodies();
    snapshot->bodies.reserve(bodies.size());
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        const auto& body = bodies[i];
        snapshot->bodies.push_back({body.id, body.motion, body.shape,
            body.position, body.velocity, vectors[i], body.angle, body.angular_velocity, body.mass});
    }
    return SnapshotPtr{std::move(snapshot)};
}

} // namespace tesract::runtime
