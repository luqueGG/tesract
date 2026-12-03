# TescRacT

TescRacT is a proposed 2D physics engine in C++20 for the Numerical Methods Laboratory at EPIS-UNSA. It connects numerical algorithms to physical problems such as projectile motion, spring–mass–damper systems, and trajectory reconstruction.

The architecture diagrams are approved. The headless C++20 build includes Core Utilities and the first Mathematics algorithms. Physics and the simulation runtime are upcoming.

## Engine design

The headless C++ API runs fixed-timestep simulations without a display. It exposes configuration, playback controls, immutable snapshots, and measurements. The planned interactive application will use this same API.

The Mathematics module provides 2D linear algebra and transforms, composite trapezoidal and Simpson quadrature, and bisection and Newton–Raphson root finding. Planned additions include finite differences, explicit Euler, semi-implicit Euler and RK4 time integration, and polynomial and natural cubic spline interpolation.

## Headless build

The headless preset requires CMake 3.21 or later, Ninja, and a C++20 compiler. Run these commands from the repository root.

```sh
cmake --preset headless
cmake --build --preset headless
ctest --preset headless
./build/headless/examples/headless/tesract_projectile
```

## Documentation

- [Laboratory overview and team](docs/README.md)
- [Architecture and module responsibilities](docs/architecture/architecture.md)
- [Requirements, priorities, and acceptance targets](docs/architecture/drivers.md)
- [Architecture diagrams and source files](docs/diagrams/README.md)
- [Implementation tasks and activities](docs/tasks.md)
- [AI usage log](docs/bitacora.md)

## License

[MIT](LICENSE)
