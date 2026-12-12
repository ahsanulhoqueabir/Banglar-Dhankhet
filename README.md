# Banglar Dhankhet - A Day in the Rice Fields of Bangladesh

A 3D simulation of a Bangladeshi paddy field over a full 24-hour day, written
in C++17 with modern OpenGL 3.3. The sun rises and sets, a farmer goes about
his day, the lantern at his hut glows at night and fireflies drift over the
fields. You can bring in monsoon rain, move the crop through its growing
stages and explore the scene freely.

![Dawn, noon, monsoon rain and night](preview.png)

> **Project status:** this is version 2, which is being built in phases
> (see [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)). Phase 1 moved the
> original scene onto a modular, shader-based renderer. Phase 2 replaced the
> four plots with a full landscape of irregular paddy fields, textured terrain,
> dense instanced rice and shaded water. Phase 3 lets you explore it on foot in
> first person, and Phase 4 fills the village with plants and makes the water
> reflect it. Phase 5 adds sun shadows, four kinds of weather, five
> neighbouring homesteads and a synthesised soundscape. Later phases add
> life, a guided tour and more. The original
> single-file version is kept in [`legacy/`](legacy/).

---

## Features

**Scene**
- A 320 m textured landscape (grass, soil, mud and worn banks) on a gently uneven heightmap, with a far ring that reaches the horizon
- 34 irregular paddy plots of different sizes, divided by raised earthen ridges, with a wider main walkway from the canal to the road
- Rice seedbeds near the homestead and a few dry fallow plots
- About 61,000 instanced rice clumps (over half a million blades) that sway in the wind, ripen from green to gold and vary in height and shade
- Shallow standing water in the paddies, and a canal and pond that mirror the trees, sky and houses, with moving ripples and rain rings; the paddy water drains away as the rice ripens
- A winding irrigation canal with a bamboo footbridge, a drainage ditch with a plank crossing, and a dirt road
- A raised homestead with the hut, haystacks and a hurricane lantern, beside a village pond with brick bathing steps
- Coconut palms, mango and jackfruit trees, banana clumps and bamboo groves around the homestead, pond, canal and road, all swaying in the wind
- Grass tufts on open ground, reeds along the canal, ditch and pond, and floating water hyacinth with lilac flowers
- A ring of distant villages and tree lines on the horizon
- A soft glow around bright lights and highlights, a gentle contrast curve and a light vignette (switch off in the Esc menu)
- Sun and moon shadows from trees, houses and the farmer (one 2048 px shadow map that follows you)
- Four neighbouring homesteads on their own mounds, with tin and thatch houses, kitchen sheds with glowing stoves, cowsheds, tube-wells, clotheslines and fences; windows glow at night
- Clear, cloudy, rainy and foggy weather that fades smoothly, with a dawn mist, a wet ground and wind that follows the weather
- Ducks on the pond, cows grazing beside the homesteads and egrets standing in the paddies (animals are decoration: you can walk through them)
- A village woman with a basket who walks the road, and three seasons (`Y`): monsoon transplanting, autumn growth and winter harvest
- Five information points (homestead, pond, canal, paddy fields, road) that show a short English card when you walk close, a minimap (`M`) and a tour (`T` jumps to the next stop, `U` runs it automatically)
- Sound made entirely in code: wind, rain, the canal, the pond, crickets, frogs and five bird calls, whose loudness follows the weather, the hour and where you stand

