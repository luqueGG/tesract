
# Architectural Drivers

## 1. Key Functional Requirements

The project is a C++ 2D numerical physics engine with an independent simulation core and a graphical interface. High-priority requirements define the MVP baseline; medium-priority requirements are implemented if time permits; low-priority requirements are deferred. IDs follow the revised physics-engine requirements, replacing the former game-engine numbering.

| ID | Requirement | Actor | Priority |
|---|---|---|---|
| FR-01 | The engine shall initialize and shut down subsystems in a defined order. | Engine | High |
| FR-02 | The engine shall execute simulations using a configurable fixed timestep. | Engine | High |
| FR-03 | The user shall be able to start, pause, resume, reset and single-step simulations. | Simulation User | High |
| FR-04 | The user shall be able to configure simulation duration and time scale. | Simulation User | Medium |
| FR-05 | The engine shall provide 2D vector, matrix and transformation operations. | Engine | High |
| FR-06 | The engine shall approximate derivatives using finite differences. | Developer | Medium |
| FR-07 | The engine shall approximate definite integrals using trapezoidal and Simpson methods. | Developer | High |
| FR-08 | The engine shall approximate nonlinear roots using bisection and Newton-Raphson methods. | Developer | High |
| FR-09 | The engine shall solve ordinary differential equations using Euler, semi-implicit Euler and RK4 methods. | Developer | High |
| FR-10 | The engine shall support polynomial interpolation and natural cubic splines for curves and trajectories. | Developer | High |
| FR-11 | The user shall be able to configure numerical tolerances, step sizes and iteration limits where applicable. | Simulation User | High |
| FR-12 | The engine shall report invalid mathematical operations, non-finite results and convergence failures. | Engine | High |
| FR-13 | The engine shall support static and dynamic 2D physical bodies. | Developer | High |
| FR-14 | The user shall be able to define body mass, moment of inertia, position, velocity and acceleration. | Simulation User | High |
| FR-15 | The engine shall simulate translational and rotational motion. | Engine | Medium |
| FR-16 | The engine shall apply forces and torques to physical bodies. | Developer | High |
| FR-17 | The engine shall simulate gravity, friction, damping and elastic forces. | Engine | High |
| FR-18 | The engine shall calculate kinetic energy, supported potential energies and momentum. | Engine | High |
| FR-19 | The engine shall detect collisions between circles and axis-aligned bounding boxes (AABB). | Engine | High |
| FR-20 | The engine shall calculate contact points, penetration depths and normal vectors for supported collisions. | Engine | Medium |
| FR-21 | The engine shall resolve collisions according to body properties, initially using basic translational response. | Engine | High |
| FR-22 | The engine shall emit collision enter, stay and exit events. | Developer | Medium |
| FR-23 | The engine shall support a hierarchical node-based object model. | Developer | High |
| FR-24 | The engine shall create, modify and remove physical objects at safe simulation boundaries. | Developer | High |
| FR-25 | The engine shall load, save and reset simulation environments. | Simulation User | Medium |
| FR-26 | The user shall be able to define global physical parameters and initial conditions. | Simulation User | High |
| FR-27 | The application shall create a graphical window with configurable resolution. | Simulation User | High |
| FR-28 | The application shall visualize physical bodies, shapes and transformations. | Simulation User | High |
| FR-29 | The application shall visualize force vectors, velocity vectors, trajectories and collision boundaries. | Simulation User | Medium |
| FR-30 | The application shall plot physical and mathematical variables over time. | Simulation User | Medium |
| FR-31 | The application shall provide graphical controls for physical parameters and numerical methods. | Simulation User | High |
| FR-32 | The application shall support camera movement and zoom. | Simulation User | Medium |
| FR-33 | The engine shall execute background computational tasks through a managed thread pool. | Engine | Low |
| FR-34 | The application shall launch, monitor and terminate independent simulation processes. | Engine | Low |
| FR-35 | The engine shall support cooperative cancellation and safe resource release for computational tasks. | Engine | Low |
| FR-36 | The engine shall load, cache and release simulation resources. | Engine | Medium |
| FR-37 | The engine shall record simulation results and physical measurements. | Engine | High |
| FR-38 | The engine shall export simulation results in CSV or JSON format. | Simulation User | Medium |
| FR-39 | The engine shall report errors through a logging system. | Engine | High |
| FR-40 | The engine shall expose a C++ API for defining and executing simulations without a graphical interface. | Developer | High |

For the baseline, angular properties and torque may be stored without full rotational collision dynamics; gravity, damping and springs take precedence over friction. Optional methods and features may be staged within a requirement, but incomplete requirements must not be marked as fully implemented.

