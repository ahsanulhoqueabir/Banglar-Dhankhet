// Village animals: ducks on the pond, cows beside the homesteads and egrets
// in the paddies. Their movement is a smooth function of the animation clock,
// so it needs no stored state and stays right after a time jump.
#pragma once

#include "renderer/DrawList.h"
#include "world/World.h"

namespace dk {

void drawAnimals(DrawList &dl, const World &world);

} // namespace dk
