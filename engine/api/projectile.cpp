#include <tesract/projectile.hpp>

namespace tesract {

SimulationConfig projectile_preset(const ProjectileSettings& settings)
{
    SimulationConfig config;
    config.timestep = settings.timestep;
    config.method = settings.method;
    config.forces.gravity = settings.gravity;
    config.objects.push_back({
        {.id = {1}, .body = core::BodyId{1}},
        physics::Body{.id = {1}, .shape = physics::Circle{settings.radius}, .mass = settings.mass,
            .position = settings.position, .velocity = settings.velocity},
    });
    return config;
}

} // namespace tesract
