// Villagers other than the farmer. Like the animals, their movement is a
// function of the animation clock only.
#pragma once

#include "renderer/DrawList.h"
#include "world/World.h"

namespace dk {

void drawVillagers(DrawList &dl, const World &world);

} // namespace dk