## 2. Quality Attributes (ordered by priority)

1. Numerical accuracy — Physical results must agree with analytical reference solutions within method-appropriate tolerances.
2. Reliability and numerical robustness — Invalid inputs, non-convergence and resource failures must be reported without corrupting simulation state.
3. Modifiability — Solvers, force models and visualization components must be independently replaceable through explicit interfaces.
4. Testability and reproducibility — Numerical methods and simulations must be testable without a window; identical initial conditions and settings must reproduce results in the same execution environment.
5. Performance — Simulation updates must fit within a practical interactive timestep for small 2D scenes.
6. Usability — Users must be able to configure, inspect and control a simulation without modifying source code for supported scenarios.
7. Portability — Platform-specific operations must be isolated to facilitate Linux and Windows builds.

## 3. Constraints

| ID | Type | Constraint |
|---|---|---|
| C-01 | Deadline | MVP in one month (retained from original template; confirm feasibility). |
| C-02 | Team | Team size and experience are not confirmed; scope assumes a small development team. |
| C-03 | Budget | No paid infrastructure required for the baseline; local execution and freely available development tools assumed. |
| C-04 | Regulation | No project-specific regulatory requirements identified; not intended as a certified engineering simulator. |
| C-05 | Technology | C++20 and CMake proposed; numerical algorithms implemented within the project; external libraries permitted for windowing, GUI and file formats. |
| C-06 | Scope | Two-dimensional simulation; basic circle and AABB collisions; no game-specific subsystems, advanced rigid-body solver or distributed computing in the MVP. |
| C-07 | Deployment | One local application process for the MVP; headless execution through the same engine library. |
| C-08 | Concurrency | Simulation state is owned by the simulation thread; optional workers return results through synchronized interfaces. |

## 4. Quality Attribute Scenarios

All numerical thresholds below are proposed acceptance targets, not measured results. Performance targets require a documented reference machine and release build.

| ID | Attribute | Source | Stimulus | Environment | Artifact | Response | Measure |
|---|---|---|---|---|---|---|---|
| QA-01 | Numerical accuracy | Developer | Integrate f(x)=x² over [0,1] with composite Simpson, 100 subintervals | Headless test | Mathematics | Return integral and status | Absolute error ≤ 1e-9 against 1/3 |
| QA-02 | Numerical accuracy | Developer | Solve x²−2=0 on [1,2] by bisection | Headless test | Root solver | Return converged root | Absolute error ≤ 1e-6 within 100 iterations |
| QA-03 | Numerical accuracy | Developer | Simulate projectile under constant gravity for 5 s with RK4, dt=0.01 s | No collisions or drag | ODE solver / Physics | Return trajectory | Position error ≤ 1e-6 m against analytical solution |
| QA-04 | Numerical accuracy | Developer | Build natural cubic spline through distinct ordered knots | Headless test | Interpolation | Return spline interpolating all knots with continuous first and second derivatives | Knot error and derivative jumps ≤ 1e-8 on normalized test data |
| QA-05 | Reliability | Simulation User | Supply zero dynamic mass, invalid timestep or a non-bracketing bisection interval | Normal execution | Runtime / Mathematics | Reject invalid input with diagnostic; preserve last valid state | 100% of defined invalid-input cases rejected; no crash |
| QA-06 | Modifiability | Developer | Add an ODE integration algorithm | Development | Mathematics / Physics | Register a solver using existing interface | No changes to GUI, platform or existing solver implementations |
| QA-07 | Reproducibility | Developer | Repeat identical fixed-step simulation 10 times | Same build, machine and single-threaded settings | Runtime / Physics | Produce identical ordered numerical outputs | All 10 numerical result sequences identical |
| QA-08 | Performance | Simulation User | Run 100 dynamic circles/AABBs in a fixed reference scene at 60 simulation steps/s | Release build, documented reference machine, 60 s run | Physics / Runtime | Complete updates within timestep budget | p95 simulation step ≤ 16.67 ms, excluding rendering |
| QA-09 | Usability | Simulation User | Configure and run a projectile preset, then pause and reset | Graphical application | GUI / Runtime | Apply settings and expose simulation controls | All four operations completed without source edits; control response ≤ 100 ms |
| QA-10 | Portability | Developer | Build and execute headless tests on Linux and Windows | Supported compilers | Core / Platform | Build using the same project configuration | 100% of baseline headless tests pass on both platforms (secondary target) |
| QA-11 | Testability | Developer | Execute numerical and physics regression tests without a display | Headless environment | Mathematics / Physics / Runtime | Run tests without GUI initialization | All baseline numerical reference tests pass with no window or display dependency |

