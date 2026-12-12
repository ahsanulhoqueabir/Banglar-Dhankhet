// Fireflies, rain, the lantern glow and soft blob shadows.
#pragma once

#include "renderer/DrawList.h"
#include "world/World.h"

namespace dk {

void drawFireflies(DrawList &dl, const World &world);
void drawRain(DrawList &dl, const World &world, const CameraView &view);
void drawLampGlow(DrawList &dl, const World &world, const CameraView &view);
void drawShadows(DrawList &dl, const World &world);

// World position of the lantern light at the hut.
void lanternPosition(float out[3]);

} // namespace dk
