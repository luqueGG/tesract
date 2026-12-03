#include <tesract/visualization/scene_view.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace tesract::visualization {
namespace {

using mathematics::Vec2;

double scale(SDL_Rect viewport, double zoom)
{
    return std::min(viewport.w / 90.0, viewport.h / 145.0) * zoom;
}

Vec2 center(SDL_Rect viewport)
{
    return {viewport.x + viewport.w / 2.0, viewport.y + viewport.h / 2.0};
}

void line(SDL_Renderer* renderer, Vec2 from, Vec2 to)
{
    const auto screen = [](Vec2 point) {
        return std::abs(point.x) < 1e7 && std::abs(point.y) < 1e7;
    };
    if (screen(from) && screen(to)) {
        SDL_RenderLine(renderer, static_cast<float>(from.x), static_cast<float>(from.y),
            static_cast<float>(to.x), static_cast<float>(to.y));
    }
}

void fill_circle(SDL_Renderer* renderer, Vec2 point, double radius, SDL_Rect viewport)
{
    const double first = std::max<double>(viewport.y, point.y - radius);
    const double last = std::min<double>(viewport.y + viewport.h - 1, point.y + radius);
    if (first > last) {
        return;
    }
    for (int row = static_cast<int>(std::ceil(first)); row <= static_cast<int>(std::floor(last)); ++row) {
        const double fraction = (row - point.y) / radius;
        const double half_width = radius * std::sqrt(std::max(0.0, 1.0 - fraction * fraction));
        const auto left = std::max<double>(viewport.x, point.x - half_width);
        const auto right = std::min<double>(viewport.x + viewport.w - 1, point.x + half_width);
        if (left <= right) {
            line(renderer, {left, static_cast<double>(row)}, {right, static_cast<double>(row)});
        }
    }
}

void outline(SDL_Renderer* renderer, Shape shape, Vec2 point, double width, double height)
{
    SDL_SetRenderDrawColor(renderer, 215, 230, 245, 255);
    if (shape == Shape::box) {
        const Vec2 a{point.x - width, point.y - height};
        const Vec2 b{point.x + width, point.y - height};
        const Vec2 c{point.x + width, point.y + height};
        const Vec2 d{point.x - width, point.y + height};
        line(renderer, a, b);
        line(renderer, b, c);
        line(renderer, c, d);
        line(renderer, d, a);
        return;
    }
    Vec2 previous = point + Vec2{width, 0};
    for (int i = 1; i <= 32; ++i) {
        const double angle = i * (2.0 * std::numbers::pi / 32.0);
        const auto next = point + Vec2{std::cos(angle) * width, std::sin(angle) * width};
        line(renderer, previous, next);
        previous = next;
    }
}

void draw_arrow(SDL_Renderer* renderer, Vec2 from, Vec2 to, SDL_Color color)
{
    const auto delta = to - from;
    const auto length = mathematics::length(delta);
    if (!std::isfinite(length) || length <= 1.0) {
        return;
    }
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    line(renderer, from, to);
    const auto direction = delta * (1.0 / length);
    const auto head = std::min(9.0, length * 0.35);
    const auto base = to - direction * head;
    const Vec2 wing{-direction.y * (head * 0.45), direction.x * (head * 0.45)};
    line(renderer, to, base + wing);
    line(renderer, to, base - wing);
}

} // namespace

Vec2 Camera::project(SDL_Rect viewport, Vec2 world) const
{
    const auto offset = world - this->center;
    const auto pixel_size = scale(viewport, zoom);
    return visualization::center(viewport) + Vec2{offset.x, -offset.y} * pixel_size;
}

void Camera::pan(SDL_Rect viewport, Vec2 drag)
{
    const auto pixel_size = scale(viewport, zoom);
    if (pixel_size > 0.0) {
        center = center + Vec2{-drag.x, drag.y} * (1.0 / pixel_size);
    }
}

