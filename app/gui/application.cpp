#include "application.hpp"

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
            result.push_back({Shape::circle, body.position, {circle->radius, circle->radius}, dynamic});
        } else {
            const auto& box = std::get<physics::Aabb>(body.shape);
            result.push_back({Shape::box, body.position, box.half_extents, dynamic});
        }
    }
    return result;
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
            report(simulation.reset());
            accumulated = 0.0;
        }
        if (bounds) {
            bounds->reset = item_bounds();
        }
        ImGui::BeginDisabled(simulation.playback() == Playback::running);
        if (ImGui::Button("Single step", {178, 0})) {
            report(simulation.single_step());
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
};

Application::Application(platform::Resolution resolution, bool hidden)
    : impl_(std::make_unique<Implementation>(resolution, hidden)) {}

Application::~Application() = default;

bool Application::poll()
{
    SDL_Event event{};
    while (impl_->window.poll(event)) {
        ImGui_ImplSDL3_ProcessEvent(&event);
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
    const int panel_width = std::clamp(size.width / 3, 260, 360);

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
    visualization::draw_scene(window, {panel_width, 0, size.width - panel_width, size.height}, shapes(*snapshot));
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), window.renderer());
    window.present();
}

} // namespace tesract::gui
