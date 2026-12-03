#include "../check.hpp"

#include <tesract/scene/scene.hpp>

int main()
{
    using namespace tesract::scene;
    using tesract::core::Error;
    using tesract::core::NodeId;
    using tesract::core::BodyId;
    using tesract::mathematics::Transform2;
    using tesract::mathematics::Vec2;

    SceneGraph graph;
    const SceneNode root{.id = {1}, .local = {{}, {2, 3}}};
    const SceneNode child{.id = {2}, .parent = NodeId{1}, .body = BodyId{9}, .local = {{}, {4, -1}}};
    check(std::holds_alternative<Error>(graph.add_node(child)), "Missing parents are rejected");
    check(std::holds_alternative<std::monostate>(graph.add_node(root))
            && std::holds_alternative<std::monostate>(graph.add_node(child)), "Add a root and child");
    const auto transform = std::get<Transform2>(graph.world_transform({2}));
    check(transform.translation == Vec2{6, 2}, "Scene transforms compose along the hierarchy");
    auto cycle = root;
    cycle.parent = NodeId{2};
    check(std::holds_alternative<Error>(graph.update_node(cycle)), "Reparenting cannot introduce a cycle");
    check(std::holds_alternative<Error>(graph.add_node({.id = {3}, .body = BodyId{9}})),
        "One body cannot be owned by two nodes");
    check(std::holds_alternative<Error>(graph.remove_node({1})), "A parent with children cannot be removed");
    check(std::holds_alternative<std::monostate>(graph.remove_node({2})) && graph.find({1})->id == NodeId{1},
        "Removing a leaf preserves stable identifiers");
}