void Camera::zoom_at(SDL_Rect viewport, Vec2 screen, double factor)
{
    const double before = scale(viewport, zoom);
    if (before <= 0.0 || !std::isfinite(factor) || factor <= 0.0) {
        return;
    }
    zoom = std::clamp(zoom * factor, 0.1, 8.0);
    const double after = scale(viewport, zoom);
    const auto offset = screen - visualization::center(viewport);
    center = center + Vec2{offset.x, -offset.y} * (1.0 / before - 1.0 / after);
}

void draw_scene(const platform::Window& window, SDL_Rect viewport, std::span<const Primitive> shapes,
    const Camera& camera, Overlay overlay)
{
    if (viewport.w <= 0 || viewport.h <= 0) {
        return;
    }
    auto* renderer = window.renderer();
    const SDL_FRect bounds{static_cast<float>(viewport.x), static_cast<float>(viewport.y),
        static_cast<float>(viewport.w), static_cast<float>(viewport.h)};
    const auto project = [&](Vec2 point) { return camera.project(viewport, point); };
    const auto pixel_size = scale(viewport, camera.zoom);
    const auto origin = project({});
    const double right_edge = bounds.x + bounds.w;
    const double bottom_edge = bounds.y + bounds.h;

    SDL_SetRenderClipRect(renderer, &viewport);
    SDL_SetRenderDrawColor(renderer, 12, 22, 32, 255);
    SDL_RenderFillRect(renderer, &bounds);
    const double grid = 10.0 * pixel_size;
    if (grid >= 10.0) {
        SDL_SetRenderDrawColor(renderer, 28, 43, 58, 255);
        for (double x = bounds.x + std::fmod(origin.x - bounds.x, grid); x < right_edge; x += grid) {
            line(renderer, {x, bounds.y}, {x, bottom_edge});
        }
        for (double y = bounds.y + std::fmod(origin.y - bounds.y, grid); y < bottom_edge; y += grid) {
            line(renderer, {bounds.x, y}, {right_edge, y});
        }
    }
    SDL_SetRenderDrawColor(renderer, 65, 87, 105, 255);
    line(renderer, {origin.x, bounds.y}, {origin.x, bottom_edge});
    line(renderer, {bounds.x, origin.y}, {right_edge, origin.y});

    SDL_SetRenderDrawColor(renderer, 104, 169, 245, 255);
    for (std::size_t i = 1; i < overlay.trajectory.size(); ++i) {
        line(renderer, project(overlay.trajectory[i - 1]), project(overlay.trajectory[i]));
    }

    for (const auto& shape : shapes) {
        const auto point = project(shape.position);
        const double world_width = shape.half_extents.x * pixel_size;
        const double world_height = shape.half_extents.y * pixel_size;
        const double width = std::max(3.0, world_width);
        const double height = std::max(3.0, world_height);
        const double left = std::max<double>(bounds.x, point.x - width);
        const double top = std::max<double>(bounds.y, point.y - height);
        const double right = std::min(right_edge, point.x + width);
        const double bottom = std::min(bottom_edge, point.y + height);
        if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(width) || !std::isfinite(height)
            || left >= right || top >= bottom) {
            continue;
        }
        if (shape.dynamic) {
            SDL_SetRenderDrawColor(renderer, 68, 212, 183, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 115, 133, 153, 255);
        }
        if (shape.shape == Shape::circle) {
            fill_circle(renderer, point, width, viewport);
            if (shape.angle != 0.0) {
                SDL_SetRenderDrawColor(renderer, 10, 40, 42, 255);
                const Vec2 rotation{std::cos(shape.angle) * width, -std::sin(shape.angle) * width};
                line(renderer, point, point + rotation);
            }
        } else {
            const SDL_FRect rect{static_cast<float>(left), static_cast<float>(top),
                static_cast<float>(right - left), static_cast<float>(bottom - top)};
            SDL_RenderFillRect(renderer, &rect);
        }
        if (overlay.boundaries) {
            outline(renderer, shape.shape, point, world_width, world_height);
        }
    }
    for (const auto& arrow : overlay.arrows) {
        draw_arrow(renderer, project(arrow.start), project(arrow.start + arrow.offset), arrow.color);
    }
    SDL_SetRenderClipRect(renderer, nullptr);
}

} // namespace tesract::visualization
