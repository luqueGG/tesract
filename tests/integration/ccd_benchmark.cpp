#include <tesract/configuration.hpp>
#include <tesract/simulation.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace {

using namespace tesract;
using namespace tesract::physics;
using Clock = std::chrono::steady_clock;

constexpr std::array modes{
    std::pair{"discrete", CollisionMode::discrete},
    std::pair{"closed_form", CollisionMode::closed_form},
    std::pair{"bisection", CollisionMode::bisection},
    std::pair{"illinois", CollisionMode::illinois},
};

struct Trial {
    std::string_view scene;
    double speed, radius, obstacle_size, dt, phase, offset;
    Body first, second;
    std::optional<long double> reference;
};

std::optional<long double> circle_reference(const Body& first, const Body& second, double dt)
{
    const long double x = static_cast<long double>(second.position.x) - first.position.x;
    const long double y = static_cast<long double>(second.position.y) - first.position.y;
    const long double u = static_cast<long double>(second.velocity.x) - first.velocity.x;
    const long double v = static_cast<long double>(second.velocity.y) - first.velocity.y;
    const long double radius = static_cast<long double>(std::get<Circle>(first.shape).radius)
        + std::get<Circle>(second.shape).radius;
    // In coordinates aligned with relative velocity, contact is entry into a disk.
    const long double speed = std::hypot(u, v);
    const long double along = (x * u + y * v) / speed;
    const long double perpendicular = (x * v - y * u) / speed;
    const long double chord = radius * radius - perpendicular * perpendicular;
    if (chord < 0) return std::nullopt;
    const auto entry = (-along - std::sqrt(chord)) / speed;
    return entry >= 0 && entry <= dt ? std::optional{entry} : std::nullopt;
}

std::optional<long double> wall_reference(const Body& wall, const Body& ball, double dt)
{
    const auto half = std::get<Aabb>(wall.shape).half_extents;
    const long double radius = std::get<Circle>(ball.shape).radius;
    if (std::abs(ball.position.y - wall.position.y) > half.y) return std::nullopt;
    const long double entry = (static_cast<long double>(wall.position.x) - half.x - radius
        - ball.position.x) / ball.velocity.x;
    return entry >= 0 && entry <= dt ? std::optional{entry} : std::nullopt;
}

std::vector<Trial> cases()
{
    std::vector<Trial> results;
    for (double speed : {12.0, 60.0, 240.0}) {
        for (double radius : {0.05, 0.2, 0.5}) {
            for (double dt : {1.0 / 30.0, 1.0 / 60.0, 1.0 / 120.0}) {
                for (double phase : {0.2, 0.51, 0.81}) {
                    for (double half_width : {0.03, 0.15}) {
                        for (double y : {0.0, 3.0}) {
                            const Body wall{.id = {1}, .motion = Motion::static_body,
                                .shape = Aabb{{half_width, 2}}, .restitution = 1};
                            const Body ball{.id = {2}, .shape = Circle{radius},
                                .position = {-half_width - radius - speed * phase * dt, y},
                                .velocity = {speed, 0}, .restitution = 1};
                            results.push_back({"wall", speed, radius, half_width * 2, dt, phase, y,
                                wall, ball, wall_reference(wall, ball, dt)});
                        }
                    }
                    for (double miss_distance : {0.0, 0.8, 0.99999, 1.01}) {
                        constexpr mathematics::Vec2 axis{0.6, 0.8}, perpendicular{-0.8, 0.6};
                        const double combined = radius + 0.2;
                        const double travel = speed * phase * dt
                            + combined * std::sqrt(std::max(0.0, 1 - miss_distance * miss_distance));
                        const Body target{.id = {1}, .shape = Circle{0.2}, .velocity = axis * (-speed * 0.25),
                            .restitution = 1};
                        const Body ball{.id = {2}, .shape = Circle{radius},
                            .position = axis * -travel + perpendicular * (combined * miss_distance),
                            .velocity = axis * (speed * 0.75), .restitution = 1};
                        results.push_back({"circles", speed, radius, 0.2, dt, phase, miss_distance,
                            target, ball, circle_reference(target, ball, dt)});
                    }
                }
            }
        }
    }
    return results;
}

SimulationConfig setup(const Trial& trial, CollisionMode mode)
{
    SimulationConfig config;
    config.timestep = trial.dt;
    config.forces.gravity = {};
    config.collision_mode = mode;
    for (const auto& body : {trial.first, trial.second}) {
        config.objects.push_back({{.id = {body.id.value}, .body = body.id}, body});
    }
    return config;
}

