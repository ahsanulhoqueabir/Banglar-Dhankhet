# Banglar Dhankhet — A Day in the Rice Fields of Bangladesh

A 3D computer graphics project in C++ with OpenGL (fixed pipeline) and GLUT.
It shows a Bangladeshi paddy field over a full 24-hour day: the sun rises and
sets, a farmer goes about his day, the lantern at his hut glows at night, and
fireflies drift over the fields. You can bring in monsoon rain, move the crop
through its growing stages and explore the scene freely.

Everything is drawn from code. The project uses no textures, image files or
extra libraries, and all of it is in one source file, `main.cpp`.

---

## Features

**Scene**
- Four rice plots with earthen ridges (*al*), a main walkway, an irrigation canal and a bamboo bridge
- 280 animated rice plants, each one a slightly different height and shade
- A mud hut (*kureghar*) with a plinth, bamboo posts, glowing windows and a hurricane lantern
- A village pond (*pukur*) with ghat steps, palm trees, leafy trees, a distant village and hills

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
| 05:00–06:30 | Walks from home to the field along the walkway |
| 06:30–16:30 | Works in the paddy, walking the rows and bending to plant |
| 16:30–18:30 | Finishes work and walks home along the path |
| 18:30–05:00 | Sits on his cane stool (*mora*) by the lantern, with his spade against the wall |

His legs bend at the hip and knee. His steps match how fast he is moving, and he turns smoothly towards where he is going.

**Interactive features**
- **Monsoon rain (M):** falling rain, a grey sky, thicker fog, darker clouds, stronger wind in the plants and palms. Turning it on or off fades smoothly.
- **Crop stages (G):** the crop moves smoothly through Seedling (*chara*), Growing (*sobuj dhan*) and Harvest (*paka dhan*). Haystacks (*kher-er gada*) appear at harvest.
- **Follow camera (C):** the camera glides along behind the farmer.
- **Time control:** pause, six speeds, step time ±30 minutes, six presets, restart the day
- **HUD:** an info panel, a 24-hour timeline coloured by the sky, a controls panel you can hide, and short on-screen messages
- **Screenshots (P):** saved as `.bmp` files in the current folder
- **Fullscreen (F11)**, mouse-wheel zoom and right-drag panning

---

## Controls

| Input | Action |
|-------|--------|
| Left mouse drag | Orbit the camera |
| Right mouse drag | Pan the camera |
| Mouse wheel, `+` / `-` | Zoom |
| `W` `A` `S` `D` | Move the camera (relative to the view) |
| Arrow keys | Orbit the camera |
| `C` | Follow the farmer on/off |
| `R` | Reset the camera |
| `Space` | Pause / resume time |
| `[` / `]` | Slower / faster (0.25x – 8x) |
| `,` / `.` | Step time back / forward 30 minutes |
| `1`–`6` | Presets: Dawn 06:00, Morning 09:00, Noon 12:00, Afternoon 16:00, Dusk 18:30, Night 22:00 (each one also pauses time) |
| `T` | Restart the day at 05:00 |
| `M` | Monsoon rain on/off |
| `G` | Next crop stage |
| `F` | Freeze / resume all motion (the clock keeps running) |
| `P` | Save a screenshot |
| `H` | Show / hide the controls panel |
| `F11` | Fullscreen |
| `Esc` | Quit |

At 1x speed a full day takes 2.5 minutes.

---

## Building

### Linux (Ubuntu / Debian)

```bash
sudo apt install build-essential freeglut3-dev
make            # or: g++ -O2 main.cpp -o dhankhet -lglut -lGLU -lGL
./dhankhet
```

### Windows (MinGW-w64 + freeglut)

1. Install MinGW-w64 (for example through MSYS2) and the freeglut package:
   `pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-freeglut`
2. Build and run from the MSYS2 MinGW shell:

```bash
g++ -O2 main.cpp -o dhankhet.exe -lfreeglut -lglu32 -lopengl32
./dhankhet.exe
```

If you copy the `.exe` somewhere else, put `libfreeglut.dll` in the same folder.

### macOS

GLUT ships with macOS but is deprecated. It still builds:

```bash
g++ -O2 -DGL_SILENCE_DEPRECATION main.cpp -o dhankhet -framework OpenGL -framework GLUT
```

(Change `#include <GL/glut.h>` to `#include <GLUT/glut.h>` on macOS.)

---

## Command-line options

These are handy for capturing figures for a report:

```
./dhankhet --time 18.5               start at 06:30 PM
./dhankhet --rain --crop 2           start in the rain at harvest
./dhankhet --paused --no-help        start paused with the controls panel hidden
./dhankhet --time 22 --screenshot night.bmp   render one frame to a file and quit
./dhankhet --help                    list all options
```

---

## Code structure

`main.cpp` is split into numbered sections:

| # | Section | What it contains |
|---|---------|------------------|
| 1 | Constants | Window, timing, camera and world-layout values (no magic numbers in the drawing code) |
| 2 | Math helpers | `clampf`, `lerpf`, `smooth01`, `approach`, `hash01` |
| 3 | Application state | `Camera`, `Clock`, `Weather`, `Crop`, `Farmer`, `Ui`, `Environment` structs |
| 4 | Primitives | `drawBox` (rectangle), `drawPyramid`, `drawTriPrism`, `emitTri` (triangle with normal), billboard disc |
| 5 | 24-hour cycle | Sky keyframes, sun/moon direction, night factor, `computeEnv()` |
| 6 | Ground, fields, water | Ground, plots, ridges, rice plants, canal, pond |
| 7 | Village objects | Trees, palms, hut, haystacks, distant village, hills |
| 8 | Farmer | Daily schedule, route following, the animated model |
| 9 | Sky and effects | Sky dome, stars, sun, moon, clouds, birds, fireflies, rain, lantern glow, shadows |
| 10 | Camera and lighting | Orbit camera, sun/moon light, lantern point light, fog |
| 11 | HUD | Info panel, timeline, controls panel, messages |
| 12 | Screenshot | A small 24-bit BMP writer |
| 13 | Frame | `display()` render order and `updateScene()` |
| 14 | Input | Keyboard, special keys, mouse |
| 15 | Entry point | Command-line parsing, OpenGL setup, `main()` |

### Modelling rule

The main scene is built only from **rectangles** (a unit cube scaled into boxes)
and **triangles** (pyramids, prisms, fronds, wings and triangle-fan discs).
Points and lines are used only for particle effects: stars, fireflies and rain.

### Render order (each frame)

1. Work out the sky, light and fog for the current hour and weather
2. Set up the camera, then the lights, so the lights sit in world space
3. Draw the sky dome, stars, sun and moon without writing depth
4. Draw the solid, lit, fogged world
5. Draw the blob shadows, blended
6. Draw the unlit effects: clouds, birds, fireflies, lantern glow, rain
7. Draw the 2D HUD on top

### Graphics techniques used

- Hierarchical modelling with `glPushMatrix` / `glPopMatrix`: the farmer's hip, knee and shoulder joints
- Per-face normals computed with a cross product, plus `GL_NORMALIZE` for scaled boxes
- Directional and point lights with attenuation, colour material and emission
- Linear fog, alpha blending, additive blending for glows, and polygon offset for shadows
- Billboards made from the camera's right and up vectors
- Keyframe interpolation and smoothstep easing, with frame-rate-independent updates
