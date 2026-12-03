#pragma once

#include <tesract/platform/window.hpp>
#include <tesract/simulation.hpp>

#include <memory>

namespace tesract::gui {

struct ControlBounds {
    SDL_FRect timestep{};
    SDL_FRect time_scale{};
    SDL_FRect apply{};
    SDL_FRect playback{};
    SDL_FRect reset{};
};

class Application {
public:
    explicit Application(platform::Resolution resolution, bool hidden = false);
    ~Application();

    [[nodiscard]] bool poll();
    void frame(double elapsed_seconds, ControlBounds* controls = nullptr);
    [[nodiscard]] SnapshotPtr snapshot() const noexcept;
    [[nodiscard]] Playback playback() const noexcept;

private:
    class Implementation;
    std::unique_ptr<Implementation> impl_;
};

} // namespace tesract::gui
