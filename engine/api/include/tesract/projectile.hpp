#pragma once

#include <tesract/simulation.hpp>

namespace tesract {

struct ProjectileSettings {
    mathematics::Vec2 position{0.0, 100.0};
    mathematics::Vec2 velocity{8.0, 15.0};
    mathematics::Vec2 gravity{0.0, -9.81};
    double mass = 1.0;
    double radius = 0.5;
    double timestep = 0.01;
    mathematics::OdeMethod method = mathematics::OdeMethod::rk4;
};

[[nodiscard]] SimulationConfig projectile_preset(const ProjectileSettings& settings = {});

} // namespace tesract
