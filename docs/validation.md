# MVP validation

## Headless checks

The headless CTest suite covers numerical reference problems, invalid-input handling, the fixed-step runtime and collision response. The QA-07 integration test compares measurements and ordered body state across ten runs of the same projectile and ground scene. All ten runs matched. The suite passed in Debug and Release with the display environment variables unset. [Acceptance scenarios](architecture/drivers.md#4-quality-attribute-scenarios)

## QA-08 fixed-step performance

Rechecked after the secondary tasks on Linux 6.18.66-1-lts (x86-64), Intel Core i5-8300H at 2.30 GHz, with GCC 16.2.1 and a CMake Release build. The reference scene uses 100 dynamic bodies in a grid, split evenly between circles and AABBs. Gravity brings the bodies into contact with one another and with a static floor and two walls.

| Measure | Result |
|---|---:|
| Simulation steps | 3,600 at 60 steps/s |
| Elapsed wall time | 60.0002 s |
| p95 simulation step | 0.5874 ms |
| Maximum simulation step | 1.0474 ms |

The p95 met the 16.67 ms target on this machine. Timing includes numerical integration, collision response, measurement recording, and snapshot publication.

```sh
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --target tesract_step_benchmark
./build/release/tests/tesract_step_benchmark
```

## QA-09 projectile controls

The Linux SDL offscreen test sent mouse and keyboard input to the Dear ImGui controls at 1100 × 720. It entered a timestep of 0.02 s, applied the configuration, and verified that two 0.01 s render frames caused exactly one simulation step. Pause froze the snapshot while the GUI continued to render, and Reset restored the applied initial conditions.

The times below measure from submitting the button release to presenting the updated frame in the Debug build on the machine listed above. All four were below the 100 ms target in this run.

| Control | Response |
|---|---:|
| Apply settings | 25.828 ms |
| Run | 25.657 ms |
| Pause | 25.564 ms |
| Reset | 25.550 ms |

```sh
cmake --preset gui
cmake --build --preset gui
ctest --preset gui -V -R gui.projectile_workflow
ctest --preset headless
```

## QA-10 headless portability

The same source revision (`73655b4`) built in Release with the GUI disabled on both x64 runners. The headless suite covered the numerical methods, collision events and friction, fixed-step runtime, scene JSON round-trip, and CSV export. [GitHub Actions run](https://github.com/luqueGG/tesract/actions/runs/47156768777)

| Environment | Compiler | Tests passed |
|---|---|---:|
| Ubuntu 24.04 x64 | GCC 13.3.0 | 15 of 15 |
| Windows Server 2022 x64 | MSVC 19.44.35230.0 | 15 of 15 |

## Continuous collision experiment

Run the CCD benchmark in Release with the GUI disabled. It generates deterministic wall and moving-circle scenarios for the discrete baseline, closed form, bisection, and Illinois. The output directory receives first-impact observations, timing samples, and example JSON scenes for the desktop application.

```sh
cmake -S . -B build/ccd-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/ccd-release --target tesract_ccd_benchmark
./build/ccd-release/tests/tesract_ccd_benchmark build/ccd-results
```
