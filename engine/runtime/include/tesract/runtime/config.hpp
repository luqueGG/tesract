#pragma once

#include <tesract/physics/world.hpp>
#include <tesract/scene/scene.hpp>

namespace tesract::runtime {

struct SceneObject {
    scene::SceneNode node;
    std::optional<physics::Body> body{};
};

struct AddObject { SceneObject object; };
struct UpdateObject { SceneObject object; };
struct RemoveObject { core::NodeId id; };
using SceneChange = std::variant<AddObject, UpdateObject, RemoveObject>;

enum class Playback { ready, running, paused };

struct Config {
    std::vector<SceneObject> objects{};
    physics::ForceSettings forces{};
    double timestep = 1.0 / 60.0;
    mathematics::OdeMethod method = mathematics::OdeMethod::rk4;
    std::optional<double> duration{};
    double time_scale = 1.0;
    physics::CollisionMode collision_mode = physics::CollisionMode::discrete;
};

} // namespace tesract::runtime
