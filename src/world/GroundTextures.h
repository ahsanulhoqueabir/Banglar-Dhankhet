// Ground textures generated from noise at start-up: grass, dry soil, wet
// mud and wet bank, plus a large-scale variation map. Generating them keeps
// the project free of third-party image licences; photo-based textures can
// replace a layer later without changing the shaders.
#pragma once

#include <vector>

namespace dk {

constexpr int GROUND_TEX_SIZE = 512;
constexpr int MACRO_TEX_SIZE  = 256;

// Four RGBA layers of GROUND_TEX_SIZE x GROUND_TEX_SIZE, all tiling.
std::vector<std::vector<unsigned char>> generateGroundLayers();
// One channel, MACRO_TEX_SIZE x MACRO_TEX_SIZE, tiling.
std::vector<unsigned char> generateMacroMap();

} // namespace dk
