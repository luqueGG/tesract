#include <tesract/scene/scene.hpp>

#include <algorithm>
#include <cmath>

namespace tesract::scene {
namespace {

using core::Error;
using core::ErrorCode;

bool finite(const mathematics::Transform2& transform)
{
    const auto& [a, b, c, d] = transform.linear;
    const auto& [x, y] = transform.translation;
    return std::isfinite(a) && std::isfinite(b) && std::isfinite(c) && std::isfinite(d)
        && std::isfinite(x) && std::isfinite(y);
}

} // namespace

const SceneNode* SceneGraph::find(core::NodeId id) const noexcept
{
    const auto node = std::ranges::find(nodes_, id, &SceneNode::id);
    return node == nodes_.end() ? nullptr : &*node;
}

core::Status SceneGraph::validate(const SceneNode& node) const
{
    if (!node.id.valid() || (node.body && !node.body->valid()) || !finite(node.local)) {
        return Error{ErrorCode::invalid_argument, "Invalid scene node, body identifier or transform"};
    }
    for (auto parent = node.parent; parent;) {
        if (*parent == node.id) {
            return Error{ErrorCode::invalid_argument, "Scene hierarchy would contain a cycle"};
        }
        const auto* ancestor = find(*parent);
        if (!ancestor) {
            return Error{ErrorCode::invalid_argument, "Scene parent does not exist"};
        }
        parent = ancestor->parent;
    }
    if (node.body && std::ranges::any_of(nodes_, [&](const auto& other) {
            return other.id != node.id && other.body == node.body;
        })) {
        return Error{ErrorCode::invalid_argument, "Body is already associated with a scene node"};
    }
    return std::monostate{};
}

core::Status SceneGraph::add_node(SceneNode node)
{
    if (find(node.id)) {
        return Error{ErrorCode::invalid_argument, "Scene node identifier is already in use"};
    }
    auto status = validate(node);
    if (std::holds_alternative<Error>(status)) {
        return status;
    }
    nodes_.push_back(node);
    return std::monostate{};
}

core::Status SceneGraph::update_node(SceneNode node)
{
    const auto existing = std::ranges::find(nodes_, node.id, &SceneNode::id);
    if (existing == nodes_.end()) {
        return Error{ErrorCode::invalid_argument, "Scene node does not exist"};
    }
    auto status = validate(node);
    if (std::holds_alternative<Error>(status)) {
        return status;
    }
    *existing = node;
    return std::monostate{};
}

core::Status SceneGraph::remove_node(core::NodeId id)
{
    const auto node = std::ranges::find(nodes_, id, &SceneNode::id);
    if (node == nodes_.end() || std::ranges::find(nodes_, id, &SceneNode::parent) != nodes_.end()) {
        return Error{ErrorCode::invalid_argument, "Only an existing leaf node can be removed"};
    }
    nodes_.erase(node);
    return std::monostate{};
}

core::Result<mathematics::Transform2> SceneGraph::world_transform(core::NodeId id) const
{
    const auto* node = find(id);
    if (!node) {
        return Error{ErrorCode::invalid_argument, "Scene node does not exist"};
    }
    auto transform = node->local;
    for (auto parent = node->parent; parent;) {
        const auto* ancestor = find(*parent);
        transform = ancestor->local * transform;
        parent = ancestor->parent;
    }
    if (!finite(transform)) {
        return Error{ErrorCode::non_finite_result, "Scene transform composition overflowed"};
    }
    return transform;
}

} // namespace tesract::scene
