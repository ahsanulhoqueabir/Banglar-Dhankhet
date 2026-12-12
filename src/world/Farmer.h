// The farmer: daily schedule, walking route and the animated model.
#pragma once

#include "renderer/DrawList.h"
#include "world/World.h"

namespace dk {

void updateFarmer(World &world, float dt, bool snap);
void drawFarmer(DrawList &dl, const World &world);
const char *farmerStatus(const Farmer &farmer);

} // namespace dk
