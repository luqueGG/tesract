# TescRacT

TescRacT is a proposed 2D physics engine in C++20 for the Numerical Methods Laboratory at EPIS-UNSA. It connects numerical algorithms to physical problems such as projectile motion, spring–mass–damper systems, and trajectory reconstruction.

The project is in the design phase. The architecture and requirements are documented, and the engine source and CMake build configuration are pending.

## Engine design

The interactive application and the headless C++ API will share a fixed-timestep simulation core. The application will let users configure and observe simulations. The API will let developers run simulations and test numerical methods without a display.

The planned mathematics module covers finite differences, composite trapezoidal and Simpson quadrature, bisection and Newton–Raphson root finding, explicit Euler, semi-implicit Euler and RK4 time integration, and polynomial and natural cubic spline interpolation.

## Documentation

- [Laboratory overview and team](docs/README.md)
- [Architecture and module responsibilities](docs/architecture/architecture.md)
- [Requirements, priorities, and acceptance targets](docs/architecture/drivers.md)
- [Architecture diagrams and source files](docs/diagrams/README.md)

## License

[MIT](LICENSE)
