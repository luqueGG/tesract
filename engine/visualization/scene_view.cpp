#include <tesract/visualization/scene_view.hpp>

#include <algorithm>
#include <cmath>

namespace tesract::visualization {
namespace {

void fill_circle(SDL_Renderer* renderer, float x, float y, double radius, SDL_Rect viewport)
{
    const double first = std::max<double>(viewport.y, y - radius);
    const double last = std::min<double>(viewport.y + viewport.h - 1, y + radius);
    if (first > last) {
        return;
    }
    for (int row = static_cast<int>(std::ceil(first)); row <= static_cast<int>(std::floor(last)); ++row) {
        const double fraction = (row - y) / radius;
        const double half_width = radius * std::sqrt(std::max(0.0, 1.0 - fraction * fraction));
        const auto left = static_cast<float>(std::max<double>(viewport.x, x - half_width));
        const auto right = static_cast<float>(std::min<double>(viewport.x + viewport.w - 1, x + half_width));
        if (left <= right) {
            SDL_RenderLine(renderer, left, static_cast<float>(row), right, static_cast<float>(row));
        }
    }
}

} // namespace

void draw_scene(const platform::Window& window, SDL_Rect viewport, std::span<const Primitive> shapes)
{
    if (viewport.w <= 0 || viewport.h <= 0) {
        return;
    }
    auto* renderer = window.renderer();
    const SDL_FRect bounds{static_cast<float>(viewport.x), static_cast<float>(viewport.y),
        static_cast<float>(viewport.w), static_cast<float>(viewport.h)};
    const auto scale = std::min(bounds.w / 90.0, bounds.h / 145.0);
    const auto origin_x = bounds.x + bounds.w / 2.0 - 25.0 * scale;
    const auto origin_y = bounds.y + bounds.h / 2.0 + 55.0 * scale;

    SDL_SetRenderClipRect(renderer, &viewport);
    SDL_SetRenderDrawColor(renderer, 12, 22, 32, 255);
    SDL_RenderFillRect(renderer, &bounds);
    const double grid = 10.0 * scale;
    if (grid >= 10.0) {
        SDL_SetRenderDrawColor(renderer, 28, 43, 58, 255);
        for (double x = bounds.x + std::fmod(origin_x - bounds.x, grid); x < bounds.x + bounds.w; x += grid) {
            SDL_RenderLine(renderer, static_cast<float>(x), bounds.y, static_cast<float>(x), bounds.y + bounds.h);
        }
        for (double y = bounds.y + std::fmod(origin_y - bounds.y, grid); y < bounds.y + bounds.h; y += grid) {
            SDL_RenderLine(renderer, bounds.x, static_cast<float>(y), bounds.x + bounds.w, static_cast<float>(y));
        }
    }
    SDL_SetRenderDrawColor(renderer, 65, 87, 105, 255);
    SDL_RenderLine(renderer, static_cast<float>(origin_x), bounds.y, static_cast<float>(origin_x), bounds.y + bounds.h);
    SDL_RenderLine(renderer, bounds.x, static_cast<float>(origin_y), bounds.x + bounds.w, static_cast<float>(origin_y));

    for (const auto& shape : shapes) {
        const double x = origin_x + shape.position.x * scale;
        const double y = origin_y - shape.position.y * scale;
        const double width = std::max(3.0, shape.half_extents.x * scale);
        const double height = std::max(3.0, shape.half_extents.y * scale);
        const double left = std::max<double>(bounds.x, x - width);
        const double top = std::max<double>(bounds.y, y - height);
        const double right = std::min<double>(bounds.x + bounds.w, x + width);
        const double bottom = std::min<double>(bounds.y + bounds.h, y + height);
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(width) || !std::isfinite(height)
            || left >= right || top >= bottom) {
            continue;
        }
        if (shape.dynamic) {
            SDL_SetRenderDrawColor(renderer, 68, 212, 183, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 115, 133, 153, 255);
        }
        if (shape.shape == Shape::circle) {
            fill_circle(renderer, static_cast<float>(x), static_cast<float>(y), width, viewport);
        } else {
            const SDL_FRect rect{static_cast<float>(left), static_cast<float>(top),
                static_cast<float>(right - left), static_cast<float>(bottom - top)};
            SDL_RenderFillRect(renderer, &rect);
        }
    }
    SDL_SetRenderClipRect(renderer, nullptr);
}

} // namespace tesract::visualization
