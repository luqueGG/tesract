#include <tesract/platform/window.hpp>

#include <stdexcept>
#include <string>

namespace tesract::platform {
namespace {

std::runtime_error failure(const char* operation)
{
    return std::runtime_error(std::string(operation) + ": " + SDL_GetError());
}

} // namespace

Window::Video::Video()
{
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        throw failure("Initialize SDL video");
    }
}

Window::Video::~Video()
{
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

Window::Window(Resolution resolution, bool hidden)
{
    if (resolution.width <= 0 || resolution.height <= 0) {
        throw std::invalid_argument("Window resolution must be positive");
    }
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;
    if (hidden) {
        flags |= SDL_WINDOW_HIDDEN;
    }
    window_.reset(SDL_CreateWindow("TescRacT | 2D Physics Laboratory", resolution.width, resolution.height, flags));
    if (!window_) {
        throw failure("Create the TescRacT window");
    }
    renderer_.reset(SDL_CreateRenderer(window_.get(), hidden ? "software" : nullptr));
    if (!renderer_) {
        throw failure("Create the SDL renderer");
    }
}

Resolution Window::output_resolution() const
{
    Resolution result;
    if (!SDL_GetCurrentRenderOutputSize(renderer_.get(), &result.width, &result.height)) {
        throw failure("Read renderer output resolution");
    }
    return result;
}

bool Window::poll(SDL_Event& event) const noexcept
{
    return SDL_PollEvent(&event);
}

bool Window::closing(const SDL_Event& event) const noexcept
{
    return event.type == SDL_EVENT_QUIT
        || (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(handle()));
}

void Window::present() const
{
    if (!SDL_RenderPresent(renderer_.get())) {
        throw failure("Present frame");
    }
}

} // namespace tesract::platform
