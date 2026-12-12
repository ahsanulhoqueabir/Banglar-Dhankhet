// The village homesteads: the farmer's own and four neighbours'. Each stands
// on a raised earth mound with a dwelling (tin or thatch roof), a kitchen
// shed, a cowshed, a tube-well, a clothesline and a bamboo fence. The
// farmer's dwelling is the hut in world/Village; everything else here is
// shared by all five.
//
// A homestead has its own frame: local +z is the front of the house (the
// courtyard side) and local +x is to the right when facing the front.
#pragma once

#include "renderer/DrawList.h"
#include "world/World.h"

#include <glm/glm.hpp>

#include <vector>

namespace dk {

struct Homestead {
    glm::vec2 center;        // on the ground plane
    glm::vec2 radii;         // of the mound
    float     rotDeg = 0;    // rotation about y, as for beginPlace
    int       roof = 0;      // 0 corrugated tin, 1 thatch, 2 the farmer's hut
    bool      farmer = false;
};

// Index 0 is the farmer's homestead.
const std::vector<Homestead> &homesteads();
void homesteadToWorld(const Homestead &h, float lx, float lz, float &wx, float &wz);

// Everything except the farmer's own hut.
void drawHomesteads(DrawList &dl, const World &world);

// Solid shapes on the ground plane, for collision. Boxes are given by their
// centre, half sizes in the homestead frame and the angle (degrees) to pass
// to Collision::addBox.
struct HomesteadSolid {
    bool      circle = true;
    glm::vec2 c{0.0f};
    float     r = 0.0f;              // circles
    glm::vec2 half{0.0f};            // boxes
    float     angleDeg = 0.0f;
};
std::vector<HomesteadSolid> homesteadSolids();

} // namespace dk
