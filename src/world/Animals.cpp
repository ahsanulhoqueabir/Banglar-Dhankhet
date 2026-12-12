#include "world/Animals.h"

#include <cmath>

#include "core/MathUtil.h"
#include "renderer/Primitives.h"
#include "world/FieldLayout.h"

namespace dk {
namespace {

constexpr float DEG = 57.29578f;

void drawDuck(DrawList &dl, float x, float y, float z, float heading, float t, bool white) {
    const float body[3] = {white ? 0.93f : 0.55f, white ? 0.92f : 0.42f, white ? 0.88f : 0.28f};
    const float bill[3] = {0.95f, 0.62f, 0.12f};
    beginPlace(dl, x, y, z, heading, 1.0f);
    float bob = 0.012f * std::sin(t * 2.0f);
    drawBoxC(dl, 0.0f, 0.10f + bob, 0.0f, 0.20f, 0.14f, 0.32f, body);
    drawBoxC(dl, 0.0f, 0.17f + bob, -0.17f, 0.12f, 0.10f, 0.10f, body);   // tail
    drawBoxC(dl, 0.0f, 0.26f + bob, 0.15f, 0.09f, 0.16f, 0.09f, body);    // neck
    drawBoxC(dl, 0.0f, 0.33f + bob, 0.18f, 0.10f, 0.09f, 0.11f, body);    // head
    drawBoxC(dl, 0.0f, 0.32f + bob, 0.26f, 0.06f, 0.03f, 0.08f, bill);
    endPlace(dl);
}

void drawCow(DrawList &dl, float x, float y, float z, float heading, float graze, float t) {
    const float hide[3] = {0.45f, 0.30f, 0.20f};
    const float pale[3] = {0.80f, 0.74f, 0.64f};
    const float dark[3] = {0.20f, 0.14f, 0.10f};
    beginPlace(dl, x, y, z, heading, 1.0f);
    drawBoxC(dl, 0.0f, 0.95f, 0.0f, 0.62f, 0.55f, 1.35f, hide);              // body
    drawBoxC(dl, 0.0f, 1.28f, 0.45f, 0.30f, 0.20f, 0.35f, hide);             // hump
    drawBoxC(dl, 0.0f, 0.78f, 0.05f, 0.56f, 0.25f, 0.9f, pale);              // belly
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2)
            drawBoxC(dl, sx * 0.2f, 0.37f, sz * 0.5f, 0.12f, 0.74f, 0.12f, dark);
    // Neck and head: lowered while grazing.
    dl.push();
    dl.translate(0.0f, 1.12f, 0.68f);
    dl.rotate(35.0f * graze - 10.0f, 1.0f, 0.0f, 0.0f);
    drawBoxC(dl, 0.0f, 0.0f, 0.18f, 0.26f, 0.30f, 0.45f, hide);
    drawBoxC(dl, 0.0f, -0.03f, 0.52f, 0.24f, 0.26f, 0.30f, pale);
    drawBoxC(dl, 0.0f, -0.06f, 0.70f, 0.16f, 0.12f, 0.08f, dark);
    for (int s = -1; s <= 1; s += 2) {
        drawBoxC(dl, s * 0.17f, 0.12f, 0.42f, 0.14f, 0.05f, 0.08f, hide);    // ears
        drawBoxC(dl, s * 0.10f, 0.16f, 0.50f, 0.04f, 0.10f, 0.04f, pale);    // horns
    }
    dl.pop();
    // Tail
    float sw = 12.0f * std::sin(t * 1.7f);
    dl.push();
    dl.translate(0.0f, 1.12f, -0.68f);
    dl.rotate(sw, 1.0f, 0.0f, 0.0f);
    drawBoxC(dl, 0.0f, -0.30f, 0.0f, 0.05f, 0.62f, 0.05f, hide);
    dl.pop();
    endPlace(dl);
}

void drawEgret(DrawList &dl, float x, float y, float z, float heading, float peck) {
    const float white[3] = {0.96f, 0.96f, 0.94f};
    const float bill[3] = {0.90f, 0.75f, 0.20f};
    const float leg[3] = {0.15f, 0.13f, 0.10f};
    beginPlace(dl, x, y, z, heading, 1.0f);
    drawBoxC(dl, 0.0f, 0.30f, 0.0f, 0.04f, 0.58f, 0.04f, leg);
    drawBoxC(dl, 0.0f, 0.68f, 0.0f, 0.16f, 0.18f, 0.38f, white);
    dl.push();
    dl.translate(0.0f, 0.74f, 0.16f);
    dl.rotate(50.0f * peck, 1.0f, 0.0f, 0.0f);
    drawBoxC(dl, 0.0f, 0.15f, 0.0f, 0.05f, 0.30f, 0.05f, white);
    drawBoxC(dl, 0.0f, 0.32f, 0.05f, 0.06f, 0.06f, 0.10f, white);
    drawBoxC(dl, 0.0f, 0.32f, 0.13f, 0.03f, 0.03f, 0.10f, bill);
    dl.pop();
    endPlace(dl);
}

} // namespace

