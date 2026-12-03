#include "application.hpp"

#include <tesract/projectile.hpp>
#include <tesract/visualization/scene_view.hpp>

#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>
#include <imgui.h>

#include <algorithm>
#include <stdexcept>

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

    platform::Window window;
    UiContext ui;
    Simulation simulation;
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

void Application::frame()
{
    auto& window = impl_->window;
    const auto size = window.output_resolution();
    const int panel_width = std::clamp(size.width / 3, 260, 360);
    const auto snapshot = impl_->simulation.snapshot();

    SDL_SetRenderDrawColor(window.renderer(), 12, 22, 32, 255);
    SDL_RenderClear(window.renderer());
    visualization::draw_scene(window, {panel_width, 0, size.width - panel_width, size.height}, shapes(*snapshot));

    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({0, 0});
    ImGui::SetNextWindowSize({static_cast<float>(panel_width), static_cast<float>(size.height)});
    const auto flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
    if (ImGui::Begin("Simulation", nullptr, flags)) {
        ImGui::TextUnformatted("Projectile motion");
        ImGui::Separator();
        ImGui::Text("Time   %.3f s", snapshot->measurement.time);
        ImGui::Text("Bodies %zu", snapshot->bodies.size());
    }
    ImGui::End();
    ImGui::Render();
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), window.renderer());
    window.present();
}

} // namespace tesract::gui
