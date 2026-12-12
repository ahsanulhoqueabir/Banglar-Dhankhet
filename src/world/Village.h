// Plant positions, the farmer's hut, haystacks and the tree-lined horizon with
// distant villages.
#pragma once

#include "renderer/DrawList.h"
#include "world/World.h"

#include <vector>

namespace dk {

// Where plants stand. s is a size: a scale for trees, banana and bamboo, the
// height in metres for palms. (The plants are drawn by world/Vegetation.)
struct TreeSpot { float x, y, z, s; };
const std::vector<TreeSpot> &leafyTrees();     // mango and jackfruit
const std::vector<TreeSpot> &palmTrees();      // coconut palms
const std::vector<TreeSpot> &bananaClumps();
const std::vector<TreeSpot> &bambooGroves();

// Convert a point in the hut's local frame to world coordinates.
void houseToWorld(float lx, float lz, float &wx, float &wz);
// Where the farmer's stool stands, in world coordinates.
void farmerHome(float &x, float &z);

void drawHouse(DrawList &dl, const World &world);
void drawHaystacks(DrawList &dl, const World &world);
// Distant villages: small houses on the horizon ring...
void drawHorizon(DrawList &dl);
// ...and the tree lines around them (s: about 2 to 4, a size factor).
void horizonTrees(std::vector<TreeSpot> &leafy, std::vector<TreeSpot> &palms);

} // namespace dk