**Exploring on foot**
- First-person walking is the default view: look around with the mouse and walk with `W` `A` `S` `D`, at a realistic 1.4 m/s (3.5 m/s running)
- Your feet follow the ground: up onto the ridges, over the bamboo footbridge, down the brick pond steps, with smoothed steps and a gentle head bob
- The ground changes how you move and sound: wading through paddy water is slow and splashy, mud squelches, ridges crunch, grass rustles and the bridge knocks hollow
- Trees, the hut, haystacks and the farmer are solid; the canal and the pond are too deep to walk into
- Jump and crouch, and an overview camera (`V`) for seeing the whole landscape from above
- A pause menu (`Esc`) with mouse sensitivity, invert Y, field of view, head bob and volume
- A gamepad also works (left stick to walk, right stick to look)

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
- **Weather (R):** cycles clear, cloudy, rain and fog. Rain brings a grey sky, falling rain, ripples, a wet ground, darker clouds and stronger wind; fog closes the view in. Changes fade smoothly.
- **Crop stages (G):** seedlings, green growing rice and ripe rice. Haystacks appear at harvest.
- **Follow camera (C, overview):** the overview camera glides along behind the farmer.
- **Time control:** pause, six speeds, step time by 30 minutes, six presets, restart the day
- **On-screen panels:** an information panel (including the surface underfoot), a 24-hour timeline coloured by the sky, a controls panel and short notifications
- **Screenshots (F12):** saved as `.png` files in the current folder
- **Fullscreen (F11)**

---

## Controls

**Walking (first person, the default)**

| Input | Action |
|-------|--------|
| Mouse | Look around (click the window if the pointer is showing) |
| `W` `A` `S` `D` or arrow keys | Walk |
| `Shift` (hold) | Run |
| `Ctrl` (hold) | Crouch |
| `Space` | Jump |
| `V` | Switch to the overview camera |

**Overview camera**

| Input | Action |
|-------|--------|
| Left mouse drag, arrow keys | Orbit the camera |
| Right mouse drag | Pan the camera |
| Mouse wheel, `+` / `-` | Zoom |
| `W` `A` `S` `D` (hold) | Move the camera |
| `C` | Follow the farmer on/off |
| `Backspace` | Reset the camera |
| `V` | Walk again, from the spot the camera is looking at |

**Both views**

| Input | Action |
|-------|--------|
| `P` | Pause / resume time |
| `[` / `]` | Slower / faster (0.25x - 8x) |
| `,` / `.` | Step time back / forward 30 minutes |
| `1`-`6` | Presets: Dawn 06:00, Morning 09:00, Noon 12:00, Afternoon 16:00, Dusk 18:30, Night 22:00 (each one also pauses time) |
| `N` | New day, starting at 05:00 |
| `R` | Next weather: clear, cloudy, rain, fog |
| `G` | Next crop stage |
| `Y` | Next season: sets the crop stage and the usual weather together |
| `M` | Minimap on/off |
| `T` | Jump to the next tour stop |
| `U` | Guided tour: visits every stop for 16 s each; press a movement key to stop |
| `F` | Freeze / resume all motion (the clock keeps running) |
| `F12` | Save a screenshot |
| `H` | Show / hide the controls panel |
| `F11` | Fullscreen |
| `Esc` | Pause menu: settings (reflections, shadows, volumes), resume, quit |

At 1x speed a full day takes 2.5 minutes. Several keys moved in Phase 3 so
that walking could use `W` `A` `S` `D`, `Space`, `Shift` and `Ctrl`; the
letters `M` and `T` are kept free for the map and the guided tour.

---

## Building

You need a C++17 compiler, CMake 3.20 or newer, Git and a graphics driver
with OpenGL 3.3. CMake downloads the libraries (GLFW, GLM, Dear ImGui, miniaudio) the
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
dhankhet --weather fog --time 6            start in the morning fog (clear, cloudy, rain, fog)
dhankhet --paused --no-help                start paused with the controls panel hidden
dhankhet --size 1920x1080                  open a larger window
dhankhet --time 22 --screenshot night.png  render one frame to a file and quit
dhankhet --walk 84,21,180,-22              start walking at the pond steps (X,Z,YAW,PITCH)
dhankhet --overview                        start in the overview camera
dhankhet --view 36,14,20,12,9              start the overview camera close to the rice (X,Z,YAW,PITCH,DIST)
dhankhet --no-audio                        start with sound off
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
