#include "world/Fields.h"

#include "core/MathUtil.h"
#include "renderer/Primitives.h"
#include "world/FieldLayout.h"

namespace dk {

float groundHeightAt(float x, float z) { return layout().groundHeight(x, z); }

void drawCrossings(DrawList &dl) {
    const FieldLayout &L = layout();
    // Bamboo footbridge where the walkway meets the canal.
    float bx = L.canalX(L.walkwayZ(L.canalX(0.0f)));
    float bz = L.walkwayZ(bx);
    float deck = 0.40f;
    const float pole[3] = {0.55f, 0.47f, 0.24f}, rail[3] = {0.45f, 0.38f, 0.16f};
    dl.push();
    dl.translate(bx, 0.0f, bz);
    // Deck of lashed bamboo poles.
    for (int i = -3; i <= 3; ++i)
        drawBox(dl, 0.0f, deck, i * 0.17f, 6.4f, 0.09f, 0.12f,
                pole[0] * (0.92f + 0.08f * (i & 1)), pole[1], pole[2]);
    drawBoxC(dl, 0.0f, deck + 0.62f, -0.72f, 6.4f, 0.07f, 0.07f, rail);
    drawBoxC(dl, 0.0f, deck + 0.62f, 0.72f, 6.4f, 0.07f, 0.07f, rail);
    for (int i = -1; i <= 1; ++i)
        for (int j = -1; j <= 1; j += 2) {
            drawBoxC(dl, i * 2.6f, deck - 0.4f, j * 0.6f, 0.09f, 1.6f, 0.09f, rail);
            drawBoxC(dl, i * 2.6f, deck + 0.32f, j * 0.72f, 0.07f, 0.62f, 0.07f, rail);
        }
    dl.pop();

    // Two-plank crossing over the drainage ditch.
    float px = 2.0f, pz = L.ditchZ(px);
    for (int i = -1; i <= 1; i += 2)
        drawBox(dl, px + i * 0.16f, 0.05f, pz, 0.28f, 0.07f, 3.4f, 0.48f, 0.36f, 0.22f);
}

// Brick steps leading down into the pond from the homestead side.
void drawPondSteps(DrawList &dl) {
    const FieldLayout &L = layout();
    glm::vec2 c = L.pondCenter(), r = L.pondRadii();
    float z0 = c.y - r.y * 0.98f;
    for (int i = 0; i < 6; ++i) {
        float y = 0.30f - i * 0.16f;
        float z = z0 - 0.4f + i * 0.45f;
        float shade = 0.92f + 0.08f * (i & 1);
        drawBox(dl, c.x, y - 0.3f, z, 3.2f, 0.6f, 0.5f, 0.66f * shade, 0.36f * shade, 0.26f * shade);
    }
    // Low side walls.
    for (int s = -1; s <= 1; s += 2)
        drawBox(dl, c.x + s * 1.75f, 0.1f, z0 + 0.6f, 0.3f, 0.7f, 3.4f, 0.60f, 0.33f, 0.24f);
}

} // namespace dk
