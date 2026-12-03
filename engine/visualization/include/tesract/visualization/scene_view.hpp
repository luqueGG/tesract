#pragma once

#include <tesract/core/error.hpp>
#include <tesract/mathematics/linear_algebra.hpp>
#include <tesract/platform/window.hpp>

#include <span>
#include <vector>

namespace tesract::visualization {

enum class Shape { circle, box };

struct Primitive {
    Shape shape;
    mathematics::Vec2 position;
    mathematics::Vec2 half_extents;
    bool dynamic;
    double angle = 0.0;
};

struct Camera {
    mathematics::Vec2 center{25.0, 55.0};
    double zoom = 1.0;

    [[nodiscard]] mathematics::Vec2 project(SDL_Rect viewport, mathematics::Vec2 world) const;
    void pan(SDL_Rect viewport, mathematics::Vec2 drag);
    void zoom_at(SDL_Rect viewport, mathematics::Vec2 screen, double factor);
};

struct Arrow {
    mathematics::Vec2 start;
    mathematics::Vec2 offset;
    SDL_Color color;
};

struct Overlay {
    std::span<const mathematics::Vec2> trajectory{};
    std::span<const Arrow> arrows{};
    bool boundaries = false;
};

struct TrajectorySample {
    double time;
    mathematics::Vec2 position;
};

[[nodiscard]] core::Result<std::vector<mathematics::Vec2>> smooth_trajectory(
    std::span<const TrajectorySample> samples);

void draw_scene(const platform::Window& window, SDL_Rect viewport, std::span<const Primitive> shapes,
    const Camera& camera = {}, Overlay overlay = {});

} // namespace tesract::visualization
