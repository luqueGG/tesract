#include "application.hpp"
#include "measurement_plot.hpp"

#include <tesract/configuration.hpp>
#include <tesract/projectile.hpp>
#include <tesract/visualization/scene_view.hpp>

#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

namespace tesract::gui {
namespace {

class UiContext {
public:
    explicit UiContext(const platform::Window& window)
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        ImGui::StyleColorsDark();
        auto& style = ImGui::GetStyle();
        style.WindowPadding = {16.0f, 14.0f};
        style.FramePadding = {7.0f, 5.0f};
        style.FrameRounding = 4.0f;
        style.Colors[ImGuiCol_WindowBg] = {0.08f, 0.12f, 0.17f, 1.0f};
        style.Colors[ImGuiCol_Button] = {0.13f, 0.31f, 0.37f, 1.0f};
        style.Colors[ImGuiCol_ButtonHovered] = {0.17f, 0.42f, 0.48f, 1.0f};
        if (!ImGui_ImplSDL3_InitForSDLRenderer(window.handle(), window.renderer())) {
            ImGui::DestroyContext();
            throw std::runtime_error("Initialize Dear ImGui SDL3 input");
        }
        if (!ImGui_ImplSDLRenderer3_Init(window.renderer())) {
            ImGui_ImplSDL3_Shutdown();
            ImGui::DestroyContext();
            throw std::runtime_error("Initialize Dear ImGui SDL3 rendering");
        }
    }

    ~UiContext()
    {
        ImGui_ImplSDLRenderer3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
    }

    UiContext(const UiContext&) = delete;
    UiContext& operator=(const UiContext&) = delete;
};

std::filesystem::path input_path(std::string_view text)
{
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

SDL_FRect item_bounds()
{
    const auto start = ImGui::GetItemRectMin();
    const auto end = ImGui::GetItemRectMax();
    return {start.x, start.y, end.x - start.x, end.y - start.y};
}

std::vector<visualization::Primitive> shapes(const runtime::Snapshot& snapshot)
{
    using visualization::Shape;
    std::vector<visualization::Primitive> result;
    result.reserve(snapshot.bodies.size());
    for (const auto& body : snapshot.bodies) {
        const bool dynamic = body.motion == physics::Motion::dynamic_body;
        if (const auto* circle = std::get_if<physics::Circle>(&body.shape)) {
            result.push_back({Shape::circle, body.position, {circle->radius, circle->radius}, dynamic, body.angle});
        } else {
            const auto& box = std::get<physics::Aabb>(body.shape);
            result.push_back({Shape::box, body.position, box.half_extents, dynamic});
        }
    }
    return result;
}

SDL_Rect scene_viewport(platform::Resolution size)
{
    const int sidebar = std::clamp(size.width / 3, 260, 360);
    return {sidebar, 0, std::max(0, size.width - sidebar), size.height};
}

mathematics::Vec2 display_vector(mathematics::Vec2 value, double scale)
{
    const double size = std::max(std::abs(value.x), std::abs(value.y));
    constexpr double maximum = 35.0;
    return size > 0.0 && scale > maximum / size
        ? mathematics::Vec2{value.x / size * maximum, value.y / size * maximum}
        : value * scale;
}

} // namespace

class Application::Implementation {
public:
    Implementation(platform::Resolution resolution, bool hidden)
        : window(resolution, hidden), ui(window)
    {
        const auto status = simulation.configure(applied);
        if (const auto* error = std::get_if<core::Error>(&status)) {
            throw std::runtime_error(error->message);
        }
        record_position();
        if (!hidden) {
            SDL_SetRenderVSync(window.renderer(), 1);
        }
    }

    void report(const core::Status& status)
    {
        notice.clear();
        if (const auto* error = std::get_if<core::Error>(&status)) {
            message = error->message;
        } else {
            message.clear();
        }
    }

    void apply_settings()
    {
        auto config = projectile_preset(draft);
        if (draft_duration != 0.0) {
            config.duration = draft_duration;
        }
        config.time_scale = draft_scale;
        configure(std::move(config));
    }