void drawAnimals(DrawList &dl, const World &world) {
    const FieldLayout &L = layout();
    const float t = world.clock.animTime;
    const bool day = world.env.night < 0.7f;

    // Ducks glide in lazy loops around the pond and go in at night.
    if (day) {
        glm::vec2 c = L.pondCenter(), r = L.pondRadii();
        for (int i = 0; i < 6; ++i) {
            float ph = i * 1.7f, sp = 0.05f + 0.01f * i;
            float a = t * sp + ph, b = t * sp * 1.3f + ph * 0.6f;
            float ox = std::cos(a) * 0.55f + 0.2f * std::sin(b), oz = std::sin(a) * 0.55f + 0.2f * std::cos(b);
            float dx = -std::sin(a) * 0.55f * sp + 0.2f * std::cos(b) * sp * 1.3f;
            float dz = std::cos(a) * 0.55f * sp - 0.2f * std::sin(b) * sp * 1.3f;
            drawDuck(dl, c.x + ox * r.x * 0.8f, L.pondWaterY(), c.y + oz * r.y * 0.8f,
                     std::atan2(dx * r.x, dz * r.y) * DEG, t + ph, i % 3 != 0);
        }
    }

    // Cows graze on the grass east of the first two mounds; heads go up now and then.
    const auto &mounds = L.mounds();
    for (int m = 0; m < 2 && m < static_cast<int>(mounds.size()); ++m) {
        for (int k = 0; k < 2; ++k) {
            float ph = m * 3.1f + k * 1.9f;
            float wx = mounds[m].center.x + mounds[m].radii.x + 3.0f + 3.0f * k + 1.5f * std::sin(t * 0.03f + ph);
            float wz = mounds[m].center.y + (k ? 5.0f : -3.0f) + 1.5f * std::cos(t * 0.025f + ph);
            float head = 100.0f + 40.0f * std::sin(t * 0.05f + ph);
            float graze = 0.5f + 0.5f * std::sin(t * 0.4f + ph);
            graze = graze * graze;
            drawCow(dl, wx, L.groundHeight(wx, wz), wz, head, graze, t + ph);
        }
    }

    // Egrets stand in three flooded paddies in daylight.
    if (day && world.crop.stage < 2) {
        const auto &plots = L.plots();
        for (int i = 0; i < 3 && i * 9 < static_cast<int>(plots.size()); ++i) {
            const Plot &p = plots[i * 9 + 2];
            if (p.type != PlotType::Rice) continue;
            float ph = i * 2.3f;
            float peck = std::max(0.0f, std::sin(t * 0.35f + ph));
            drawEgret(dl, p.center.x, p.floorY + 0.05f, p.center.y, 40.0f + i * 70.0f, peck);
        }
    }
}

} // namespace dk
