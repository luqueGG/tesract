# TescRacT implementation tasks

The approved diagrams DIAG_01 through DIAG_06 are the design baseline. The MVP sequence starts with the build and Mathematics, then adds Physics, Scene Management, the Runtime, the headless API, and the GUI. FR and QA identifiers refer to the architectural drivers. [Architecture](architecture/architecture.md) · [Drivers](architecture/drivers.md) · [Approved diagrams](diagrams/README.md)

Each task contains 2 to 6 activities. Check off an activity in its commit and include its ID in the commit subject. [Commit rules](AGENTS.md#tasks-and-commits)

## MVP

### TASK-01 · Build and Core Utilities

**Drivers** FR-12, FR-39, QA-11, C-05, C-07

- [x] TASK-01.1 Configure the C++20 CMake project and presets with internal module targets and a headless build.
- [x] TASK-01.2 Add shared identifier and event types, error reporting, and the core logger.
- [x] TASK-01.3 Configure CTest and verify the initial build and tests in an environment without a display.

### TASK-02 · Linear algebra, quadrature, and root finding

**Depends on** TASK-01  
**Drivers** FR-05, FR-07, FR-08, FR-11, FR-12, QA-01, QA-02, QA-05

- [x] TASK-02.1 Implement double-precision 2D vectors, matrices, and transformations with unit tests.
- [x] TASK-02.2 Implement composite trapezoidal and Simpson quadrature and verify the quadratic integral in QA-01.
- [x] TASK-02.3 Implement bisection and Newton–Raphson with configurable tolerances and iteration limits. Check convergence, invalid brackets, non-finite inputs, and failure reporting against QA-02 and QA-05.

### TASK-03 · ODE integration and interpolation

**Depends on** TASK-02  
**Drivers** FR-09–FR-12, QA-04, QA-06

- [x] TASK-03.1 Define the solver interface and implement explicit Euler and RK4 with analytical ODE checks.
- [x] TASK-03.2 Implement semi-implicit Euler for compatible mechanical systems. Verify solver selection through the shared interface for QA-06.
- [x] TASK-03.3 Implement and test polynomial interpolation and the tridiagonal linear solver.
- [x] TASK-03.4 Implement natural cubic splines and verify knot accuracy and derivative continuity against QA-04.

### TASK-04 · Physics and collisions

**Depends on** TASK-03  
**Drivers** FR-13, FR-14, FR-16–FR-19, FR-21, QA-03, QA-05

- [x] TASK-04.1 Add static and dynamic body state, validate initial parameters, and store angular properties and applied torque for staged rotational support.
- [x] TASK-04.2 Implement gravity, damping, and springs. Verify force evaluation, energy calculations for supported models, and momentum.
- [x] TASK-04.3 Connect the ODE solvers to body advancement. Verify analytical projectile motion against QA-03 and exercise the spring–mass–damper system.
- [x] TASK-04.4 Implement discrete circle and AABB detection and basic translational response. Test contacts and bouncing bodies.

### TASK-05 · Scene Management and Simulation Runtime

**Depends on** TASK-04  
**Drivers** FR-01–FR-03, FR-23–FR-26, FR-37, QA-05, C-08

- [x] TASK-05.1 Add the scene hierarchy and associate nodes with physical bodies through stable identifiers.
- [x] TASK-05.2 Add service initialization and shutdown and coordinate queued scene changes on the simulation thread at fixed-step boundaries.
- [x] TASK-05.3 Validate configuration and stage physics updates. Verify that an invalid timestep, body mass, or numerical step preserves the last valid state.
- [x] TASK-05.4 Add start, pause, resume, single-step, and reset behavior, including restoration of configured initial conditions.
- [x] TASK-05.5 Record measurements and publish read-only snapshots after successful steps.

### TASK-06 · Headless API and integration validation

**Depends on** TASK-05  
**Drivers** FR-40, QA-06–QA-08, QA-11

- [x] TASK-06.1 Expose configuration, simulation control, stepping, and snapshots through the public C++ API. Add a headless projectile example.
- [x] TASK-06.2 Run numerical and physics regressions without a display and compare ten identical fixed-step runs against QA-07 and QA-11.
- [x] TASK-06.3 Run the reference scene of 100 dynamic circles or AABBs at 60 steps/s for 60 seconds in a release build. Record the reference machine and the p95 step time, excluding rendering, for comparison with QA-08.

### TASK-07 · Interactive application

**Depends on** TASK-06  
**Drivers** FR-03, FR-11, FR-26–FR-28, FR-31, QA-09, QA-11

- [x] TASK-07.1 Confirm approval for the proposed GUI dependencies, verify compatibility, and pin versions. Add windowing and input with configurable resolution to the Platform layer.
- [x] TASK-07.2 Render bodies and shapes from read-only snapshots, independently of the simulation timestep.
- [x] TASK-07.3 Add controls for simulation execution, physical parameters, numerical method selection, and applicable solver settings.
- [x] TASK-07.4 Verify the projectile preset workflow and control response against QA-09. Rerun the headless suite to check GUI independence.

## Secondary work

### TASK-08 · Numerical and physical extensions

**Depends on** TASK-06  
**Drivers** FR-06, FR-15–FR-17, FR-20, FR-22

- [x] TASK-08.1 Add forward and central finite differences and compare them with analytical derivatives.
- [x] TASK-08.2 Extend supported collisions with contact geometry and enter, stay, and exit events. Verify event ordering at fixed steps.
- [x] TASK-08.3 Stage friction and rotational motion for supported models, with tests for each extension.

### TASK-09 · Resources and export

**Depends on** TASK-06  
**Drivers** FR-25, FR-36, FR-38

- [x] TASK-09.1 Implement resource loading, caching, and release through the Resources and Data module.
- [x] TASK-09.2 Add configuration save and load with validation and round-trip checks.
- [x] TASK-09.3 Export recorded measurements as CSV or JSON with checks for data integrity.

### TASK-10 · Visualization and portability

**Depends on** TASK-07  
**Drivers** FR-04, FR-29, FR-30, FR-32, QA-10

- [x] TASK-10.1 Add configurable simulation duration and time scale.
- [x] TASK-10.2 Add camera movement and zoom, vector and collision overlays, and spline-based trajectory overlays.
- [x] TASK-10.3 Plot recorded physical and numerical variables over time.
- [x] TASK-10.4 Run the baseline headless tests on supported Linux and Windows toolchains and record results against QA-10.

### TASK-11 · Continuous collision detection study

- [x] TASK-11.1 Implement bracketed Illinois and continuous sweep queries for circles and static AABBs.
- [x] TASK-11.2 Integrate the four detector modes with simulation, scene I/O and impact visualization. Verify behavior and add the reproducible experiment.

## Deferred work

FR-33–FR-35 cover managed background tasks, independent simulation processes, cooperative cancellation, and safe resource release. These remain deferred under the [MVP scope](architecture/architecture.md#7-mvp-scope-and-evolution).