    bool configure(SimulationConfig config)
    {
        if (!std::isfinite(config.timestep) || config.timestep < 0.001 || config.timestep > 1.0) {
            notice.clear();
            message = "The interactive timestep must be between 0.001 and 1 s.";
            return false;
        }
        const auto status = simulation.configure(config);
        report(status);
        if (std::holds_alternative<core::Error>(status)) {
            return false;
        }
        accumulated = 0.0;
        draft.timestep = config.timestep;
        draft_duration = config.duration.value_or(0.0);
        draft_scale = config.time_scale;
        applied = std::move(config);
        restart_trajectory();
        return true;
    }

    void file_controls()
    {
        if (!ImGui::CollapsingHeader("Files")) {
            return;
        }
        ImGui::InputText("Scene JSON", scene_path, sizeof(scene_path));
        if (ImGui::Button("Load scene")) {
            auto config = load_configuration(input_path(scene_path));
            if (const auto* error = std::get_if<core::Error>(&config)) {
                report(*error);
            } else if (configure(std::get<SimulationConfig>(std::move(config)))) {
                notice = "Scene loaded.";
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Save scene")) {
            const auto status = save_configuration(input_path(scene_path), applied);
            report(status);
            if (std::holds_alternative<std::monostate>(status)) {
                notice = "Initial scene saved.";
            }
        }
        ImGui::Separator();
        ImGui::InputText("CSV path", csv_path, sizeof(csv_path));
        if (ImGui::Button("Export measurements")) {
            const auto status = resources::export_measurements_csv(input_path(csv_path), simulation.measurements());
            report(status);
            if (std::holds_alternative<std::monostate>(status)) {
                notice = "Measurements exported.";
            }
        }
    }

    void tick(double elapsed_seconds)
    {
        if (simulation.playback() != Playback::running) {
            return;
        }
        const double timestep = applied.timestep;
        const double requested = std::clamp(elapsed_seconds, 0.0, 0.25) * applied.time_scale;
        accumulated = std::min(accumulated + requested, timestep * 250.0);
        while (simulation.playback() == Playback::running && accumulated >= timestep) {
            const auto status = simulation.step();
            if (std::holds_alternative<core::Error>(status)) {
                report(status);
                if (const auto paused = simulation.pause(); std::holds_alternative<core::Error>(paused)) {
                    report(paused);
                }
                accumulated = 0;
                return;
            }
            record_position();
            accumulated -= timestep;
        }
    }

    void playback_controls(ControlBounds* bounds)
    {
        const auto playback = simulation.playback();
        const auto label = playback == Playback::running ? "Pause" : playback == Playback::paused ? "Resume" : "Run";
        if (ImGui::Button(label, {86, 0})) {
            switch (playback) {
            case Playback::ready: report(simulation.start()); break;
            case Playback::running: report(simulation.pause()); break;
            case Playback::paused: report(simulation.resume()); break;
            }
            accumulated = 0.0;
        }
        if (bounds) {
            bounds->playback = item_bounds();
        }
        ImGui::SameLine();
        if (ImGui::Button("Reset", {86, 0})) {
            const auto status = simulation.reset();
            report(status);
            if (std::holds_alternative<std::monostate>(status)) {
                restart_trajectory();
            }
            accumulated = 0.0;
        }
        if (bounds) {
            bounds->reset = item_bounds();
        }
        ImGui::BeginDisabled(simulation.playback() == Playback::running);
        if (ImGui::Button("Single step", {178, 0})) {
            const auto status = simulation.single_step();
            report(status);
            if (std::holds_alternative<std::monostate>(status)) {
                record_position();
            }
        }
        ImGui::EndDisabled();
    }

    void settings_controls(ControlBounds* bounds)
    {
        ImGui::SetNextItemWidth(145.0f);
        if (ImGui::BeginCombo("ODE solver", solver_label(draft.method))) {
            for (const auto method : {mathematics::OdeMethod::explicit_euler,
                     mathematics::OdeMethod::semi_implicit_euler, mathematics::OdeMethod::rk4}) {
                if (ImGui::Selectable(solver_label(method), draft.method == method)) {
                    draft.method = method;
                }
            }
            ImGui::EndCombo();
        }
        input("Timestep (s)", draft.timestep, "%.4f");
        if (bounds) {
            bounds->timestep = item_bounds();
            bounds->timestep.w = 115.0f;
        }
        input("Duration (s, 0 = unlimited)", draft_duration);
        input("Time scale", draft_scale);
        if (bounds) {
            bounds->time_scale = item_bounds();
            bounds->time_scale.w = 115.0f;
        }
        input("Mass (kg)", draft.mass);
        input("Radius (m)", draft.radius);
        input("Start x (m)", draft.position.x);
        input("Start y (m)", draft.position.y);
        input("Velocity x (m/s)", draft.velocity.x);
        input("Velocity y (m/s)", draft.velocity.y);
        input("Gravity x (m/s^2)", draft.gravity.x);
        input("Gravity y (m/s^2)", draft.gravity.y);

        if (ImGui::Button("Apply settings")) {
            apply_settings();
        }
        if (bounds) {
            bounds->apply = item_bounds();
        }
        ImGui::SameLine();
        if (ImGui::Button("Defaults")) {
            draft = ProjectileSettings{};
            draft_duration = 0.0;
            draft_scale = 1.0;
            apply_settings();
        }
    }

    void camera_event(const SDL_Event& event)
    {
        if (event.type != SDL_EVENT_MOUSE_WHEEL && event.type != SDL_EVENT_MOUSE_MOTION) {
            return;
        }
        const auto viewport = scene_viewport(window.output_resolution());
        if (event.type == SDL_EVENT_MOUSE_MOTION && (event.motion.state & SDL_BUTTON_RMASK)
            && event.motion.x >= static_cast<float>(viewport.x)) {
            camera.pan(viewport, {event.motion.xrel, event.motion.yrel});
        } else if (event.type == SDL_EVENT_MOUSE_WHEEL && event.wheel.mouse_x >= static_cast<float>(viewport.x)) {
            const double direction = event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.0 : 1.0;
            camera.zoom_at(viewport, {event.wheel.mouse_x, event.wheel.mouse_y},
                std::pow(1.15, direction * event.wheel.y));
        }
    }

    void view_controls()
    {
        if (!ImGui::CollapsingHeader("View")) {
            return;
        }
        ImGui::TextUnformatted("Right drag to pan, wheel to zoom");
        ImGui::Checkbox("Trajectory", &show_trajectory);
        ImGui::Checkbox("Velocity vectors", &show_velocity);
        ImGui::Checkbox("Force vectors", &show_force);
        ImGui::Checkbox("Collision boundaries and normals", &show_contacts);
        if (ImGui::Button("Reset camera")) {
            camera = {};
        }
    }

    void draw_view(SDL_Rect viewport, const runtime::Snapshot& snapshot) const
    {
        std::vector<visualization::Arrow> arrows;
        for (const auto& body : snapshot.bodies) {
            if (body.motion != physics::Motion::dynamic_body) {
                continue;
            }
            if (show_velocity) {
                arrows.push_back({body.position, display_vector(body.velocity, 0.5), {110, 187, 255, 255}});
            }
            if (show_force) {
                arrows.push_back({body.position, display_vector(body.acceleration, body.mass * 0.25), {255, 179, 98, 255}});
            }
        }
        if (show_contacts) {
            for (const auto& impact : snapshot.impacts) {
                arrows.push_back({impact.payload.point, impact.payload.normal * 4.0, {255, 196, 96, 255}});
            }
            for (const auto& contact : snapshot.contacts) {
                arrows.push_back({contact.point, contact.normal * 4.0, {249, 111, 157, 255}});
            }
        }
        std::vector<mathematics::Vec2> trail;
        if (show_trajectory) {
            auto smooth = visualization::smooth_trajectory(trajectory);
            if (auto* points = std::get_if<std::vector<mathematics::Vec2>>(&smooth)) {
                trail = std::move(*points);
            } else {
                for (const auto& sample : trajectory) {
                    trail.push_back(sample.position);
                }
            }
        }
        visualization::draw_scene(window, viewport, shapes(snapshot), camera, {trail, arrows, show_contacts});
    }

    void restart_trajectory()
    {
        trajectory.clear();
        trajectory_body = {};
        record_position();
    }

    void record_position()
    {
        constexpr std::size_t max_samples = 240;
        const auto snapshot = simulation.snapshot();
        const auto body = std::ranges::find(snapshot->bodies, physics::Motion::dynamic_body, &runtime::BodySample::motion);
        if (body == snapshot->bodies.end()) {
            trajectory.clear();
            trajectory_body = {};
            return;
        }
        if (body->id != trajectory_body) {
            trajectory.clear();
            trajectory_body = body->id;
        }
        if (trajectory.size() == max_samples) {
            trajectory.erase(trajectory.begin());
        }
        trajectory.push_back({snapshot->measurement.time, body->position});
    }

    static const char* solver_label(mathematics::OdeMethod method)
    {
        switch (method) {
        case mathematics::OdeMethod::explicit_euler: return "Explicit Euler";
        case mathematics::OdeMethod::semi_implicit_euler: return "Semi-implicit Euler";
        case mathematics::OdeMethod::rk4: return "RK4";
        }
        return "Unknown solver";
    }

    static void input(const char* label, double& value, const char* format = "%.3f")
    {
        ImGui::SetNextItemWidth(115.0f);
        ImGui::InputDouble(label, &value, 0.0, 0.0, format);
    }

    platform::Window window;
    UiContext ui;
    Simulation simulation;
    ProjectileSettings draft;
    SimulationConfig applied = projectile_preset(draft);
    char scene_path[512] = "scene.json";
    char csv_path[512] = "measurements.csv";
    std::string notice;
    double draft_duration = 0.0;
    double draft_scale = 1.0;
    double accumulated = 0.0;
    std::string message;
    visualization::Camera camera;
    bool show_trajectory = true;
    bool show_force = false;
    bool show_velocity = false;
    bool show_contacts = false;
    int measurement_selection = 0;
    core::BodyId trajectory_body;
    std::vector<visualization::TrajectorySample> trajectory;
};

Application::Application(platform::Resolution resolution, bool hidden)
    : impl_(std::make_unique<Implementation>(resolution, hidden)) {}

Application::~Application() = default;

bool Application::poll()
{
    SDL_Event event{};
    while (impl_->window.poll(event)) {
        ImGui_ImplSDL3_ProcessEvent(&event);
        impl_->camera_event(event);
        if (impl_->window.closing(event)) {
            return false;
        }
    }
    return true;
}

SnapshotPtr Application::snapshot() const noexcept { return impl_->simulation.snapshot(); }

Playback Application::playback() const noexcept { return impl_->simulation.playback(); }

void Application::frame(double elapsed_seconds, ControlBounds* controls)
{
    impl_->tick(elapsed_seconds);
    auto& window = impl_->window;
    const auto size = window.output_resolution();
    const auto viewport = scene_viewport(size);
    const int panel_width = viewport.x;

    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({0, 0});
    ImGui::SetNextWindowSize({static_cast<float>(panel_width), static_cast<float>(size.height)});
    const auto flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
    if (ImGui::Begin("Simulation", nullptr, flags)) {
        ImGui::TextUnformatted("Simulation");
        ImGui::Separator();
        impl_->playback_controls(controls);

        const auto snapshot = impl_->simulation.snapshot();
        ImGui::Text("Time       %.3f s", snapshot->measurement.time);
        if (impl_->applied.duration && snapshot->measurement.time >= *impl_->applied.duration) {
            ImGui::TextUnformatted("Duration reached");
        }
        if (!snapshot->bodies.empty()) {
            const auto& body = snapshot->bodies.front();
            ImGui::Text("Position   (%.2f, %.2f) m", body.position.x, body.position.y);
            ImGui::Text("Velocity   (%.2f, %.2f) m/s", body.velocity.x, body.velocity.y);
        }

        ImGui::Spacing();
        ImGui::SeparatorText("Projectile preset");
        impl_->settings_controls(controls);
        impl_->file_controls();
        impl_->view_controls();
        draw_measurements(impl_->simulation.measurements(), impl_->measurement_selection);
        if (!impl_->notice.empty()) {
            ImGui::TextWrapped("%s", impl_->notice.c_str());
        }
        if (!impl_->message.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4{1.0f, 0.56f, 0.42f, 1.0f});
            ImGui::TextWrapped("%s", impl_->message.c_str());
            ImGui::PopStyleColor();
        }
    }
    ImGui::End();
    ImGui::Render();

    const auto snapshot = impl_->simulation.snapshot();
    SDL_SetRenderDrawColor(window.renderer(), 12, 22, 32, 255);
    SDL_RenderClear(window.renderer());
    impl_->draw_view(viewport, *snapshot);
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), window.renderer());
    window.present();
}

} // namespace tesract::gui
