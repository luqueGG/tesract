#pragma once

#include <tesract/physics/world.hpp>
#include <tesract/resources/measurements.hpp>
#include <tesract/scene/scene.hpp>

#include <memory>

namespace tesract::runtime {

struct BodySample {
    core::BodyId id;
    physics::Motion motion;
    physics::Shape shape;
    mathematics::Vec2 position;
    mathematics::Vec2 velocity;
    mathematics::Vec2 acceleration;
    double angle;
    double angular_velocity;
    double mass;
};

struct Snapshot {
    resources::Measurement measurement;
    std::vector<scene::SceneNode> nodes;
    std::vector<BodySample> bodies;
    std::vector<physics::Contact> contacts;
    std::vector<physics::CollisionEvent> collision_events;
    std::vector<physics::ImpactEvent> impacts;
};

using SnapshotPtr = std::shared_ptr<const Snapshot>;

} // namespace tesract::runtime
