# Architecture

Banglar Dhankhet is split into small modules in five layers. Each layer only
uses the layers below it.

| Layer | Folder | What it contains |
|-------|--------|------------------|
| App | `src/app/` | `Application` (main loop, input, render order), `CommandLine` |
| Gameplay | `src/gameplay/` | `OrbitCamera` (first-person player, tour and navigation come later) |
| World | `src/world/` | `World` state and update, `Environment` (24-hour cycle), `FieldLayout` (plots, ridges, canal, road, pond, height queries), `Terrain`, `GroundTextures`, `RiceField`, `Water`, `Fields` (crossings, steps), `Village`, `Sky`, `Effects`, `Farmer` |
| Renderer | `src/renderer/` | `Shader` (with `#include`), `Mesh` (static and instanced buffers), `Texture`, `Frustum`, `DrawList`, `Primitives`, `Renderer`, `Screenshot` |
| Platform and core | `src/platform/`, `src/core/` | `Window` (GLFW), `MathUtil`, `Noise`, `Paths` |
| UI | `src/ui/` | `Hud`: information panel, timeline, controls panel, notifications |

## How a frame is drawn

1. `World::update` advances the clock, weather, crop and farmer, then `computeEnvironment` works out the sky colours, sun and moon directions and light strength for this hour.
2. `Application::renderFrame` builds the camera matrices and lighting values and calls `Renderer::beginFrame`.
3. Scene code adds geometry to the `DrawList` using a matrix stack (push, translate, rotate, scale, pop). Vertices are transformed to world space as they are added.
4. `Renderer::flush` uploads the list into one streaming vertex buffer and draws it with the scene shader and the render state for that pass. Passes, in order:
   1. Sky gradient, stars, sun and moon (unlit, no depth writes)
   2. Terrain chunks and ridges (`terrain` shader, frustum culled)
   3. Instanced rice clumps per chunk (`rice` shader, frustum culled)
   4. Solid world objects from the `DrawList` (lit, fogged)
   5. Blob shadows (blended, pulled towards the camera)
   6. Paddy, canal, ditch and pond water (`water` shader, blended)
   7. Clouds and birds (unlit)
   8. Fireflies and lantern glow (additive)
   9. Rain (blended, no depth writes)
5. `Hud::render` draws the 2D panels with Dear ImGui, then the frame is shown.

## Shaders

`shaders/scene.vert` and `shaders/scene.frag` implement the lighting:
a directional sun or moon light, ambient light, a lantern point light with
distance attenuation, emission for glowing objects, two-sided lighting for
thin leaves and linear distance fog. Points (stars, fireflies) are drawn as
soft round discs. The shared lighting and fog code lives in
`shaders/lighting.glsl` and is pulled in with `#include`.

- `terrain.*` blends four procedural ground textures (grass, soil, mud,
  bank) from a texture array using per-vertex weights, with a large-scale
  macro map to break up tiling.
- `rice.*` builds each clump from blades and grain strands, then applies
  wind sway, growth height and the green-to-gold ripening colour on the GPU.
- `water.*` uses Fresnel sky reflection, sun highlights and moving ripples.
  Paddy water fades out as the crop ripens.

All textures are generated in code at start-up, so the project ships no
image files.

## Development phases

| # | Phase | Status |
|---|-------|--------|
| 1 | Foundation: CMake, GLFW/GLAD/GLM, modules, original scene on shaders | Done |
| 2 | Terrain and fields: heightmap, 20+ irregular plots, ridges, paths, canals, textures | Done |
| 3 | First-person explorer: walking, mouse look, collision, footsteps | Planned |
| 4 | Vegetation and water: instanced rice and grass, trees, wind, reflective water | Planned |
| 5 | Atmosphere and village: sky model, shadow maps, weather, houses, audio | Planned |
| 6 | Life and learning: farmers, animals, seasons, information points, guided tour, minimap | Planned |
| 7 | Polish and release: post-processing, documentation, packaged builds | Planned |

The `DrawList` keeps the original scene code readable during the move to
modern OpenGL. Since Phase 2, the terrain, ridges, rice and water are static
GPU meshes (the rice is instanced), and the `DrawList` handles the smaller
objects and dynamic effects.
