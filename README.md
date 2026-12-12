# Banglar Dhankhet - A Day in the Rice Fields of Bangladesh

A 3D simulation of a Bangladeshi paddy field over a full 24-hour day, written
in C++17 with modern OpenGL 3.3. The sun rises and sets, a farmer goes about
his day, the lantern at his hut glows at night and fireflies drift over the
fields. You can bring in monsoon rain, move the crop through its growing
stages and explore the scene freely.

![Dawn, noon, monsoon rain and night](preview.png)

> **Project status:** this is version 2, which is being built in phases
> (see [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)). Phase 1 moved the
> original scene onto a modular, shader-based renderer. Phase 2 replaces the
> four plots with a full landscape of irregular paddy fields, textured terrain,
> dense instanced rice and shaded water. Later phases add first-person walking,
> richer vegetation, a guided tour and more. The original
> single-file version is kept in [`legacy/`](legacy/).

---

## Features

**Scene**
- A 320 m textured landscape (grass, soil, mud and worn banks) on a gently uneven heightmap, with a far ring that reaches the horizon
- 34 irregular paddy plots of different sizes, divided by raised earthen ridges, with a wider main walkway from the canal to the road
- Rice seedbeds near the homestead and a few dry fallow plots
- About 61,000 instanced rice clumps (over half a million blades) that sway in the wind, ripen from green to gold and vary in height and shade
- Shallow standing water in the paddies that reflects the sky and drains away as the rice ripens
- A winding irrigation canal with a bamboo footbridge, a drainage ditch with a plank crossing, and a dirt road
- A raised homestead with the hut, haystacks and a hurricane lantern, beside a village pond with brick bathing steps
- Palm and leafy trees around the homestead, pond, canal and road, and a ring of distant villages and tree lines

**Day and night**
- A 24-hour cycle with smooth sky colour keyframes
- A gradient sky, distance fog, and a sun with a halo
- A moon with craters, plus twinkling stars
- The main light follows the sun by day and the moon by night
- The lantern is a real point light that lights the hut area after dark
- Soft blob shadows stretch away from the light source

**The farmer and his routine**

| Time | What he does |
|------|--------------|
| 05:00-06:30 | Walks from home to the field along the walkway |
| 06:30-16:30 | Works in the paddy, walking the rows and bending to plant |
| 16:30-18:30 | Finishes work and walks home along the path |
| 18:30-05:00 | Sits on his cane stool by the lantern, with his spade against the wall |

**Interactive features**
- **Monsoon rain (M):** falling rain, a grey sky, thicker fog, darker clouds and stronger wind. Turning it on or off fades smoothly.
- **Crop stages (G):** seedlings, green growing rice and ripe rice. Haystacks appear at harvest.
- **Follow camera (C):** the camera glides along behind the farmer.
- **Time control:** pause, six speeds, step time by 30 minutes, six presets, restart the day
- **On-screen panels:** an information panel, a 24-hour timeline coloured by the sky, a controls panel and short notifications
- **Screenshots (P):** saved as `.png` files in the current folder
- **Fullscreen (F11)**, mouse-wheel zoom and right-drag panning

---

## Controls

| Input | Action |
|-------|--------|
| Left mouse drag | Orbit the camera |
| Right mouse drag | Pan the camera |
| Mouse wheel, `+` / `-` | Zoom |
| `W` `A` `S` `D` (hold) | Move the camera (relative to the view) |
| Arrow keys (hold) | Orbit the camera |
| `C` | Follow the farmer on/off |
| `R` | Reset the camera |
| `Space` | Pause / resume time |
| `[` / `]` | Slower / faster (0.25x - 8x) |
| `,` / `.` | Step time back / forward 30 minutes |
| `1`-`6` | Presets: Dawn 06:00, Morning 09:00, Noon 12:00, Afternoon 16:00, Dusk 18:30, Night 22:00 (each one also pauses time) |
| `T` | Restart the day at 05:00 |
| `M` | Monsoon rain on/off |
| `G` | Next crop stage |
| `F` | Freeze / resume all motion (the clock keeps running) |
| `P` | Save a screenshot |
| `H` | Show / hide the controls panel |
| `F11` | Fullscreen |
| `Esc` | Quit |

At 1x speed a full day takes 2.5 minutes. First-person walking with the
mouse and keyboard arrives in Phase 3.

---

## Building

You need a C++17 compiler, CMake 3.20 or newer, Git and a graphics driver
with OpenGL 3.3. CMake downloads the libraries (GLFW, GLM, Dear ImGui) the
first time you configure.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Then run `build/dhankhet` (Linux) or `build\Release\dhankhet.exe` (Windows,
Visual Studio). The program finds its `shaders/` and `assets/` folders on its
own; the build copies them next to the executable.

Step-by-step instructions for Windows (Visual Studio or MSYS2), Linux and
macOS are in [docs/BUILD.md](docs/BUILD.md).

---

## Command-line options

These are handy for capturing figures for a report:

```
dhankhet --time 18.5                       start at 06:30 PM
dhankhet --rain --crop 2                   start in the rain with ripe rice
dhankhet --paused --no-help                start paused with the controls panel hidden
dhankhet --size 1920x1080                  open a larger window
dhankhet --time 22 --screenshot night.png  render one frame to a file and quit
dhankhet --view 36,14,20,12,9              start the camera close to the rice (X,Z,YAW,PITCH,DIST)
dhankhet --help                            list all options
```

---

## Project layout

```
CMakeLists.txt        build script (fetches dependencies automatically)
src/
  app/                application loop, input, command line
  core/               maths helpers, data-folder lookup
  platform/           window and OpenGL context (GLFW)
  renderer/           shaders, draw lists, primitives, screenshots
  world/              day cycle, fields, village, sky, effects, farmer
  gameplay/           cameras
  ui/                 on-screen panels (Dear ImGui)
shaders/              GLSL shaders
assets/               fonts now; textures, models and sounds in later phases
external/             small libraries kept in the repository (GLAD, stb)
docs/                 build guide, architecture, asset credits
legacy/               the original single-file fixed-pipeline version
```

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for how the modules fit
together and [docs/ASSET_CREDITS.md](docs/ASSET_CREDITS.md) for third-party
licences.
