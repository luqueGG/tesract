#pragma once

#include <tesract/mathematics/linear_algebra.hpp>
#include <tesract/platform/window.hpp>

#include <span>

namespace tesract::visualization {

enum class Shape { circle, box };

struct Primitive {
    Shape shape;
    mathematics::Vec2 position;
    mathematics::Vec2 half_extents;
    bool dynamic;
};

void draw_scene(const platform::Window& window, SDL_Rect viewport, std::span<const Primitive> shapes);

} // namespace tesract::visualization
