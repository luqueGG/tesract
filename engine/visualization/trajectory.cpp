#include <tesract/visualization/scene_view.hpp>

#include <tesract/mathematics/interpolation.hpp>

#include <cmath>

namespace tesract::visualization {

core::Result<std::vector<mathematics::Vec2>> smooth_trajectory(std::span<const TrajectorySample> samples)
{
    using mathematics::Knot;
    using mathematics::NaturalCubicSpline;
    using mathematics::SplineSample;
    using mathematics::Vec2;
    if (samples.size() < 2) {
        return std::vector<Vec2>{};
    }
    std::vector<Knot> x;
    std::vector<Knot> y;
    x.reserve(samples.size());
    y.reserve(samples.size());
    for (const auto& sample : samples) {
        x.push_back({sample.time, sample.position.x});
        y.push_back({sample.time, sample.position.y});
    }
    auto fitted_x = NaturalCubicSpline::fit(x);
    auto fitted_y = NaturalCubicSpline::fit(y);
    if (const auto* error = std::get_if<core::Error>(&fitted_x)) {
        return *error;
    }
    if (const auto* error = std::get_if<core::Error>(&fitted_y)) {
        return *error;
    }
    const auto& curve_x = std::get<NaturalCubicSpline>(fitted_x);
    const auto& curve_y = std::get<NaturalCubicSpline>(fitted_y);
    constexpr int segments_per_step = 4;
    std::vector<Vec2> points;
    points.reserve((samples.size() - 1) * segments_per_step + 1);
    for (std::size_t i = 0; i + 1 < samples.size(); ++i) {
        for (int j = 0; j < segments_per_step; ++j) {
            const double time = std::lerp(samples[i].time, samples[i + 1].time, j / double(segments_per_step));
            const auto a = curve_x.sample(time);
            const auto b = curve_y.sample(time);
            if (const auto* error = std::get_if<core::Error>(&a)) {
                return *error;
            }
            if (const auto* error = std::get_if<core::Error>(&b)) {
                return *error;
            }
            points.push_back({std::get<SplineSample>(a).value, std::get<SplineSample>(b).value});
        }
    }
    points.push_back(samples.back().position);
    return points;
}

} // namespace tesract::visualization
