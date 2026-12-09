
# Architecture — 2D Physics Engine

## 1. Overview

The project is a two-dimensional numerical physics engine written in C++. Its purpose is to model, simulate and visualize physical systems while providing reusable implementations of numerical integration, root finding, ordinary differential equation (ODE) solvers and spline interpolation.

The engine supports two execution modes: an interactive graphical application for configuring and observing simulations, and a headless C++ API for programmatic simulations and numerical testing. It is not a game engine or a certified engineering simulator.

The MVP prioritizes numerical accuracy, robustness, modularity and reproducibility over advanced rendering or large-scale simulation. The functional requirements, priorities and acceptance targets are defined in [Architectural Drivers](drivers.md).

## 2. Architectural style

The project adopts a **modular monolith**, as established in [ADR-001](adr/ADR_001.md). The engine consists of cohesive modules with explicit C++ interfaces, compiled into one engine library and executed within a single application process. The graphical application and headless clients consume the same simulation core.

Each module owns its internal implementation and exposes only the interfaces required by its consumers. Dependencies must be acyclic and enforced through CMake targets. Mathematical algorithms and physical models must not depend on graphical interfaces or platform-specific APIs.

The overview below comes from [DIAG_01](../diagrams/architecture/DIAG_01.mmd). Arrows indicate dependencies from consumers to providers. The [diagram index](../diagrams/README.md) also covers the technical architecture, module dependencies, proposed classes, fixed-step execution and numerical methods.

```mermaid
flowchart TB
    USER[Simulation User]
    DEV[C++ Developer]
    subgraph MONOLITH["2D Physics Engine — Modular Monolith"]
        direction TB
        GUI["Application / GUI<br/>Controls, inspector, plots"]
        API["Public C++ API<br/>Headless entry point"]
        RT["Simulation Runtime<br/>Lifecycle, clock, fixed timestep"]
        SCENE["Scene Management<br/>Nodes, hierarchy, object lifecycle"]
        PHYS["Physics<br/>Bodies, forces, collisions"]
        MATH["Mathematics<br/>Integration, roots, ODEs, splines"]
        VIS["Visualization<br/>Shapes, vectors, trajectories"]
        DATA["Resources and Data<br/>Serialization, measurements, export"]
        CORE["Core Utilities<br/>Logging, errors, IDs, events"]
        OS["Platform<br/>Window, input, filesystem, jobs"]
        GUI --> API
        GUI --> VIS
        API --> RT
        RT --> SCENE
        RT --> PHYS
        RT --> DATA
        PHYS --> MATH
        PHYS --> CORE
        SCENE --> MATH
        SCENE --> CORE
        MATH --> CORE
        RT --> CORE
        VIS --> MATH
        VIS --> OS
        GUI --> OS
        DATA --> OS
        DATA --> CORE
        OS --> CORE
    end
    USER --> GUI
    DEV --> API
    OS --> SYS[Operating System / External Libraries]
```

## 3. Modules

| Module | Responsibilities | Related requirements |
|---|---|---|
| Application / GUI | Simulation controls, parameter editing, numerical method selection and presentation of results. | FR-03–04, FR-27, FR-31, FR-34 |
| Public C++ API | Stable entry points for creating, configuring and executing simulations without a graphical interface. | FR-40 |
| Simulation Runtime | Subsystem lifecycle, fixed-timestep execution, simulation state, safe mutation boundaries and coordination of modules. | FR-01–04, FR-24, FR-26 |
| Mathematics | Vector and matrix operations, numerical differentiation, quadrature, nonlinear root solvers, ODE solvers and interpolation. | FR-05–12 |
| Physics | Physical bodies, forces, torques, motion, energy, momentum, collision detection and response. | FR-13–22 |
| Scene Management | Hierarchical nodes, object identity, parent-child relationships and structural changes. | FR-23–25 |
| Visualization | Rendering of shapes, vectors, trajectories and plots; camera movement and zoom. | FR-28–30, FR-32 |
| Resources and Data | Resource lifetime, document I/O, measurement recording and data export. | FR-25, FR-36–38 |
| Core Utilities | Shared types, error reporting, logging, identifiers and event primitives. | FR-12, FR-39 |
| Platform | Windowing, input, filesystem access, timing and optional thread/process management. | FR-27, FR-33–35 |

