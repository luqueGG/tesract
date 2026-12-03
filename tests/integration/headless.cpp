#include "../check.hpp"

#include <tesract/projectile.hpp>

#include <algorithm>
#include <utility>
#include <vector>

namespace {

using namespace tesract;
using mathematics::Vec2;

struct Output {
    resources::Measurement measurement;
    std::vector<core::BodyId> ids;
    std::vector<Vec2> positions;
    std::vector<Vec2> velocities;
    std::vector<Vec2> accelerations;
    bool operator==(const Output&) const noexcept = default;
};

void success(const core::Status& status, std::source_location location = std::source_location::current())
{
    if (const auto* error = std::get_if<core::Error>(&status)) {
        check(false, error->message, location);
    }
}

std::vector<Output> run()
{
    Simulation simulation;
    auto config = projectile_preset(ProjectileSettings{.position = {0, 2}, .velocity = {1, -2}});
    config.objects.push_back({{.id = {2}, .body = core::BodyId{2}},
        physics::Body{.id = {2}, .motion = physics::Motion::static_body,
            .shape = physics::Aabb{{100, 0.5}}, .position = {0, -0.5}}});
    success(simulation.configure(config));
    success(simulation.start());
    std::vector<Output> outputs;
    for (int i = 0; i < 500; ++i) {
        success(simulation.step());
        const auto snapshot = simulation.snapshot();
        Output row{snapshot->measurement, {}, {}, {}, {}};
        for (const auto& body : snapshot->bodies) {
            row.ids.push_back(body.id);
            row.positions.push_back(body.position);
            row.velocities.push_back(body.velocity);
            row.accelerations.push_back(body.acceleration);
        }
        outputs.push_back(std::move(row));
    }
    check(simulation.measurements().size() == outputs.size(), "Every successful step records measurements");
    for (std::size_t i = 0; i < outputs.size(); ++i) {
        check(simulation.measurements()[i] == outputs[i].measurement, "History agrees with published snapshots");
    }
    check(std::ranges::any_of(outputs, [](const auto& row) { return row.velocities.front().y > 0.0; }),
        "The descending projectile rebounds in the reference scene");
    return outputs;
}

} // namespace

int main()
{
    using namespace tesract;
    const auto baseline = run();
    for (int repetition = 1; repetition < 10; ++repetition) {
        check(run() == baseline, "QA-07 all 10 runs produce identical ordered outputs");
    }

    physics::PhysicsWorld world;
    success(world.add_body(physics::Body{.id = {1}, .velocity = {3, 0}}));
    const mathematics::OdeStepper midpoint = [](const mathematics::OdeSystem& system, double time,
        std::span<const double> current, double timestep) -> core::Result<mathematics::OdeState> {
        auto at_start = system.derivative(time, current);
        auto trial = mathematics::OdeState(current.begin(), current.end());
        for (std::size_t i = 0; i < trial.size(); ++i) {
            trial[i] += at_start[i] * timestep * 0.5;
        }
        const auto at_midpoint = system.derivative(time + timestep * 0.5, trial);
        for (std::size_t i = 0; i < trial.size(); ++i) {
            trial[i] = current[i] + at_midpoint[i] * timestep;
        }
        return trial;
    };
    success(world.integrate(midpoint, 0.0, 0.5));
    check(world.find_body({1})->position.x == 1.5 && world.find_body({1})->position.y < 0.0,
        "QA-06 Physics accepts an independent solver through the same stepper interface");
}
