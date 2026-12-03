#include "../check.hpp"

#include <tesract/visualization/scene_view.hpp>

#include <array>
#include <memory>

namespace {

void check_pixel(SDL_Renderer* renderer, SDL_Rect location, std::array<Uint8, 3> expected)
{
    const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixel{
        SDL_RenderReadPixels(renderer, &location), SDL_DestroySurface};
    Uint8 red{}, green{}, blue{}, alpha{};
    check(pixel != nullptr && SDL_ReadSurfacePixel(pixel.get(), 0, 0, &red, &green, &blue, &alpha)
            && std::array{red, green, blue} == expected,
        "The scene renderer draws the expected body color at its projected center");
}

} // namespace

int main()
{
    using namespace tesract::visualization;
    tesract::platform::Window window({300, 240}, true);
    const std::array primitives{
        Primitive{Shape::circle, {25, 55}, {5, 5}, true},
        Primitive{Shape::box, {50, 55}, {5, 5}, false},
    };
    draw_scene(window, {0, 0, 300, 240}, primitives);
    check_pixel(window.renderer(), {150, 120, 1, 1}, {68, 212, 183});
    check_pixel(window.renderer(), {191, 120, 1, 1}, {115, 133, 153});
}
