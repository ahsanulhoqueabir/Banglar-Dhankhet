# Architecture

Banglar Dhankhet is split into small modules in five layers. Each layer only
uses the layers below it.

| Layer | Folder | What it contains |
|-------|--------|------------------|
| App | `src/app/` | `Application` (main loop, input, camera modes, render order), `CommandLine`, `Settings` |
| Gameplay | `src/gameplay/` | `Camera` interface, `Player` (first-person walking), `Collision` (solid shapes in a grid, deep water, surfaces underfoot), `Footsteps` (synthesised step sounds), `Ambience` and `AmbienceSounds` (soundscape and its synthesised loops and bird calls), `OrbitCamera` (overview) |
| World | `src/world/` | `World` state and update, `Environment` (24-hour cycle), `FieldLayout` (plots, ridges, canal, road, pond, height queries), `Terrain`, `GroundTextures`, `RiceField`, `Vegetation` and `FoliageMeshes` (plants), `Water`, `Fields` (crossings, steps), `Village`, `Homestead` (neighbouring homesteads), `InfoPoints` (information cards and tour stops), `Animals` (ducks, cows, egrets), `Villagers`, `Sky`, `Effects`, `Farmer` |
| Renderer | `src/renderer/` | `Shader` (with `#include`), `Mesh` (static and instanced buffers, instance ranges), `RenderTarget` (off-screen buffer), `ShadowMap` (depth map from the sun or moon), `PostProcess` (off-screen scene, bloom, tone curve, vignette), `Texture`, `Frustum`, `DrawList`, `Primitives`, `Renderer`, `Screenshot` |
| Platform and core | `src/platform/`, `src/core/` | `Window` (GLFW), `Audio` (miniaudio device, voice and loop mixer), `Synth` (noise, filters and loop helpers for sound), `MathUtil`, `Noise`, `Paths` |
| UI | `src/ui/` | `Hud`: information panel, timeline, controls panel, notifications |

## Walking and collision

`Player` is an upright capsule (0.3 m radius, eyes at 1.65 m). Each frame it
turns with the mouse, accelerates towards the wanted speed (walk 1.4 m/s, run
3.5 m/s, times the surface's speed factor), moves, and is pushed out of solid
shapes by `Collision::resolve`. If the new spot is deep water, outside the
land, or more than 0.55 m higher than the feet, it slides along one axis or
stays put. `Collision::ground` answers the standing height and the surface
(grass, dry earth, mud, shallow water, bamboo, brick) from `FieldLayout` and
the walkable structures. The eye height eases towards the feet so that
stepping onto a ridge glides; the head bob phase emits a footstep every
0.7-1.1 m, which `Footsteps` turns into a sound for that surface.

Footstep sounds are synthesised at start-up (filtered noise, decaying tones
and droplet chirps) and mixed by `Audio`, a small voice mixer on a miniaudio
playback device. If there is no sound device the program runs silently.

`Ambience` adds looping layers (wind, rain, canal, pond, crickets, frogs) whose gains follow the weather, the night factor and the distance to the canal and pond, plus random bird calls that are frequent at dawn and rare in rain or fog. `tests/ambience_test.cpp` checks that every synthesised sound is finite, audible, not clipping and that loops join without a click.

`tests/movement_test.cpp` drives the player with scripted input and checks
speeds, footsteps, collisions, the canal, the footbridge, jumping and the
edge of the land (`-DDHANKHET_BUILD_TESTS=ON`, then `ctest`).

## How a frame is drawn

1. `World::update` advances the clock, weather, crop and farmer, then `computeEnvironment` works out the sky colours, sun and moon directions and light strength for this hour.
2. `Application::renderFrame` builds the camera matrices from the active camera (the walking `Player` or the overview `OrbitCamera`) and the lighting values.
3. `Application::renderShadowMap` renders trees, houses, the farmer and the other solid objects from the sun (or moon) into a 2048 px depth map that follows the viewer (45 m radius when walking, wider in the overview). `lighting.glsl` samples it with 3x3 PCF and applies it to the diffuse light only; overcast weather softens it. Small plants and rice do not cast shadows.
3b. `Application::renderReflection` draws the scene mirrored in the water plane (y = -0.15 m) at half resolution into an off-screen `RenderTarget`. A clip plane (`gl_ClipDistance`) keeps only what is above the water; rice, grass, hyacinth, shadows and effects are skipped in this pass.
4. If post-processing is on, the scene is drawn into an off-screen `RenderTarget` (`PostProcess::begin`); `Renderer::beginFrame` starts the main view.
5. Scene code adds geometry to the `DrawList` using a matrix stack (push, translate, rotate, scale, pop). Vertices are transformed to world space as they are added.
6. `Renderer::flush` uploads the list into one streaming vertex buffer and draws it with the scene shader and the render state for that pass. Passes, in order:
   1. Sky gradient, stars, sun and moon (unlit, no depth writes)
   2. Terrain chunks and ridges (`terrain` shader, frustum culled)
   3. Instanced rice clumps in 16 m cells (`rice` shader, frustum culled, a simpler clump model beyond 38 m)
   4. Solid world objects from the `DrawList` (lit, fogged)
   5. Plants: palms, fruit trees, banana, bamboo, reeds, hyacinth and grass (`foliage` shader, instanced per 16 m cell, small plants only near the camera)
   6. Blob shadows (blended, pulled towards the camera)
   7. Paddy, canal, ditch and pond water (`water` shader, blended, sampling the reflection)
   8. Clouds and birds (unlit)
   9. Fireflies and lantern glow (additive)
   10. Rain (blended, no depth writes)
7. `Hud::render` draws the 2D panels with Dear ImGui, then the frame is shown.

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
- `foliage.*` draws every plant model with per-instance position, rotation,
  scale, tint and wind phase. Plants bend from the base with travelling
  gusts, leaves flutter, sunlight shines through leaves from behind, and
  small plants shrink away between two distances so they never pop.
- `water.*` reflects the mirrored scene (distorted by ripples) with a
  Fresnel term, adds sun highlights, moving ripples and expanding rain
  rings, and darkens towards the middle of the pond. Paddy water fades out
  as the crop ripens.

The plant models (`world/FoliageMeshes`) are built in code from tubes,
leaf strips, kite-shaped leaflets and lumpy leaf masses: coconut palm (3
variations), mango and jackfruit trees, a simpler far tree for the horizon,
banana clumps with fruit and flower, bamboo groves of arching culms, grass
tufts, reeds with plumes and floating water hyacinth with lilac flowers.

All textures are generated in code at start-up, so the project ships no
image files.

## Development phases

| # | Phase | Status |
|---|-------|--------|
| 1 | Foundation: CMake, GLFW/GLAD/GLM, modules, original scene on shaders | Done |
| 2 | Terrain and fields: heightmap, 20+ irregular plots, ridges, paths, canals, textures | Done |
| 3 | First-person explorer: walking, mouse look, collision, footsteps | Done |
| 4 | Vegetation and water: instanced rice and grass, trees, wind, reflective water | Done |
| 5 | Atmosphere and village: shadow maps, weather, more homesteads, ambient audio | Done |
| 6 | Life and learning: farmers, animals, seasons, information points, guided tour, minimap | Done (villager on the road, three season presets, information points, minimap, tour) |
| 7 | Polish and release: packaging, build workflow, post-processing | Done (the sky is still a colour gradient, not a physical model; no HDR pipeline) |

The `DrawList` keeps the original scene code readable during the move to
modern OpenGL. Since Phase 2, the terrain, ridges, rice and water are static
GPU meshes (the rice is instanced), and the `DrawList` handles the smaller
objects and dynamic effects.
