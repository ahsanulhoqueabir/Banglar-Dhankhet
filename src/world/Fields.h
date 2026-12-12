// Ground, paddy plots, earthen ridges, rice plants, canal and pond.
#pragma once

#include "renderer/DrawList.h"
#include "world/World.h"

namespace dk {

// Height of the walkable surface at (x, z).
float groundHeightAt(float x, float z);

void drawGround(DrawList &dl);
void drawField(DrawList &dl, const World &world);
void drawRicePlants(DrawList &dl, const World &world);
void drawCanal(DrawList &dl, const World &world);
void drawPond(DrawList &dl, const World &world);

} // namespace dk
