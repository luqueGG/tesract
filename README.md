# TescRacT

TescRacT is a proposed 2D physics engine in C++20 for the Numerical Methods Laboratory at EPIS-UNSA. It connects numerical algorithms to physical problems such as projectile motion, spring–mass–damper systems, and trajectory reconstruction.

The MVP includes a headless C++20 simulation API and an optional desktop application. Both run the same fixed-timestep physics core.

## Engine design

The C++ API exposes scene configuration, playback controls, immutable snapshots, and measurements. The physics core advances static and dynamic bodies with gravity, damping, and springs, and resolves discrete circle and axis-aligned box collisions.

The Mathematics module provides 2D linear algebra, composite trapezoidal and Simpson quadrature, bisection and Newton–Raphson root finding, explicit Euler, semi-implicit Euler and RK4 time integration, and polynomial and natural cubic spline interpolation.

## Headless build

The headless preset requires CMake 3.21 or later, Ninja, and a C++20 compiler. Run these commands from the repository root.

```sh
cmake --preset headless
cmake --build --preset headless
ctest --preset headless
./build/headless/examples/headless/tesract_projectile
```

## Interactive application

The GUI preset requires the SDL3 3.4.22 development package and fetches Dear ImGui 1.92.5 from a pinned archive. [SDL3 release](https://github.com/libsdl-org/SDL/releases/tag/release-3.4.22) · [Dear ImGui release](https://github.com/ocornut/imgui/releases/tag/v1.92.5)

```sh
cmake --preset gui
cmake --build --preset gui
ctest --preset gui
./build/gui/app/gui/tesract_gui --width 1100 --height 720
```

Edit the projectile parameters, solver, and timestep, then select **Apply settings** and **Run**. **Reset** restores the last applied initial conditions. **Single step** advances by one timestep while ready or paused.

## Documentation

- [Laboratory overview and team](docs/README.md)
- [Architecture and module responsibilities](docs/architecture/architecture.md)
- [Requirements, priorities, and acceptance targets](docs/architecture/drivers.md)
- [Architecture diagrams and source files](docs/diagrams/README.md)
- [Implementation tasks and activities](docs/tasks.md)
- [MVP validation results](docs/validation.md)
- [AI usage log](docs/bitacora.md)

## License

[MIT](LICENSE)
