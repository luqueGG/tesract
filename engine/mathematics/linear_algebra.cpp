#include <tesract/mathematics/linear_algebra.hpp>

#include <cmath>

namespace tesract::mathematics {

double length(Vec2 vector) noexcept
{
    return std::hypot(vector.x, vector.y);
}

Transform2 Transform2::rotation(double radians) noexcept
{
    const double cosine = std::cos(radians);
    const double sine = std::sin(radians);
    return {{cosine, -sine, sine, cosine}, {}};
}

} // namespace tesract::mathematics
