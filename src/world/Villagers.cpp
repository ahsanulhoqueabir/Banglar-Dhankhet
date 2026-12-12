#include "world/Villagers.h"

#include <cmath>

#include "renderer/Primitives.h"
#include "world/FieldLayout.h"

namespace dk {
namespace {

constexpr float DEG = 57.29578f;

// A person walking with a basket on the head, facing +z.
void drawWalker(DrawList &dl, float x, float y, float z, float heading, float stride,
                const float cloth[3], const float cloth2[3], bool basket) {
    const float skin[3] = {0.60f, 0.42f, 0.29f};
    const float hair[3] = {0.08f, 0.06f, 0.05f};
    float swing = std::sin(stride) * 24.0f;
    beginPlace(dl, x, y, z, heading, 1.0f);
    for (int s = -1; s <= 1; s += 2) {
        dl.push();
        dl.translate(s * 0.10f, 0.72f, 0.0f);
        dl.rotate(s * swing, 1.0f, 0.0f, 0.0f);
        drawBoxC(dl, 0.0f, -0.36f, 0.0f, 0.12f, 0.72f, 0.14f, skin);
        dl.pop();
    }
    drawBoxC(dl, 0.0f, 0.62f, 0.0f, 0.40f, 0.62f, 0.26f, cloth);              // saree skirt
    drawBoxC(dl, 0.0f, 1.12f, 0.0f, 0.38f, 0.42f, 0.24f, cloth2);             // blouse
    for (int s = -1; s <= 1; s += 2) {
        dl.push();
        dl.translate(s * 0.25f, 1.28f, 0.0f);
        dl.rotate(-s * swing * 0.7f, 1.0f, 0.0f, 0.0f);
        drawBoxC(dl, 0.0f, -0.25f, 0.0f, 0.10f, 0.50f, 0.11f, skin);
        dl.pop();
    }
    drawBoxC(dl, 0.0f, 1.46f, 0.0f, 0.22f, 0.22f, 0.22f, skin);               // head
    drawBoxC(dl, 0.0f, 1.52f, -0.04f, 0.24f, 0.16f, 0.20f, hair);
    if (basket) {
        const float wick[3] = {0.72f, 0.58f, 0.30f};
        drawBoxC(dl, 0.0f, 1.64f, 0.0f, 0.36f, 0.06f, 0.36f, wick);
        drawBoxC(dl, 0.0f, 1.76f, 0.0f, 0.42f, 0.20f, 0.42f, wick);
    }
    endPlace(dl);
}

} // namespace

void drawVillagers(DrawList &dl, const World &world) {
    if (world.env.night > 0.75f) return;
    const FieldLayout &L = layout();
    const float t = world.clock.animTime;

    // A woman walks the village road from the north end to the south end and
    // back, once every 3 minutes of animation time, pausing a moment at each end.
    const float z0 = -30.0f, z1 = 45.0f, speed = 1.1f;
    float leg = (z1 - z0) / speed, pause = 6.0f, cycle = 2.0f * (leg + pause);
    float m = std::fmod(t * 1.0f + 25.0f, cycle);
    float z, dir; bool walking = true;
    if (m < leg)                     { z = z0 + speed * m;                 dir = 1.0f; }
    else if (m < leg + pause)        { z = z1;                             dir = 1.0f; walking = false; }
    else if (m < 2.0f * leg + pause) { z = z1 - speed * (m - leg - pause); dir = -1.0f; }
    else                             { z = z0;                             dir = -1.0f; walking = false; }
    float x = L.roadX(z) + 0.9f * dir;     // keeps to her own side of the road
    float dx = L.roadX(z + dir) - L.roadX(z);
    float heading = std::atan2(dx, dir) * DEG;
    static const float RED[3] = {0.72f, 0.14f, 0.20f}, CREAM[3] = {0.90f, 0.84f, 0.70f};
    drawWalker(dl, x, L.groundHeight(x, z), z, heading, walking ? t * 4.5f : 0.0f, RED, CREAM, true);
}

} // namespace dk