void require(core::Status status)
{
    if (const auto* error = std::get_if<core::Error>(&status)) throw std::runtime_error(error->message);
}

std::optional<double> observed(const Simulation& simulation, CollisionMode mode)
{
    const auto state = simulation.snapshot();
    if (mode == CollisionMode::discrete) {
        for (const auto& event : state->collision_events) {
            if (event.payload.phase == CollisionPhase::enter) return event.simulation_time;
        }
    } else if (!state->impacts.empty()) {
        return state->impacts.front().simulation_time;
    }
    return std::nullopt;
}

double timing_batch(const std::vector<Trial>& trials, CollisionMode mode)
{
    std::vector<std::unique_ptr<Simulation>> simulations;
    simulations.reserve(trials.size());
    for (const auto& trial : trials) {
        auto simulation = std::make_unique<Simulation>();
        require(simulation->configure(setup(trial, mode)));
        simulations.push_back(std::move(simulation));
    }
    const auto before = Clock::now();
    for (const auto& simulation : simulations) require(simulation->single_step());
    const auto elapsed = std::chrono::duration<double, std::nano>(Clock::now() - before).count();
    return elapsed / static_cast<double>(trials.size());
}

void demo_scenes(const std::filesystem::path& output, const std::vector<Trial>& trials)
{
    const auto wall = std::ranges::find_if(trials, [](const Trial& trial) {
        return trial.scene == "wall" && trial.speed == 240 && trial.radius == 0.5 && trial.offset == 0.0
            && trial.dt == 1.0 / 30.0 && trial.phase == 0.51;
    });
    const auto circles = std::ranges::find_if(trials, [](const Trial& trial) {
        return trial.scene == "circles" && trial.speed == 240 && trial.radius == 0.5 && trial.offset == 0.8
            && trial.dt == 1.0 / 30.0 && trial.phase == 0.51;
    });
    for (const auto* trial : {&*wall, &*circles}) {
        for (const auto& [name, mode] : modes) {
            auto config = setup(*trial, mode);
            config.duration = config.timestep;
            for (auto& object : config.objects) {
                object.body->position = object.body->position + mathematics::Vec2{25, 55};
            }
            require(save_configuration(output / (std::string(trial->scene) + "_" + name + ".json"), config));
        }
    }
}

} // namespace

int main(int argc, char* argv[])
{
    if (argc != 2) {
        std::cerr << "Usage: tesract_ccd_benchmark OUTPUT_DIRECTORY\n";
        return 1;
    }
    try {
        const std::filesystem::path output{argv[1]};
        std::filesystem::create_directories(output);
        auto trials = cases();
        std::ofstream raw(output / "impacts.csv");
        std::ofstream times(output / "timings.csv");
        raw.exceptions(std::ios::failbit | std::ios::badbit);
        times.exceptions(std::ios::failbit | std::ios::badbit);
        raw << std::setprecision(std::numeric_limits<long double>::max_digits10)
            << "case,scene,mode,speed_m_s,radius_m,obstacle_size_m,step_s,phase,offset,reference_s,detected_s\n";
        for (std::size_t index = 0; index < trials.size(); ++index) {
            const auto& trial = trials[index];
            for (const auto& [name, mode] : modes) {
                Simulation simulation;
                require(simulation.configure(setup(trial, mode)));
                require(simulation.single_step());
                const auto detection = observed(simulation, mode);
                raw << index << ',' << trial.scene << ',' << name << ',' << trial.speed << ',' << trial.radius
                    << ',' << trial.obstacle_size << ',' << trial.dt << ',' << trial.phase << ',' << trial.offset << ',';
                if (trial.reference) raw << *trial.reference;
                raw << ',';
                if (detection) raw << *detection;
                raw << '\n';
            }
        }
        const auto demos = output / "scenes";
        std::filesystem::create_directories(demos);
        demo_scenes(demos, trials);

        times << std::setprecision(12) << "batch,mode,steps,mean_step_ns\n";
        for (std::size_t batch = 0; batch <= 31; ++batch) {
            for (std::size_t order = 0; order < modes.size(); ++order) {
                const auto [name, mode] = modes[(order + batch) % modes.size()];
                const double elapsed = timing_batch(trials, mode);
                if (batch > 0) times << batch << ',' << name << ',' << trials.size() << ',' << elapsed << '\n';
            }
        }
        std::cout << "Recorded " << trials.size() << " cases per mode in " << output << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