### 3.1 Mathematics

The mathematics module provides reusable algorithms independent of the simulation runtime. Algorithms accept mathematical functions, initial conditions and method-specific configuration, and return results with diagnostic information where applicable.

| Category | Proposed implementation |
|---|---|
| Differentiation | Forward and central finite differences (secondary priority). |
| Definite integration | Composite trapezoidal and Simpson methods. |
| Root finding | Bisection and Newton-Raphson. |
| ODE integration | Explicit Euler, semi-implicit Euler for suitable mechanical systems, and RK4. |
| Interpolation | Polynomial interpolation and natural cubic splines. |
| Linear algebra | 2D vectors, matrices and transformations; a tridiagonal solver for natural cubic splines. |

Numerical computations use double-precision floating point. Methods validate their input domains, finite values and applicable convergence conditions. Iterative algorithms report convergence status rather than silently returning invalid results.

### 3.2 Physics and scene management

Physics owns physical state, including body mass, position, velocity and force accumulation. Scene Management owns the node hierarchy and associates physical objects with stable identifiers. The runtime coordinates these systems without duplicating authoritative physical state.

The baseline supports static and dynamic bodies, gravity, damping, springs, circle and axis-aligned bounding box collisions, and basic translational collision response. Contacts include a point, normal, penetration, and fixed-step enter, stay, and exit events ordered by body ID. The engine integrates angular motion under applied torque and supports Coulomb friction at discrete contacts, with rolling impulses for circles. AABB collision geometry stays axis-aligned.

Numerical methods are applied to physical problems: ODE solvers advance body states, quadrature estimates accumulated quantities, root solvers locate bracketed events such as impact times, and splines reconstruct sampled trajectories. The optional continuous detector sweeps unaccelerated circles against circles or static axis-aligned boxes. It isolates the first contact over each fixed step and supports a closed-form solution, bisection and Illinois. The runtime advances to each impact, applies the contact response, and integrates the remainder. It keeps the original discrete mode as the default.

### 3.3 Runtime and execution flow

The runtime owns simulation time and coordinates fixed-size simulation steps. Interactive rendering is independent of the simulation timestep. A headless client can advance the simulation directly without a window or rendering loop.

1. Initialize required services and validate simulation configuration.
2. Collect user commands or programmatic requests.
3. Apply pending scene changes at a safe boundary.
4. Evaluate forces and integrate physical state over the fixed timestep.
5. Detect and resolve supported collisions. In continuous mode, split integration at impact times and include transient impacts in the snapshot.
6. Record measurements and publish a read-only simulation snapshot.
7. Render the snapshot when running interactively.
8. Repeat until completion or shutdown; release services in reverse dependency order.

Pausing stops simulation advancement without blocking GUI interaction. Reset restores the configured initial state. Invalid inputs are rejected before modifying valid state; failed numerical steps must not publish invalid results.

### 3.4 Visualization and GUI

The graphical application accesses simulation operations through the public API. Visualization consumes read-only snapshots supplied by the application and does not mutate physical state or depend directly on the physics module. Initial features include body rendering and controls for simulation execution and parameters. Measurements plot recorded energy, momentum, and timestep values using Dear ImGui. Camera controls and overlays render contact geometry, velocity, force, and a natural spline through recent samples of the first dynamic body.

### 3.5 Memory and concurrency

The runtime and modules use RAII, explicit ownership and stable identifiers. Exclusive ownership uses values or `std::unique_ptr`; shared ownership is reserved for resources that genuinely require it. Node removal and changes to physical objects occur at safe simulation boundaries.

The MVP executes simulation updates on one owning thread. A future managed worker pool may use `std::jthread`, cooperative cancellation, mutexes and synchronized queues. Workers must not directly mutate simulation state, and graphics operations remain on the designated main thread. Independent simulation processes are deferred; adding them does not require changing the core architectural style.

## 4. Technology stack

The following stack is proposed for the MVP. The interactive build pins SDL3 and Dear ImGui to the versions listed below. The headless build uses the standard library and a private JSON dependency for scene files.

