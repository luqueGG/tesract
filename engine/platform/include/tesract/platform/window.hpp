#pragma once

#include <SDL3/SDL.h>

#include <memory>

namespace tesract::platform {

struct Resolution {
    int width = 1100;
    int height = 720;
};

class Window {
public:
    explicit Window(Resolution resolution, bool hidden = false);

    [[nodiscard]] SDL_Window* handle() const noexcept { return window_.get(); }
    [[nodiscard]] SDL_Renderer* renderer() const noexcept { return renderer_.get(); }
    [[nodiscard]] Resolution output_resolution() const;
    [[nodiscard]] bool poll(SDL_Event& event) const noexcept;
    [[nodiscard]] bool closing(const SDL_Event& event) const noexcept;
    void present() const;

private:
    struct Video {
        Video();
        ~Video();
        Video(const Video&) = delete;
        Video& operator=(const Video&) = delete;
    } video_;

    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window_{nullptr, SDL_DestroyWindow};
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer_{nullptr, SDL_DestroyRenderer};
};

} // namespace tesract::platform
