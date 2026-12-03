#include "application.hpp"

#include <tesract/projectile.hpp>
#include <tesract/visualization/scene_view.hpp>

#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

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
        const auto status = simulation.configure(projectile_preset());
        if (const auto* error = std::get_if<core::Error>(&status)) {
            throw std::runtime_error(error->message);
        }
        if (!hidden) {
            SDL_SetRenderVSync(window.renderer(), 1);
        }
    }

    void report(const core::Status& status)
    {
        if (const auto* error = std::get_if<core::Error>(&status)) {
            message = error->message;
        } else {
            message.clear();
        }
    }

    void apply_settings()
    {
        if (!std::isfinite(draft.timestep) || draft.timestep < 0.001 || draft.timestep > 1.0) {
            message = "Enter a timestep from 0.001 to 1 s.";
            return;
        }
        const auto status = simulation.configure(projectile_preset(draft));
        report(status);
        if (std::holds_alternative<std::monostate>(status)) {
            timestep = draft.timestep;
            accumulated = 0.0;
        }
    }

    void tick(double elapsed_seconds)
    {
        if (simulation.playback() != Playback::running) {
            return;
        }
        accumulated += std::clamp(elapsed_seconds, 0.0, 0.25);
        while (accumulated >= timestep) {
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
    double timestep = draft.timestep;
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
        ImGui::TextUnformatted("Projectile motion");
        ImGui::Separator();
        impl_->playback_controls(controls);

        const auto snapshot = impl_->simulation.snapshot();
        const auto& projectile = snapshot->bodies.front();
        ImGui::Text("Time       %.3f s", snapshot->measurement.time);
        ImGui::Text("Position   (%.2f, %.2f) m", projectile.position.x, projectile.position.y);
        ImGui::Text("Velocity   (%.2f, %.2f) m/s", projectile.velocity.x, projectile.velocity.y);

        ImGui::Spacing();
        ImGui::SeparatorText("Initial conditions");
        impl_->settings_controls(controls);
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
