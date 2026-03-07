# Neon Particle Engine

A glowing plasma particle visualizer built with C++ and SFML. Features multiple emitter types, color palettes, physics modes, mouse interaction, motion trails, and a bloom post-processing effect.


<img width="1280" height="716" alt="Captura de pantalla 2026-03-07 125600" src="https://github.com/user-attachments/assets/b4c717bc-a89a-4bfe-a6bc-79216fc53cf8" />
<img width="1272" height="719" alt="Captura de pantalla 2026-03-07 125612" src="https://github.com/user-attachments/assets/b4a6398f-d18a-4735-ad32-a686d42a2714" />
<img width="1253" height="717" alt="Captura de pantalla 2026-03-07 125459" src="https://github.com/user-attachments/assets/b9efeeeb-71dc-430f-9085-894ce686d4b7" />
<img width="1265" height="720" alt="Captura de pantalla 2026-03-07 125513" src="https://github.com/user-attachments/assets/758413ed-f4d7-4668-bdf3-7d36828f2fa0" />
<img width="1267" height="708" alt="Captura de pantalla 2026-03-07 125527" src="https://github.com/user-attachments/assets/a9f8a48c-71d6-47a0-b724-82b9ba4e1ab9" />

## Features

### Emitter Types (keys 1–5)
| Key | Type    | Description |
|-----|---------|-------------|
| `1` | Point   | Particles spray from a single point in a cone |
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
| `H` | Toggle HUD overlay |
| `Esc` | Quit |

## Requirements

- C++17 compiler (GCC 8+, Clang 7+, MSVC 2019+)
- CMake 3.16+
- SFML 2.5+

## Build Instructions

### Linux (Ubuntu/Debian)

```bash
# Install dependencies
sudo apt update
sudo apt install build-essential cmake libsfml-dev

# Build
cd particle_system
mkdir build && cd build
cmake ..
make -j$(nproc)

# Run
./NeonParticleEngine
```

### macOS

```bash
brew install sfml cmake
mkdir build && cd build
cmake ..
make -j$(sysctl -n hw.ncpu)
./NeonParticleEngine
```

### Windows (Visual Studio)

```powershell
# Clone and bootstrap vcpkg (if not already installed)
git clone https://github.com/microsoft/vcpkg.git
.\vcpkg\bootstrap-vcpkg.bat

# Install SFML via vcpkg
.\vcpkg\vcpkg.exe install sfml:x64-windows

# Build the project
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE="..\vcpkg\scripts\buildsystems\vcpkg.cmake"
cmake --build . --config Release

# Copy SFML DLLs to the Release folder (required to run)
Copy-Item -Path "..\vcpkg\installed\x64-windows\bin\*.dll" -Destination ".\Release\" -ErrorAction SilentlyContinue

# Run
.\Release\NeonParticleEngine.exe
```

**Note:** If you have SFML installed elsewhere (e.g., `C:\SFML`), you may need to copy the DLLs from that location instead.

## Project Structure

```
particle_system/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── Particle.h         # Particle struct with color/size/lifetime logic
│   ├── Emitter.h          # Emitter types, palettes, physics modes
│   ├── ParticleSystem.h   # Pool management, rendering, glow texture
│   └── HUD.h              # On-screen controls overlay
└── src/
    └── main.cpp           # Window, input, render loop, bloom compositing
```

## Performance

The engine uses a pre-allocated pool of 50,000 particles with a vertex array (quads) rendered in a single draw call. On modern hardware this easily maintains 120 FPS. The bloom effect uses a quarter-resolution render texture to keep the post-processing cheap.

## Tips for Best Visuals

1. Start with **Vortex + Swirl + Neon Cyan** (the default) for a cosmic spiral
2. Switch to **Burst + Zero-G + Plasma Fire** for fireworks
3. Try **Ring + Repel + Electric Purple** for an expanding nebula
4. Use **Line + Gravity + Matrix Green** for a digital rain effect
5. Hold right-click near a dense cluster to create dramatic scattering
