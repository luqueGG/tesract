#include <tesract/configuration.hpp>

#include <tesract/resources/document.hpp>
#include <tesract/runtime/runtime.hpp>

#include <nlohmann/json.hpp>

#include <array>
#include <cmath>
#include <stdexcept>

namespace tesract {
namespace {

using Json = nlohmann::json;
using mathematics::OdeMethod;
using mathematics::Vec2;
using physics::CollisionMode;

constexpr std::array methods{
    std::pair{"explicit_euler", OdeMethod::explicit_euler},
    std::pair{"semi_implicit_euler", OdeMethod::semi_implicit_euler},
    std::pair{"rk4", OdeMethod::rk4},
};

constexpr std::array collision_modes{
    std::pair{"discrete", CollisionMode::discrete},
    std::pair{"closed_form", CollisionMode::closed_form},
    std::pair{"bisection", CollisionMode::bisection},
    std::pair{"illinois", CollisionMode::illinois},
};

const char* write_collision_mode(CollisionMode mode)
{
    for (const auto& [name, value] : collision_modes) {
        if (mode == value) return name;
    }
    throw std::invalid_argument("Unknown collision mode");
}

CollisionMode read_collision_mode(const Json& json)
{
    for (const auto& [name, value] : collision_modes) {
        if (json == name) return value;
    }
    throw std::invalid_argument("Unknown collision mode");
}

const char* write_method(OdeMethod method)
{
    for (const auto& [name, value] : methods) {
        if (value == method) {
            return name;
        }
    }
    throw std::invalid_argument("Unknown ODE solver");
}

OdeMethod read_method(const Json& json)
{
    for (const auto& [name, value] : methods) {
        if (json == name) {
            return value;
        }
    }
    throw std::invalid_argument("Unknown ODE solver");
}

double number(const Json& value)
{
    if (!value.is_number()) {
        throw std::invalid_argument("Expected a finite JSON number");
    }
    const double result = value.get<double>();
    if (!std::isfinite(result)) {
        throw std::invalid_argument("Expected a finite JSON number");
    }
    return result;
}

std::uint64_t id(const Json& value)
{
    if (!value.is_number_unsigned() || value.get<std::uint64_t>() == 0) {
        throw std::invalid_argument("Expected a positive integer identifier");
    }
    return value.get<std::uint64_t>();
}

void require_array(const Json& values)
{
    if (!values.is_array()) {
        throw std::invalid_argument("Expected a JSON array");
    }
}

template<std::size_t Size>
std::array<double, Size> tuple(const Json& values)
{
    require_array(values);
    if (values.size() != Size) {
        throw std::invalid_argument("Unexpected vector or transform length");
    }
    std::array<double, Size> result{};
    for (std::size_t i = 0; i < Size; ++i) {
        result[i] = number(values[i]);
    }
    return result;
}

Json write_vec(Vec2 value) { return {value.x, value.y}; }

Vec2 read_vec(const Json& json)
{
    const auto [x, y] = tuple<2>(json);
    return {x, y};
}

Json write_body(const physics::Body& body)
{
    Json shape;
    if (const auto* circle = std::get_if<physics::Circle>(&body.shape)) {
        shape = {{"kind", "circle"}, {"radius", circle->radius}};
    } else {
        shape = {{"kind", "aabb"}, {"half_extents", write_vec(std::get<physics::Aabb>(body.shape).half_extents)}};
    }
    return {{"id", body.id.value}, {"motion", body.motion == physics::Motion::dynamic_body ? "dynamic" : "static"},
        {"shape", shape}, {"mass", body.mass}, {"position", write_vec(body.position)}, {"velocity", write_vec(body.velocity)},
        {"applied_acceleration", write_vec(body.applied_acceleration)}, {"applied_force", write_vec(body.applied_force)},
        {"restitution", body.restitution}, {"inertia", body.inertia}, {"angle", body.angle},
        {"angular_velocity", body.angular_velocity}, {"applied_torque", body.applied_torque}, {"friction", body.friction}};
}

physics::Body read_body(const Json& json)
{
    physics::Body body{.id = {id(json.at("id"))}};
    const auto& motion = json.at("motion");
    if (motion == "static") {
        body.motion = physics::Motion::static_body;
    } else if (motion != "dynamic") {
        throw std::invalid_argument("Unknown body motion");
    }
    const auto& shape = json.at("shape");
    const auto& kind = shape.at("kind");
    if (kind == "circle") {
        body.shape = physics::Circle{number(shape.at("radius"))};
    } else if (kind == "aabb") {
        body.shape = physics::Aabb{read_vec(shape.at("half_extents"))};
    } else {
        throw std::invalid_argument("Unknown body shape");
    }
    body.mass = number(json.at("mass"));
    body.position = read_vec(json.at("position"));
    body.velocity = read_vec(json.at("velocity"));
    body.applied_acceleration = read_vec(json.at("applied_acceleration"));
    body.applied_force = read_vec(json.at("applied_force"));
    body.restitution = number(json.at("restitution"));
    body.inertia = number(json.at("inertia"));
    body.angle = number(json.at("angle"));
    body.angular_velocity = number(json.at("angular_velocity"));
    body.applied_torque = number(json.at("applied_torque"));
    body.friction = number(json.at("friction"));
    return body;
}

Json encode(const SimulationConfig& config)
{
    Json objects = Json::array();
    for (const auto& [node, body] : config.objects) {
        const auto& [a, b, c, d] = node.local.linear;
        const auto& [x, y] = node.local.translation;
        objects.push_back({{"id", node.id.value},
            {"parent", node.parent ? Json(node.parent->value) : Json(nullptr)},
            {"transform", {a, b, c, d, x, y}},
            {"body", body ? write_body(*body) : Json(nullptr)}});
    }
    Json springs = Json::array();
    for (const auto& spring : config.forces.springs) {
        springs.push_back({{"first", spring.first.value}, {"second", spring.second.value},
            {"stiffness", spring.stiffness}, {"rest_length", spring.rest_length}});
    }
    return {{"version", 1}, {"timestep", config.timestep}, {"solver", write_method(config.method)},
        {"collision_mode", write_collision_mode(config.collision_mode)},
        {"duration", config.duration ? Json(*config.duration) : Json(nullptr)}, {"time_scale", config.time_scale},
        {"forces", {{"gravity", write_vec(config.forces.gravity)}, {"damping", config.forces.damping},
            {"springs", springs}}}, {"objects", objects}};
}

SimulationConfig decode(const Json& json)
{
    if (id(json.at("version")) != 1) {
        throw std::invalid_argument("Unsupported scene document version");
    }
    SimulationConfig config;
    config.timestep = number(json.at("timestep"));
    config.method = read_method(json.at("solver"));
    if (const auto mode = json.find("collision_mode"); mode != json.end()) {
        config.collision_mode = read_collision_mode(*mode);
    }
    if (const auto duration = json.find("duration"); duration != json.end() && !duration->is_null()) {
        config.duration = number(*duration);
    }
    if (const auto scale = json.find("time_scale"); scale != json.end()) {
        config.time_scale = number(*scale);
    }
    const auto& forces = json.at("forces");
    config.forces.gravity = read_vec(forces.at("gravity"));
    config.forces.damping = number(forces.at("damping"));
    const auto& springs = forces.at("springs");
    require_array(springs);
    for (const auto& spring : springs) {
        config.forces.springs.push_back({{id(spring.at("first"))}, {id(spring.at("second"))},
            number(spring.at("stiffness")), number(spring.at("rest_length"))});
    }
    const auto& objects = json.at("objects");
    require_array(objects);
    for (const auto& object : objects) {
        runtime::SceneObject entry{{.id = {id(object.at("id"))}}};
        const auto& parent = object.at("parent");
        if (!parent.is_null()) {
            entry.node.parent = core::NodeId{id(parent)};
        }
        const auto [a, b, c, d, x, y] = tuple<6>(object.at("transform"));
        entry.node.local = {{a, b, c, d}, {x, y}};
        if (!object.at("body").is_null()) {
            entry.body = read_body(object.at("body"));
            entry.node.body = entry.body->id;
        }
        config.objects.push_back(entry);
    }
    return config;
}

core::Error invalid_document(const std::exception& error)
{
    return {core::ErrorCode::invalid_argument, std::string("Invalid scene document: ") + error.what()};
}

} // namespace

core::Status save_configuration(const std::filesystem::path& path, const SimulationConfig& config)
{
    runtime::SimulationRuntime validation;
    if (const auto status = validation.initialize(config); std::holds_alternative<core::Error>(status)) {
        return status;
    }
    return resources::save_document(path, encode(config).dump(2) + "\n");
}

core::Result<SimulationConfig> load_configuration(const std::filesystem::path& path)
{
    auto document = resources::load_document(path);
    if (const auto* error = std::get_if<core::Error>(&document)) {
        return *error;
    }
    try {
        const auto& text = std::get<std::string>(document);
        if (text.find('\0') != std::string::npos) {
            return core::Error{core::ErrorCode::invalid_argument, "Scene document contains a null byte"};
        }
        auto config = decode(Json::parse(text));
        runtime::SimulationRuntime validation;
        if (const auto status = validation.initialize(config); const auto* error = std::get_if<core::Error>(&status)) {
            return *error;
        }
        return config;
    } catch (const Json::exception& error) {
        return invalid_document(error);
    } catch (const std::invalid_argument& error) {
        return invalid_document(error);
    }
}

} // namespace tesract
