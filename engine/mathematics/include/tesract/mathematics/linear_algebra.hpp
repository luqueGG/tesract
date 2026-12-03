#pragma once

namespace tesract::mathematics {

struct Vec2 {
    double x = 0.0;
    double y = 0.0;

    constexpr bool operator==(const Vec2&) const noexcept = default;
};

[[nodiscard]] constexpr Vec2 operator+(Vec2 left, Vec2 right) noexcept
{
    return {left.x + right.x, left.y + right.y};
}

[[nodiscard]] constexpr Vec2 operator-(Vec2 left, Vec2 right) noexcept
{
    return {left.x - right.x, left.y - right.y};
}

[[nodiscard]] constexpr Vec2 operator*(Vec2 vector, double scalar) noexcept
{
    return {vector.x * scalar, vector.y * scalar};
}

[[nodiscard]] constexpr double dot(Vec2 left, Vec2 right) noexcept
{
    return left.x * right.x + left.y * right.y;
}

[[nodiscard]] constexpr double cross(Vec2 left, Vec2 right) noexcept
{
    return left.x * right.y - left.y * right.x;
}

[[nodiscard]] double length(Vec2 vector) noexcept;

struct Mat2 {
    double m00 = 1.0;
    double m01 = 0.0;
    double m10 = 0.0;
    double m11 = 1.0;

    constexpr bool operator==(const Mat2&) const noexcept = default;

    [[nodiscard]] constexpr double determinant() const noexcept
    {
        return m00 * m11 - m01 * m10;
    }

    [[nodiscard]] constexpr Mat2 transposed() const noexcept
    {
        return {m00, m10, m01, m11};
    }
};

[[nodiscard]] constexpr Vec2 operator*(Mat2 matrix, Vec2 vector) noexcept
{
    return {
        matrix.m00 * vector.x + matrix.m01 * vector.y,
        matrix.m10 * vector.x + matrix.m11 * vector.y,
    };
}

[[nodiscard]] constexpr Mat2 operator*(Mat2 left, Mat2 right) noexcept
{
    return {
        left.m00 * right.m00 + left.m01 * right.m10,
        left.m00 * right.m01 + left.m01 * right.m11,
        left.m10 * right.m00 + left.m11 * right.m10,
        left.m10 * right.m01 + left.m11 * right.m11,
    };
}

struct Transform2 {
    Mat2 linear;
    Vec2 translation;

    [[nodiscard]] static Transform2 rotation(double radians) noexcept;

    [[nodiscard]] constexpr Vec2 transform_vector(Vec2 vector) const noexcept
    {
        return linear * vector;
    }

    [[nodiscard]] constexpr Vec2 transform_point(Vec2 point) const noexcept
    {
        return transform_vector(point) + translation;
    }
};

// Composition applies the inner transform first.
[[nodiscard]] constexpr Transform2 operator*(Transform2 outer, Transform2 inner) noexcept
{
    return {outer.linear * inner.linear, outer.transform_point(inner.translation)};
}

} // namespace tesract::mathematics
