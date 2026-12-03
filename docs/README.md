# TescRacT — Numerical Methods Laboratory

Numerical Methods · EPIS-UNSA · 2026-B · Group C

## Team Members

| Name | Role in the lab |
|---|---|
| Fernando Gerson Luque Guevara | ADR writer, diagram designer, AI verifier, Developer |

## Case

TescRacT is a proposed C++20 engine for modeling, simulating, and visualizing 2D physical systems.
The lab uses projectile motion and spring–mass–damper systems to connect ordinary differential equation solvers with physical behavior.
The mathematics module also supports exercises in quadrature, nonlinear root finding, and interpolation.
**Numerical accuracy** is the primary quality attribute. The acceptance scenarios compare results against analytical references using method-specific tolerances.

## Chosen Architecture

The proposed modular monolith groups the engine into C++ modules with explicit interfaces. The simulation runtime coordinates scene changes, physics updates, and measurement recording at a fixed timestep. The interactive application and the headless API share this runtime, so numerical validation can run without a display. [Architecture overview and DIAG_01](architecture/architecture.md#2-architectural-style)

The approved diagrams cover technical architecture, module dependencies, proposed classes, fixed-step communication, and the numerical methods used by each module. [Diagram index](diagrams/README.md)

## Implementation Plan

The implementation plan follows the approved diagrams and prioritizes headless numerical validation before the graphical application. Each task lists its activities and the relevant requirements and quality scenarios. [Implementation tasks](tasks.md)

## Numerical Validation

| Scenario | Proposed acceptance target |
|---|---|
| QA-01 · Composite Simpson | Integrate x² over [0, 1] with 100 subintervals and absolute error ≤ 1e-9 against 1/3. |
| QA-02 · Bisection | Find the root of x² − 2 on [1, 2] with absolute error ≤ 1e-6 within 100 iterations. |
| QA-03 · RK4 projectile motion | With a 0.01 s timestep, constant gravity, and no drag or collisions, match the analytical position after 5 s within 1e-6 m. |
| QA-04 · Natural cubic spline | On normalized test data, keep knot errors and jumps in the first and second derivatives within 1e-8. |

[Full requirements and quality attribute scenarios](architecture/drivers.md) · [Validation results](validation.md)

## Architectural Decisions

- [ADR-001 · Adopt a Modular Monolith](architecture/adr/ADR_001.md)

## Reflection on the Use of AI

ChatGPT proposed a modular monolith after reviewing the architectural drivers.
The team checked the proposal against fixed-timestep execution, numerical methods, scene hierarchy, and headless access.
The review also considered how the design would support replaceable solvers, reproducible runs, and tests without a display.
The one-process deployment and single-threaded ownership constraints helped define the initial scope.
This exercise showed the value of tracing architectural claims back to requirements and checking numerical accuracy against reference cases during implementation. [AI usage log](bitacora.md)
