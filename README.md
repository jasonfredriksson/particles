# Neon Particle Engine

A glowing plasma particle visualizer built with C++ and SFML. Features multiple emitter types, color palettes, physics modes, mouse interaction, motion trails, a bloom post-processing effect, and an on-screen HUD that lists the live controls.

![Vortex emitter with neon cyan particles, swirl physics, and the live HUD](docs/screenshots/vortex-cyan.png)
![Burst emitter with the plasma fire palette and the live HUD](docs/screenshots/burst-fire.png)
![Ring emitter with the electric purple palette and the live HUD](docs/screenshots/ring-purple.png)
![Line emitter with the matrix green palette and the live HUD](docs/screenshots/line-green.png)
![Point emitter with the plasma fire palette and the live HUD](docs/screenshots/point-fire.png)

## Features

### Emitter Types (keys 1–5)
| Key | Type    | Description |
|-----|---------|-------------|
| `1` | Point   | Particles spray from a single point in all directions |
| `2` | Ring    | Particles spawn around a ring and expand outward |
| `3` | Line    | Particles rise from a horizontal line (like flames) |
| `4` | Burst   | Periodic explosions of particles in all directions |
| `5` | Vortex  | Spinning spiral with tangential velocity |

### Color Palettes (Q/W to cycle)
- **Neon Cyan** — cool blue-cyan-white tones
- **Plasma Fire** — hot orange-magenta-yellow
- **Electric Purple** — vibrant purple-pink-blue
- **Matrix Green** — hacker-green with lime accents
- **Rainbow** — full random spectrum

### Physics Modes (A/S to cycle)
- **Gravity** — standard downward pull
- **Zero-G** — particles float freely
- **Repel** — particles push away from the emitter center
- **Swirl** — circular orbital motion around the emitter

### Visual Effects
- **Additive blending** for neon glow
- **Motion trails** (semi-transparent frame clear)
- **Bloom post-processing** (downscale + additive composite)
- **Velocity-based brightness** — faster particles glow brighter
- **Smooth fade-in/out** over particle lifetime
- **Size pulse** — particles grow slightly at birth, then shrink to nothing

### Mouse Interaction
- **Left-click (hold)** — attract particles toward cursor
- **Right-click (hold)** — repel particles from cursor
- **Space** — teleport emitter to cursor position

### Other Controls
| Key | Action |
|-----|--------|
| `↑/↓` | Increase / decrease emit rate |
| `←/→` | Decrease / increase particle speed |
| `P` | Pause / resume the simulation |
| `R` | Clear live particles |
| `B` | Toggle bloom |
| `T` | Toggle motion trails |
| `F12` | Save a screenshot PNG |
| `H` | Toggle HUD overlay |
| `Esc` | Quit |

The window can be resized. The HUD scales down to stay readable in smaller windows, and the app keeps a minimum size of 640×360. Mouse forces follow the cursor in world space.

## Requirements

- C++17 compiler (GCC 8+, Clang 7+, MSVC 2019+)
- CMake 3.21+
- SFML 2.5+ or SFML 3.x

## Build Instructions

### Linux (Ubuntu/Debian)

```bash
sudo apt update
sudo apt install build-essential cmake libsfml-dev

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure

./build/NeonParticleEngine
```

Ubuntu 22.04 provides SFML 2.5 and Ubuntu 24.04 provides SFML 2.6 through `libsfml-dev`. Ubuntu 26.04 and later provide SFML 3. Both SFML 2 and SFML 3 work.

Headless smoke tests use `xvfb-run` when it is installed:

```bash
sudo apt install xvfb
```

### macOS

```bash
brew install sfml cmake
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(sysctl -n hw.ncpu)"
./build/NeonParticleEngine
```

### Windows (Visual Studio + vcpkg)

This repository includes a `vcpkg.json` manifest. A current vcpkg install of `sfml` provides SFML 3.

```powershell
# From a Visual Studio developer prompt, with vcpkg already bootstrapped:
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\NeonParticleEngine.exe
```

CMake copies the required SFML DLLs next to the executable after the build.

## Command Line

```text
NeonParticleEngine [options]

  --help                 Show help
  --width N              Window width (default 1280)
  --height N             Window height (default 720)
  --seed N               Seed the particle RNG
  --frames N             Render N frames, then exit
  --screenshot PATH      Save a PNG of the last rendered frame on exit
  --no-hud               Start with the HUD hidden
```

`--screenshot` writes the last rendered frame when the window closes, whether the app exits because `--frames` finished or because the user quit. `--frames` and `--screenshot` are also used by the automated smoke test.

## Tests

This is a native desktop application, so the suite uses C++ unit tests plus a short rendered smoke run. Playwright is a browser automation tool and does not apply: there is no web UI to drive.

- **Unit tests** cover color conversion, CLI integer parsing, particle lifetime and drag, emitter spawning, and pool limits. They do not open a window or create an OpenGL texture, so they can run on a headless CI runner.
- **Smoke test** launches the real visualizer for a few dozen frames and writes a screenshot. On Linux CI this runs under Xvfb, a virtual display, because SFML still needs a window and OpenGL context.
- **README check** verifies that every image referenced by this file exists in the repository.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

GitHub Actions builds and runs the same tests on Linux and Windows.

## Project Structure

```
particles/
├── CMakeLists.txt
├── README.md
├── cmake/
│   └── check_readme_docs.cmake
├── docs/
│   └── screenshots/       # Current HUD captures used by this README
├── vcpkg.json             # SFML dependency for Windows/vcpkg builds
├── include/
│   ├── AppConfig.h        # Shared limits and defaults
│   ├── CliParse.h         # Strict unsigned CLI parsing
│   ├── MathUtils.h        # Vector, clamp, and HSV helpers
│   ├── Random.h           # Seedable RNG
│   ├── SfmlCompat.h       # SFML 2 / SFML 3 helpers
│   ├── Particle.h         # Particle lifetime, color, and size
│   ├── Emitter.h          # Emitter types, palettes, physics modes
│   ├── ParticleSystem.h   # Pool management and glow rendering
│   └── HUD.h              # On-screen controls overlay
├── src/
│   ├── main.cpp           # Window, input, CLI, bloom compositing
│   ├── CliParse.cpp
│   ├── Emitter.cpp
│   ├── ParticleSystem.cpp
│   ├── HUD.cpp
│   └── Random.cpp
└── tests/                 # C++ unit tests
```

## Performance

The engine uses a pre-allocated pool of 50,000 particles and a free list so spawning does not scan the whole pool. Only live particles are written into the vertex array, which is drawn in a single call. Drag is integrated against a 60 Hz reference so motion stays consistent if the frame rate changes. The bloom effect uses a quarter-resolution render texture to keep post-processing cheap.

## Tips for Best Visuals

1. Start with **Vortex + Swirl + Neon Cyan** (the default) for a cosmic spiral
2. Switch to **Burst + Zero-G + Plasma Fire** for fireworks
3. Try **Ring + Repel + Electric Purple** for an expanding nebula
4. Use **Line + Gravity + Matrix Green** for a digital rain effect
5. Hold right-click near a dense cluster to create dramatic scattering
6. Press **B** or **T** to compare the scene with bloom or trails disabled
