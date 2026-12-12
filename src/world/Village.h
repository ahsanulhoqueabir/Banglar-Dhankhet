// Trees, palms, the farmer's hut, haystacks and the tree-lined horizon with
// distant villages.
#pragma once

#include "renderer/DrawList.h"
#include "world/World.h"

#include <vector>

namespace dk {

struct TreeSpot { float x, y, z, s; };
const std::vector<TreeSpot> &leafyTrees();
const std::vector<TreeSpot> &palmTrees();

// Convert a point in the hut's local frame to world coordinates.
void houseToWorld(float lx, float lz, float &wx, float &wz);
// Where the farmer's stool stands, in world coordinates.
void farmerHome(float &x, float &z);

void drawTrees(DrawList &dl, const World &world);
void drawHouse(DrawList &dl, const World &world);
void drawHaystacks(DrawList &dl, const World &world);
void drawHorizon(DrawList &dl);

} // namespace dk
