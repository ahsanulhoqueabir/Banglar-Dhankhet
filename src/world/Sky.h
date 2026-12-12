// Sky gradient, stars, sun, moon, clouds and birds.
#pragma once

#include "renderer/DrawList.h"
#include "world/World.h"

namespace dk {

void drawSkyDome(DrawList &dl, const World &world, const CameraView &view);
void drawStars(DrawList &dl, const World &world, const CameraView &view);
void drawSunAndMoon(DrawList &dl, const World &world, const CameraView &view);
void drawClouds(DrawList &dl, const World &world);
void drawBirds(DrawList &dl, const World &world);

} // namespace dk
