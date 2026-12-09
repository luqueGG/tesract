#include "../check.hpp"

#include <tesract/simulation.hpp>

#include <array>
#include <cmath>

namespace {

using namespace tesract;
using namespace tesract::physics;

SimulationConfig wall_scene(CollisionMode mode)
{
    SimulationConfig scene;
    scene.timestep = 0.1;
    scene.collision_mode = mode;
    scene.forces.gravity = {};
    const Body wall{.id = {1}, .motion = Motion::static_body, .shape = Aabb{{0.1, 2}},
        .restitution = 1.0};
    const Body ball{.id = {2}, .shape = Circle{0.1}, .position = {-1, 0}, .velocity = {20, 0},
        .restitution = 1.0};
    scene.objects = {{{.id = {1}, .body = wall.id}, wall}, {{.id = {2}, .body = ball.id}, ball}};
    return scene;
}

} // namespace

int main()
{
    for (auto mode : {CollisionMode::discrete, CollisionMode::closed_form, CollisionMode::bisection,
             CollisionMode::illinois}) {
        Simulation sim;
        auto config = wall_scene(mode);
        check(std::holds_alternative<std::monostate>(sim.configure(config)), "CCD scene configures");
        check(std::holds_alternative<std::monostate>(sim.single_step()), "Scene advances a fixed step");
        const auto state = sim.snapshot();
        check(state->measurement.time == 0.1, "CCD publishes the fixed step time");
        const auto& ball = state->bodies[1];
        if (mode == CollisionMode::discrete) {
            check(state->impacts.empty() && state->collision_events.empty() && ball.position.x > 0,
                "Discrete detector allows tunneling across this wall");
            continue;
        }
        check(state->impacts.size() == 1 && state->collision_events.empty(),
            "Transient impact is observable despite no final overlap");
        check(std::abs(state->impacts[0].simulation_time - 0.04) < 1e-10, "Impact time matches exact wall impact");
        check(std::abs(ball.position.x + 1.4) < 1e-9 && ball.velocity.x == -20.0,
            "The circle bounces and advances for the rest of its step");
        check(std::holds_alternative<std::monostate>(sim.reset()) && sim.snapshot()->impacts.empty(),
            "Reset clears transient impacts");

        const auto corner = std::get<std::optional<SweepHit>>(sweep_box({-2, -2}, {4, 4}, 0.5, {1, 1}, mode));
        check(corner && std::abs(corner->fraction - (1.0 - 0.5 / std::sqrt(2.0)) / 4.0) < 1e-10,
            "A box corner uses the circular arc rather than the expanded bounding rectangle");
        const auto tangent = std::get<std::optional<SweepHit>>(sweep_circle({-2, 1}, {4, 0}, 1, mode));
        check(tangent && std::abs(tangent->fraction - 0.5) < 1e-12, "A double root is an interior grazing contact");
        check(!std::get<std::optional<SweepHit>>(sweep_circle({-2, 1.001}, {4, 0}, 1, mode)),
            "A near pass produces no contact");
        check(!std::get<std::optional<SweepHit>>(sweep_circle({1, 0}, {4, 0}, 1, mode)),
            "A touching pair moving apart does not generate another impact");

        Simulation circles;
        config.objects[0].body->motion = Motion::dynamic_body;
        config.objects[0].body->shape = Circle{0.1};
        config.objects[0].body->velocity = {-5, 0};
        check(std::holds_alternative<std::monostate>(circles.configure(config))
                && std::holds_alternative<std::monostate>(circles.single_step()), "Moving circles advance");
        const auto exchange = circles.snapshot();
        check(exchange->impacts.size() == 1 && std::abs(exchange->impacts[0].simulation_time - 0.032) < 1e-10,
            "Moving circles use relative velocity to find the first impact");
        check(std::abs(exchange->bodies[0].velocity.x - 20) < 1e-10
                && std::abs(exchange->bodies[1].velocity.x + 5) < 1e-10,
            "An elastic impact of equal masses exchanges relative motion");

        auto corridor = wall_scene(mode);
        const Body left{.id = {3}, .motion = Motion::static_body, .shape = Aabb{{0.1, 2}},
            .position = {-2, 0}, .restitution = 1};
        corridor.timestep = 0.15;
        corridor.objects.push_back({{.id = {3}, .body = left.id}, left});
        Simulation rebounds;
        check(std::holds_alternative<std::monostate>(rebounds.configure(corridor))
                && std::holds_alternative<std::monostate>(rebounds.single_step()),
            "A corridor scene advances through two impacts in one step");
        const auto corridor_state = rebounds.snapshot();
        check(corridor_state->impacts.size() == 2
                && std::abs(corridor_state->impacts[0].simulation_time - 0.04) < 1e-10
                && std::abs(corridor_state->impacts[1].simulation_time - 0.12) < 1e-10
                && std::abs(corridor_state->bodies[1].position.x + 1.2) < 1e-9,
            "Repeated searches preserve chronological impacts and consume the remaining step");

        config.forces.gravity = {0, -9.81};
        check(std::holds_alternative<core::Error>(circles.configure(config)) && circles.snapshot() == exchange,
            "Unsupported accelerated scene leaves the previous snapshot untouched");
    }
}
