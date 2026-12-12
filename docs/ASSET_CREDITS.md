# Asset and library credits

Every third-party file used by the project is listed here with its source and licence.

## Textures

No image files are used. The ground textures (grass, soil, mud, bank) and the
macro variation map are generated procedurally at start-up from value noise in
`src/world/GroundTextures.cpp`.

## Sounds

No audio files are used. Footstep sounds are synthesised at start-up in
`src/gameplay/Footsteps.cpp`.

## Fonts

| File | Source | Licence |
|------|--------|---------|
| `assets/fonts/Inter.ttf` | [Inter](https://github.com/rsms/inter) by The Inter Project Authors, from Google Fonts | SIL Open Font License 1.1 (`assets/fonts/OFL.txt`) |

## Sound

All sound (footsteps, wind, rain, water, insects, frogs and bird calls) is synthesised in code at start-up. No recordings are used.

## Libraries

| Library | Use | Licence | How it is included |
|---------|-----|---------|--------------------|
| [GLFW 3.4](https://www.glfw.org/) | Window, OpenGL context, input | zlib | Downloaded by CMake |
| [GLM 1.0.1](https://github.com/g-truc/glm) | Vector and matrix maths | MIT | Downloaded by CMake |
| [Dear ImGui 1.91.9b](https://github.com/ocornut/imgui) | On-screen panels and text | MIT | Downloaded by CMake |
| [GLAD 2](https://github.com/Dav1dde/glad) | OpenGL 3.3 core loader | MIT (generated code: public domain / Apache 2.0 Khronos headers) | Generated, in `external/glad/` |
| [miniaudio 0.11.22](https://github.com/mackron/miniaudio) | Sound output | Public domain (Unlicense) or MIT No Attribution | Downloaded by CMake |
| [stb_image_write](https://github.com/nothings/stb) | PNG and BMP screenshots | Public domain / MIT | In `external/stb/` |
