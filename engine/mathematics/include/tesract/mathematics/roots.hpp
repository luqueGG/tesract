#pragma once

#include <tesract/core/error.hpp>
#include <tesract/mathematics/scalar_function.hpp>

#include <cstddef>

namespace tesract::mathematics {

struct Root {
    double value;
    double residual;
    std::size_t iterations;
};

struct BisectionOptions {
    double x_tolerance = 1e-8;
    std::size_t max_iterations = 100;
};

struct NewtonOptions {
    double residual_tolerance = 1e-10;
    std::size_t max_iterations = 100;
};

// Accepts an exact root or a bracket midpoint within x_tolerance of both endpoints.
// A continuous function and a sign-changing bracket give the position error bound.
[[nodiscard]] core::Result<Root> bisection(const ScalarFunction& function,
    double lower, double upper, BisectionOptions options = {});

// Uses a sign-changing bracket and downweights a repeatedly retained endpoint.
[[nodiscard]] core::Result<Root> illinois(const ScalarFunction& function,
    double lower, double upper, BisectionOptions options = {});

// Accepts an iterate when the absolute residual is at most residual_tolerance.
// Exceptions from the supplied functions propagate to the caller.
[[nodiscard]] core::Result<Root> newton_raphson(const ScalarFunction& function,
    const ScalarFunction& derivative, double initial, NewtonOptions options = {});

} // namespace tesract::mathematics
