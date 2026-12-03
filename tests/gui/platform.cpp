#include "../check.hpp"

#include <tesract/platform/window.hpp>

#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>
#include <imgui.h>

int main()
{
    using tesract::platform::Window;

    Window window({900, 600}, true);
    const auto resolution = window.output_resolution();
    check(resolution.width == 900 && resolution.height == 600, "The window uses the requested resolution");
    check(SDL_GetVersion() == SDL_VERSIONNUM(3, 4, 22), "SDL runtime matches the pinned version");

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    check(ImGui_ImplSDL3_InitForSDLRenderer(window.handle(), window.renderer()),
        "The Dear ImGui SDL3 platform backend initializes");
    check(ImGui_ImplSDLRenderer3_Init(window.renderer()), "The Dear ImGui SDL renderer backend initializes");
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    ImGui::Begin("Compatibility");
    ImGui::TextUnformatted("TescRacT");
    ImGui::End();
    ImGui::Render();
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), window.renderer());
    window.present();

    SDL_Event quit{};
    quit.type = SDL_EVENT_QUIT;
    check(SDL_PushEvent(&quit), "SDL accepts an input event");
    SDL_Event event{};
    bool closed = false;
    while (window.poll(event)) {
        ImGui_ImplSDL3_ProcessEvent(&event);
        closed = closed || window.closing(event);
    }
    check(closed, "The platform dispatches quit events");
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}