| Technology | Purpose | Adoption |
|---|---|---|
| C++20 | Engine, mathematical algorithms and public API | Baseline |
| C++ Standard Library | Containers, RAII, filesystem, timing and synchronization | Baseline |
| CMake / CMake Presets | Build configuration and module dependency enforcement | Baseline |
| Ninja | Build execution | Recommended |
| GCC or Clang | Linux compilation; Windows toolchain to be validated | Recommended |
| SDL3 3.4.22 | Platform abstraction, windowing, input and 2D rendering | GUI backend |
| Dear ImGui 1.92.5 | Simulation controls and property inspection | GUI dependency |
| Dear ImGui plots | Recorded energy, momentum, and numerical timesteps | GUI |
| nlohmann/json 3.12.0 | Versioned scene configuration | Private API dependency |
| Standard C++ streams | CSV export | Secondary |
| spdlog | Diagnostics and logging behind a core interface | Optional; simple logger sufficient initially |
| Catch2 / CTest | Unit, integration and numerical regression tests | Proposed |
| AddressSanitizer / UndefinedBehaviorSanitizer | Memory and undefined-behavior diagnostics where supported | Development |
| ThreadSanitizer | Data-race diagnostics when workers are introduced | Deferred |
| Git | Version control | Baseline |
| Markdown / Mermaid / PlantUML | Architecture documentation and diagrams | Baseline |

The public API maps the versioned scene format to the runtime's validated configuration. Resources and Data delegates filesystem operations to Platform. [Scene file format](../data-model.md)

The numerical and physical algorithms are implemented within the project rather than delegated to a general-purpose physics engine. SDL3, Dear ImGui and other dependencies are implementation details and must not leak into the headless API. Linux is the proposed first development target; Windows portability remains a secondary validation target.

## 5. Proposed repository structure

```text
project/
├── CMakeLists.txt
├── CMakePresets.json
├── engine/
│   ├── core/
│   ├── mathematics/
│   ├── physics/
│   ├── scene/
│   ├── runtime/
│   ├── resources/
│   ├── platform/
│   ├── visualization/
│   └── api/
├── app/
│   └── gui/
├── examples/
│   └── headless/
├── tests/
│   ├── mathematics/
│   ├── physics/
│   └── integration/
└── docs/
    ├── bitacora.md
    ├── tasks.md
    ├── architecture/
    │   ├── architecture.md
    │   ├── drivers.md
    │   └── adr/
    │       └── ADR_001.md
    └── diagrams/
        ├── architecture/
        └── img/
```

CMake should define internal module targets and aggregate them into the engine library. The GUI executable links the engine and graphical dependencies; headless examples and tests link only the non-graphical targets they require. Internal module targets are build-time boundaries, not independently deployed services.

## 6. Validation strategy

| Scenario | Purpose |
|---|---|
| Definite integral of a quadratic | Validate quadrature against an analytical result. |
| Root of x² − 2 | Validate root convergence and error handling. |
| Projectile motion | Compare numerical trajectory with the analytical solution. |
| Spring-mass-damper system | Validate force models and ODE integration. |
| Bouncing circles / AABBs | Validate collision detection and basic response. |
| Natural cubic spline | Validate knot interpolation and derivative continuity. |
| Repeated headless simulations | Validate reproducibility and GUI independence. |

Acceptance thresholds and performance conditions are defined by QA-01–QA-11. The validation report records the measured results for the reference environment. [Architectural Drivers](drivers.md) · [MVP validation](../validation.md)

## 7. MVP scope and evolution

The initial implementation should establish Core, Mathematics, Physics, Scene Management and Runtime, followed by the headless API and a minimal graphical application. Resource serialization, plotting and extended physical models follow as time permits. Advanced collision algorithms, full rotational collision dynamics, asynchronous computations and independent simulation processes are outside the baseline or deferred as defined in the drivers.

The implementation plan maps this sequence to activities and acceptance scenarios. [Implementation tasks](../tasks.md)

The one-month deadline is retained from the project drivers, but team size, budget and delivery feasibility remain unconfirmed. The technology selections, repository layout and ownership boundaries in this document are proposed design decisions; they should be revised if implementation or numerical validation exposes limitations.
