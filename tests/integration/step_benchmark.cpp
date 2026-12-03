#include <tesract/simulation.hpp>

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <thread>

namespace {

using namespace tesract;
using physics::Body;
using physics::Aabb;
using Clock = std::chrono::steady_clock;

constexpr int steps_per_second = 60;
constexpr int duration_seconds = 60;
constexpr int steps = steps_per_second * duration_seconds;

SimulationConfig reference_scene()
{
    SimulationConfig config;
    config.timestep = 1.0 / steps_per_second;
    const auto add = [&](Body body) {
        config.objects.push_back({{.id = {body.id.value}, .body = body.id}, body});
    };
    for (int row = 0; row < 10; ++row) {
        for (int column = 0; column < 10; ++column) {
            const auto id = static_cast<std::uint64_t>(row * 10 + column + 1);
            const physics::Shape shape = id % 2 == 0 ? physics::Shape{physics::Circle{0.45}} : Aabb{{0.45, 0.45}};
            add({.id = {id}, .shape = shape, .position = {2.0 * column - 9.0, 2.0 * row + 1.0},
                .velocity = {0.2 * (column % 5 - 2), 0.0}});
        }
    }
    add({.id = {101}, .motion = physics::Motion::static_body, .shape = Aabb{{12, 0.5}}, .position = {0, -0.5}});
    add({.id = {102}, .motion = physics::Motion::static_body, .shape = Aabb{{0.5, 15}}, .position = {-12.5, 15}});
    add({.id = {103}, .motion = physics::Motion::static_body, .shape = Aabb{{0.5, 15}}, .position = {12.5, 15}});
    return config;
}

bool ok(const core::Status& status)
{
    if (const auto* error = std::get_if<core::Error>(&status)) {
        std::cerr << error->message << '\n';
        return false;
    }
    return true;
}

} // namespace

int main()
{
    Simulation simulation;
    if (!ok(simulation.configure(reference_scene())) || !ok(simulation.start())) {
        return 1;
    }

    std::vector<double> milliseconds;
    milliseconds.reserve(steps);
    const auto wall_start = Clock::now();
    for (int i = 0; i < steps; ++i) {
        const auto start = Clock::now();
        const auto status = simulation.step();
        const auto stop = Clock::now();
        if (!ok(status)) {
            return 1;
        }
        milliseconds.push_back(std::chrono::duration<double, std::milli>(stop - start).count());
        const auto deadline = std::chrono::duration<double>(static_cast<double>(i + 1) / steps_per_second);
        std::this_thread::sleep_until(wall_start + deadline);
    }
    const auto elapsed = std::chrono::duration<double>(Clock::now() - wall_start).count();
    std::ranges::sort(milliseconds);
    const double p95 = milliseconds[steps * 95 / 100 - 1];
    std::cout << std::fixed << std::setprecision(4)
              << "100 dynamic bodies, " << steps << " steps, " << elapsed << " s wall time\n"
              << "p95 step: " << p95 << " ms; maximum step: " << milliseconds.back() << " ms\n";
    return p95 <= 16.67 ? 0 : 1;
}
