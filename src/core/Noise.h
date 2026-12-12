// Smooth value noise for terrain, placement and texture generation.
#pragma once

namespace dk {

// Value noise in [0,1]. With period > 0 the noise tiles every 'period' units.
float valueNoise2(float x, float y, int period = 0);
// Sum of octaves of value noise in [0,1].
float fbm2(float x, float y, int octaves, int period = 0);

} // namespace dk
