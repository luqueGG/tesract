#include "../check.hpp"

#include <tesract/mathematics/linear_algebra.hpp>

#include <cmath>
#include <numbers>

int main()
{
    using namespace tesract::mathematics;

    constexpr Vec2 u{3.0, 4.0};
    constexpr Vec2 v{2.0, -1.0};
    static_assert(u + v == Vec2{5.0, 3.0});
    static_assert(u - v == Vec2{1.0, 5.0});
    static_assert(u * 2.0 == Vec2{6.0, 8.0});
    static_assert(dot(u, v) == 2.0);
    static_assert(cross(u, v) == -11.0);
    check(length(u) == 5.0, "Vector length uses the Euclidean norm");
    check(std::isfinite(length({1e300, 1e300})), "Vector length handles large finite components");

    constexpr Mat2 matrix{1.0, 2.0, 3.0, 4.0};
    static_assert(matrix * u == Vec2{11.0, 25.0});
    static_assert(matrix * matrix == Mat2{7.0, 10.0, 15.0, 22.0});
    static_assert(matrix * Mat2{} == matrix);
    static_assert(matrix.transposed() == Mat2{1.0, 3.0, 2.0, 4.0});
    static_assert(matrix.determinant() == -2.0);

    constexpr Transform2 translate{Mat2{}, {1.0, 2.0}};
    constexpr Transform2 scale{{2.0, 0.0, 0.0, 3.0}, {}};
    static_assert(translate.transform_vector(u) == u);
    static_assert(translate.transform_point(u) == Vec2{4.0, 6.0});
    static_assert((translate * scale).transform_point(u) == Vec2{7.0, 14.0});
    static_assert((scale * translate).transform_point(u) == Vec2{8.0, 18.0});

    const Vec2 rotated = Transform2::rotation(std::numbers::pi / 2.0).transform_point({1.0, 0.0});
    check(std::abs(rotated.x) < 1e-14 && std::abs(rotated.y - 1.0) < 1e-14,
        "A positive quarter turn rotates the x-axis toward the y-axis");
}
