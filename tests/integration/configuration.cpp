#include "../check.hpp"
#include "../temp_directory.hpp"

#include <tesract/configuration.hpp>
#include <tesract/projectile.hpp>
#include <tesract/resources/document.hpp>

#include <limits>

int main()
{
    using namespace tesract;
    TempDirectory directory;
    const auto first = directory.path / "scene.json";
    const auto second = directory.path / "copy.json";

    auto config = projectile_preset();
    config.method = mathematics::OdeMethod::semi_implicit_euler;
    config.duration = 12.5;
    config.time_scale = 0.75;
    config.objects.front().body->friction = 0.35;
    config.objects.front().body->applied_torque = 2.5;
    config.objects.front().node.id = {std::numeric_limits<std::uint64_t>::max()};
    config.objects.push_back({{.id = {2}, .parent = config.objects.front().node.id, .body = core::BodyId{2},
            .local = {{1, 2, 0, 1}, {5, 4}}},
        physics::Body{.id = {2}, .motion = physics::Motion::static_body,
            .shape = physics::Aabb{{2, 0.25}}, .position = {-1, 0.5}}});
    config.objects.push_back({{.id = {3}, .parent = core::NodeId{2}}});
    config.forces.springs.push_back({{1}, {2}, 2.0, 100.0});

    check(std::holds_alternative<std::monostate>(save_configuration(first, config)), "Save the initial scene");
    const auto restored = std::get<SimulationConfig>(load_configuration(first));
    check(restored.objects[0].node.id == config.objects[0].node.id
            && restored.objects[1].node.parent == config.objects[1].node.parent
            && restored.objects[0].body->applied_torque == 2.5 && !restored.objects[2].body
            && restored.duration == config.duration && restored.time_scale == config.time_scale,
        "Round-trip preserves 64-bit IDs, scene hierarchy, torque, and nodes without bodies");
    check(std::holds_alternative<std::monostate>(save_configuration(second, restored))
            && std::get<std::string>(resources::load_document(first)) == std::get<std::string>(resources::load_document(second)),
        "Re-encoded scene preserves all persisted fields");

    Simulation a;
    Simulation b;
    check(std::holds_alternative<std::monostate>(a.configure(config))
            && std::holds_alternative<std::monostate>(b.configure(restored))
            && std::holds_alternative<std::monostate>(a.single_step())
            && std::holds_alternative<std::monostate>(b.single_step())
            && a.snapshot()->measurement == b.snapshot()->measurement,
        "The original and restored scene produce the same step");

    auto invalid = restored;
    invalid.objects.front().body->mass = 0;
    check(std::holds_alternative<core::Error>(save_configuration(first, invalid))
            && std::holds_alternative<SimulationConfig>(load_configuration(first)),
        "An invalid save preserves the old file");
    check(std::holds_alternative<std::monostate>(resources::save_document(second, "{\"version\": 2}"))
            && std::holds_alternative<core::Error>(load_configuration(second)),
        "Unknown versions are rejected");
    check(std::holds_alternative<std::monostate>(resources::save_document(second, "{bad"))
            && std::holds_alternative<core::Error>(load_configuration(second)),
        "Malformed files produce a diagnostic");
    check(std::holds_alternative<core::Error>(save_configuration(directory.path, config)),
        "A directory cannot be replaced with a scene file");

    check(std::holds_alternative<std::monostate>(resources::save_document(second,
        R"({"version":1,"timestep":0.01,"solver":"rk4","forces":{"gravity":[0,0],"damping":0,"springs":[]},"objects":[]})")),
        "Write a scene from before duration and time scale were available");
    const auto legacy = std::get<SimulationConfig>(load_configuration(second));
    check(!legacy.duration && legacy.time_scale == 1.0 && legacy.collision_mode == physics::CollisionMode::discrete,
        "Existing scene files retain their timing and collision defaults");

    config = projectile_preset();
    config.forces.gravity = {};
    config.collision_mode = physics::CollisionMode::illinois;
    check(std::holds_alternative<std::monostate>(save_configuration(second, config))
            && std::get<SimulationConfig>(load_configuration(second)).collision_mode == config.collision_mode,
        "Continuous collision mode survives a scene round trip");
}
