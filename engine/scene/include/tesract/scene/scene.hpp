#pragma once

#include <tesract/core/error.hpp>
#include <tesract/core/id.hpp>
#include <tesract/mathematics/linear_algebra.hpp>

#include <optional>
#include <span>
#include <vector>

namespace tesract::scene {

struct SceneNode {
    core::NodeId id;
    std::optional<core::NodeId> parent{};
    std::optional<core::BodyId> body{};
    mathematics::Transform2 local{};
};

class SceneGraph {
public:
    [[nodiscard]] core::Status add_node(SceneNode node);
    [[nodiscard]] core::Status update_node(SceneNode node);
    [[nodiscard]] core::Status remove_node(core::NodeId id);
    [[nodiscard]] const SceneNode* find(core::NodeId id) const noexcept;
    [[nodiscard]] std::span<const SceneNode> nodes() const noexcept { return nodes_; }
    [[nodiscard]] core::Result<mathematics::Transform2> world_transform(core::NodeId id) const;

private:
    [[nodiscard]] core::Status validate(const SceneNode& node) const;
    std::vector<SceneNode> nodes_;
};

} // namespace tesract::scene
