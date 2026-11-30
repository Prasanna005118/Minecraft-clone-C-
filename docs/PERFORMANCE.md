# Performance measurements

Run a Release build and the deterministic CPU benchmarks:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DBUILD_BENCHMARKS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/engine-benchmarks
```

The benchmark reports:

- Mean procedural world-generation time across three fresh 12×12 worlds.
- CPU-side chunk face-visibility scan time and the visible-face count. This scan uses the same six-neighbor visibility rule as chunk meshing; it deliberately does not include OpenGL buffer allocation or GPU upload.
- Total and per-update time for 20,000 fixed-step physics updates.

Record the following with any published result: CPU model, core/thread configuration, RAM, OS/kernel, compiler and version, CMake build type, commit SHA, and whether the run was warm or cold. Run at least five independent invocations and report median and spread. Do not compare results from different machines as if they were controlled experiments.

Example result template (fill only after running):

| Metric | Result |
| --- | --- |
| World generation mean | _not measured_ |
| Face visibility scan | _not measured_ |
| Visible faces | _reported by benchmark_ |
| Physics update | _reported by benchmark_ |
