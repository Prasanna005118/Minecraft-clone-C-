# Minecraft Clone

A voxel engine inspired by Minecraft, written in C++17 with SDL2 and OpenGL 2.1. Procedural terrain, chunk-based meshing, swept AABB physics, and a full menu/hotbar UI.

Not affiliated with Mojang Studios. The Minecraft name and likeness are trademarks of Mojang Studios; this project uses only CC0-licensed texture assets.

## Features

- Deterministic procedural world: value-noise fBM heightmap, rolling hills, sand flats at the waterline, gravel patches, and scattered oak trees
- 12×12 chunk world (192×192 blocks) with hidden-surface-culled, per-chunk meshes
- Creative-style block editing: mine (left click) and place (right click) with a 6-block reach and bedrock protection
- First-person controls with sprint, jump, and edge-triggered jumping
- Axis-separated swept AABB collision: slide along walls, stand on block tops, land on trees instead of whole columns
- Fixed 20 Hz simulation timestep with an accumulator and fps-capped frame loop
- Distance fog + directional sun shading in a GLSL 1.20 shader
- Texture atlas synthesized at runtime from 16×16 CC0 PNGs
- Full UI: main menu, multiplayer (placeholder), settings, pause menu, hotbar, crosshair, and FPS counter

## Build

Arch/CachyOS dependencies:

```sh
sudo pacman -S cmake gcc pkgconf sdl2 sdl2_ttf glew libglvnd libpng glm
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Ubuntu/Debian dependencies:

```sh
sudo apt-get install cmake g++ pkg-config libsdl2-dev libsdl2-ttf-dev libglew-dev libgl-dev libpng-dev libglm-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Tests and benchmarks

```sh
ctest --test-dir build --output-on-failure
./build/engine-benchmarks
```

The physics regression tests run through CTest. CPU benchmark methodology and result reporting are in [docs/PERFORMANCE.md](docs/PERFORMANCE.md). Do not treat the face-visibility scan as a measurement of GPU upload time.

## Controls

| Action | Input |
| --- | --- |
| Move | W A S D |
| Sprint | Left/Right Ctrl |
| Jump | Space |
| Look | Mouse |
| Mine block | Left click |
| Place block | Right click |
| Select slot | Mouse wheel / 1–9 |
| Pause / menu | Esc |

## Layout

```
src/
  Camera/      First-person camera and view matrix
  Input/       SDL event polling, mouse capture, key state
  Physics/     Gravity and axis-separated voxel collision
  Player/      Movement, sprint, jumping
  Renderer/    GL state, shaders, texture atlas
  UI/          Menus, hotbar, crosshair, text rendering
  World/       Chunks, world store, procedural generator, block/tile defs
tests/         Physics regression tests
benchmarks/    Deterministic CPU-side engine benchmarks
docs/          Benchmark methodology and demo capture checklist
```

## Gameplay demonstration

See [docs/DEMO.md](docs/DEMO.md) for a short capture plan. A recorded video has not yet been added.

## License

No license is specified for the source code; all rights reserved by default. Texture assets under `assets/` are CC0 1.0 Universal (see `assets/LICENSE`).
