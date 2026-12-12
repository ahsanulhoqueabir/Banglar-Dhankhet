// Small structures in and around the fields: the bamboo footbridge over the
// canal, a plank crossing over the drainage ditch and the brick bathing
// steps at the pond.
#pragma once

#include "renderer/DrawList.h"
#include "world/World.h"

namespace dk {

// Height a person stands on at (x, z).
float groundHeightAt(float x, float z);

void drawCrossings(DrawList &dl);
void drawPondSteps(DrawList &dl);

} // namespace dk
