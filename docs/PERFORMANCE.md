# Performance measurements

Run a Release build and the deterministic benchmarks (the mesh benchmark creates a hidden OpenGL 2.1 context):

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DBUILD_BENCHMARKS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
xvfb-run -a ./build/engine-benchmarks
```

The benchmark reports:

- Mean procedural world-generation time across three fresh 12×12 worlds.
- Time to build every chunk mesh, including CPU face construction and OpenGL buffer uploads, on the active graphics driver.
- Total and per-update time for 20,000 fixed-step physics updates.

Record the following with any published result: CPU model, core/thread configuration, RAM, OS/kernel, compiler and version, CMake build type, commit SHA, and whether the run was warm or cold. Run at least five independent invocations and report median and spread. Do not compare results from different machines as if they were controlled experiments.


## First CI baseline

The first successful GitHub Actions run on **2026-11-30** (Ubuntu 24.04 hosted runner, GCC 13.3.0, Release build, OpenGL 2.1 context under Xvfb) produced:

| Metric | Measured result |
| --- | ---: |
| World generation mean (3 fresh 12×12 worlds) | 10.913 ms |
| Build all chunk meshes + OpenGL buffer uploads | 36.442 ms |
| Visible faces in generated world | 118,886 |
| Physics updates | 20,000 |
| Physics total | 1.105 ms |
| Physics mean per update | 0.055 µs |

Source: GitHub Actions run [46454754420](https://github.com/Prasanna005118/Minecraft-clone-C-/actions/runs/46454754420), commit `f8aa22d1399e880e3e2bdccda6560f1d046816ad`.

This is one CI smoke baseline, not a statistically robust machine benchmark. The exact hosted-runner CPU and graphics driver were not recorded, so do not compare these figures directly with a local machine or use them as a performance claim. Collect at least five independent runs on a known machine before publishing comparative results.

Example result template (fill only after running on a target machine):

| Metric | Result |
| --- | --- |
| World generation mean | _not measured_ |
| Chunk mesh build + upload | _not measured_ |
| Visible faces | _reported by benchmark_ |
| Physics update | _reported by benchmark_ |
