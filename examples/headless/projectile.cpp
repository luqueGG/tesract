#include <tesract/projectile.hpp>

#include <iomanip>
#include <iostream>

namespace {

bool success(const tesract::core::Status& status)
{
    if (const auto* error = std::get_if<tesract::core::Error>(&status)) {
        std::cerr << error->message << '\n';
        return false;
    }
    return true;
}

} // namespace

int main()
{
    tesract::Simulation simulation;
    if (!success(simulation.configure(tesract::projectile_preset())) || !success(simulation.start())) {
        return 1;
    }
    for (int i = 0; i < 500; ++i) {
        if (!success(simulation.step())) {
            return 1;
        }
    }
    const auto snapshot = simulation.snapshot();
    const auto& position = snapshot->bodies.front().position;
    std::cout << std::fixed << std::setprecision(6)
              << "t=" << snapshot->measurement.time << " s, x=" << position.x << " m, y=" << position.y << " m\n";
}
