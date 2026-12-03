#include "../check.hpp"

#include <tesract/visualization/scene_view.hpp>

#include <array>
#include <cmath>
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

    const SDL_Rect viewport{0, 0, 300, 240};
    Camera camera;
    using tesract::mathematics::Vec2;
    const Vec2 tracked{25, 55};
    const auto before = camera.project(viewport, tracked);
    camera.pan(viewport, {10, -20});
    const auto dragged = camera.project(viewport, tracked);
    check(tesract::mathematics::length(dragged - (before + Vec2{10, -20})) < 1e-12,
        "Camera pan follows the pointer in screen space");
    camera.zoom_at(viewport, dragged, 2.0);
    check(camera.zoom == 2.0
            && tesract::mathematics::length(camera.project(viewport, tracked) - dragged) < 1e-12,
        "Zoom preserves the world position under the pointer");

    const std::array samples{TrajectorySample{0, {-1, 0}}, TrajectorySample{0.4, {3, 5}},
        TrajectorySample{1.7, {8, 1}}};
    const auto spline = std::get<std::vector<Vec2>>(smooth_trajectory(samples));
    check(spline.size() == 9 && spline[0] == samples[0].position && spline[4] == samples[1].position
            && spline.back() == samples.back().position && spline[2].y != 2.5,
        "A natural spline reconstructs both coordinates at nonuniform time samples");

    const std::array arrows{Arrow{{25, 50}, {10, 0}, {251, 114, 143, 255}}};
    draw_scene(window, viewport, {}, {}, {.arrows = arrows});
    check_pixel(window.renderer(), {155, 128, 1, 1}, {251, 114, 143});
}
