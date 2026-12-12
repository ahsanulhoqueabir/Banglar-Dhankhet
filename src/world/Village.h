// Trees, palms, the hut, haystacks, the distant village and hills.
#pragma once

#include "renderer/DrawList.h"
#include "world/World.h"

namespace dk {

struct TreeSpot { float x, z, s; };
extern const TreeSpot LEAFY_TREES[];
extern const int LEAFY_COUNT;
extern const TreeSpot PALMS[];
extern const int PALM_COUNT;

// Convert a point in the hut's local frame to world coordinates.
void houseToWorld(float lx, float lz, float &wx, float &wz);

void drawTrees(DrawList &dl, const World &world);
void drawHouse(DrawList &dl, const World &world);
void drawHaystacks(DrawList &dl, const World &world);
void drawDistantVillage(DrawList &dl);
void drawHills(DrawList &dl);

} // namespace dk
