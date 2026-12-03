# MVP validation

## Headless checks

The headless CTest suite covers numerical reference problems, invalid-input handling, the fixed-step runtime and collision response. The QA-07 integration test compares measurements and ordered body state across ten runs of the same projectile and ground scene. All ten runs matched. The suite passed in Debug and Release with the display environment variables unset. [Acceptance scenarios](architecture/drivers.md#4-quality-attribute-scenarios)

## QA-08 fixed-step performance

Measured on Linux 6.18.66-1-lts (x86-64), Intel Core i5-8300H at 2.30 GHz, with GCC 16.2.1 and a CMake Release build. The reference scene uses 100 dynamic bodies in a grid, split evenly between circles and AABBs. Gravity brings the bodies into contact with one another and with a static floor and two walls.

| Measure | Result |
|---|---:|
| Simulation steps | 3,600 at 60 steps/s |
| Elapsed wall time | 60.0001 s |
| p95 simulation step | 0.5605 ms |
| Maximum simulation step | 0.9457 ms |

The p95 met the 16.67 ms target on this machine. Timing includes numerical integration, collision response, measurement recording, and snapshot publication.

```sh
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --target tesract_step_benchmark
./build/release/tests/tesract_step_benchmark
```
