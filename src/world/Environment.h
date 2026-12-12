// The 24-hour cycle: sky colours, sun and moon positions, light strength.
#pragma once

#include "world/World.h"

namespace dk {

// Sky and light colour at an hour, from the keyframe table.
void sampleSky(float hour, float sky[3], float light[3], float &strength);

// Name of the part of the day ("Dawn", "Noon", ...).
const char *phaseName(float hour);

// "06:42 AM" style clock text.
void formatTime(float hour, char *buf, int size);

// Fill world.env from the clock and weather. Called every frame.
void computeEnvironment(World &world);

} // namespace dk
