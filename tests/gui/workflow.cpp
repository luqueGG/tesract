#include "../check.hpp"

#include "application.hpp"
#include <imgui.h>

#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>

namespace {

using tesract::gui::Application;

double click(Application& application, SDL_FRect widget)
{
    check(widget.w > 0.0f && widget.h > 0.0f, "The control is drawn");
    auto& io = ImGui::GetIO();
    io.AddMousePosEvent(widget.x + widget.w * 0.5f, widget.y + widget.h * 0.5f);
    application.frame(0.0);
    io.AddMouseButtonEvent(0, true);
    application.frame(0.0);
    const auto clicked = std::chrono::steady_clock::now();
    io.AddMouseButtonEvent(0, false);
    application.frame(0.0);
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - clicked).count();
}

void enter_number(Application& application, SDL_FRect widget, const char* value)
{
    click(application, widget);
    auto& io = ImGui::GetIO();
    io.AddKeyEvent(ImGuiMod_Ctrl, true);
    io.AddKeyEvent(ImGuiKey_A, true);
    application.frame(0.0);
    io.AddKeyEvent(ImGuiKey_A, false);
    io.AddKeyEvent(ImGuiMod_Ctrl, false);
    application.frame(0.0);
    io.AddInputCharactersUTF8(value);
    application.frame(0.0);
    io.AddKeyEvent(ImGuiKey_Enter, true);
    application.frame(0.0);
    io.AddKeyEvent(ImGuiKey_Enter, false);
    application.frame(0.0);
}

void record(const char* action, double milliseconds)
{
    std::cout << action << ' ' << std::fixed << std::setprecision(3) << milliseconds << " ms\n";
    check(milliseconds <= 100.0, "QA-09 each control responds within 100 ms");
}

} // namespace

int main()
{
    using namespace tesract;

    Application application({1100, 720}, true);
    ImGui::GetIO().AddFocusEvent(true);
    gui::ControlBounds controls{};
    application.frame(0.0, &controls);
    application.frame(0.0, &controls);

    enter_number(application, controls.timestep, "0.0200");
    const auto before_apply = application.snapshot();
    record("Apply", click(application, controls.apply));
    const auto configured = application.snapshot();
    check(configured != before_apply && configured->measurement.time == 0.0,
        "Apply configures the projectile from the GUI");

    record("Run", click(application, controls.playback));
    check(application.playback() == Playback::running, "Run starts the configured preset");
    application.frame(0.01);
    check(application.snapshot() == configured, "The first half-timestep does not advance");
    application.frame(0.01);
    const auto advanced = application.snapshot();
    check(std::abs(advanced->measurement.time - 0.02) < 1e-12
            && advanced->bodies.front().position.x > configured->bodies.front().position.x,
        "Two independent frames advance exactly one step with the timestep edited in the GUI");

    record("Pause", click(application, controls.playback));
    application.frame(0.1);
    check(application.playback() == Playback::paused && application.snapshot() == advanced,
        "Pause freezes the state while frames continue");

    record("Reset", click(application, controls.reset));
    check(application.playback() == Playback::ready && application.snapshot() == configured,
        "Reset restores the configured position, velocity and clock");

    enter_number(application, controls.time_scale, "2.0");
    click(application, controls.apply);
    click(application, controls.playback);
    application.frame(0.01);
    check(std::abs(application.snapshot()->measurement.time - 0.02) < 1e-12,
        "A double time scale advances one 0.02 s step in a 0.01 s frame without changing the timestep");
}
