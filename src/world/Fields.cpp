#include "world/Fields.h"

#include "core/MathUtil.h"
#include "renderer/Primitives.h"

namespace dk {
namespace {

// Blend a plot colour by crop stage: watery at seedling, golden at harvest.
void cropTint(const float base[3], float growth, float out[3]) {
    static const float WATERY[3] = {0.20f, 0.42f, 0.36f};
    static const float GOLDEN[3] = {0.66f, 0.56f, 0.22f};
    if (growth < 1.0f) lerp3(WATERY, base, 0.4f + 0.6f * growth, out);
    else               lerp3(base, GOLDEN, 0.65f * (growth - 1.0f), out);
}

// Rice plant appearance for the current growth value.
struct PlantLook {
    float heightMul, stem[3], leaf[3], grain, droop;
};

PlantLook plantLook(float g) {
    static const float STEM[3][3] = {
        {0.32f, 0.78f, 0.22f}, {0.20f, 0.62f, 0.16f}, {0.78f, 0.66f, 0.24f}};
    PlantLook p;
    int   i = (g < 1.0f) ? 0 : 1;
    float t = clampf(g - i, 0.0f, 1.0f);
    p.heightMul = (g < 1.0f) ? lerpf(0.45f, 1.0f, t) : lerpf(1.0f, 1.12f, t);
    lerp3(STEM[i], STEM[i + 1], t, p.stem);
    for (int c = 0; c < 3; ++c)
        p.leaf[c] = std::min(p.stem[c] * (c == 2 ? 1.0f : 1.2f), 1.0f);
    p.grain = (g < 1.0f) ? std::max(0.0f, g * 1.4f - 0.4f) : 1.0f + 0.5f * t;
    p.droop = (g < 1.0f) ? 0.0f : t;
    return p;
}

// One rice plant: stem, four leaves and a grain head.
void drawRicePlant(DrawList &dl, const World &world, float x, float z, float h,
                   int index, float shade, const PlantLook &look) {
    const float rain = world.weather.rain;
    float wind = 1.0f + 1.5f * rain;
    float sway = std::sin(world.clock.animTime * 1.4f * wind + index * 0.7f)
                 * (3.0f + 5.0f * rain);
    dl.push();
    dl.translate(x, PLOT_TOP, z);
    dl.rotate(sway, 0.0f, 0.0f, 1.0f);
    drawBox(dl, 0.0f, h * 0.5f, 0.0f, 0.07f, h, 0.07f,
            look.stem[0] * shade, look.stem[1] * shade, look.stem[2] * shade);

    float lw = 0.34f * clampf(h / 1.3f, 0.55f, 1.0f);
    dl.color(look.leaf[0] * shade, look.leaf[1] * shade, look.leaf[2] * shade);
    dl.tri(0.0f, h * 0.55f, 0.0f, -lw, h * 0.95f, 0.06f, 0.05f, h, 0.0f);
    dl.tri(0.0f, h * 0.55f, 0.0f, lw, h * 0.95f, -0.06f, -0.05f, h, 0.0f);
    dl.tri(0.0f, h * 0.55f, 0.0f, 0.06f, h * 0.90f, lw, 0.0f, h * 0.98f, 0.05f);
    dl.tri(0.0f, h * 0.55f, 0.0f, -0.06f, h * 0.90f, -lw, 0.0f, h * 0.98f, -0.05f);

    if (look.grain > 0.02f) {      // grain head, drooping when ripe
        dl.translate(0.0f, h, 0.0f);
        dl.rotate(look.droop * 55.0f, 0.0f, 0.0f, 1.0f);
        float s = look.grain;
        drawBox(dl, 0.0f, 0.08f * s, 0.0f, 0.10f * s, 0.18f * s, 0.10f * s,
                0.88f, 0.72f, 0.25f);
    }
    dl.pop();
}

} // namespace

float groundHeightAt(float x, float z) {
    if (std::fabs(x) <= FIELD_EDGE_X && std::fabs(z - WALKWAY_Z) <= 1.0f) return WALKWAY_TOP;
    if (std::fabs(x) <= 0.45f && z > -8.5f && z < 10.5f) return RIDGE_TOP;
    if (std::fabs(x) <= FIELD_EDGE_X && z > -8.5f && z < 9.5f) return PLOT_TOP;
    return 0.0f;
}

void drawGround(DrawList &dl) {
    drawBox(dl, 0.0f, -0.15f, 0.0f, GROUND_SIZE, 0.3f, GROUND_SIZE, 0.32f, 0.48f, 0.20f);
    // Stepping-stone dirt path from the main ridge to the hut door.
    const float x0 = 12.5f, z0 = 0.3f, x1 = 14.4f, z1 = -2.8f;
    for (int i = 0; i < 5; ++i) {
        float t = i / 4.0f;
        drawBox(dl, lerpf(x0, x1, t), 0.02f, lerpf(z0, z1, t), 1.3f, 0.04f, 1.1f,
                0.62f, 0.48f, 0.28f);
    }
}

void drawField(DrawList &dl, const World &world) {
    static const float PLOT_COL[4][3] = {
        {0.14f, 0.52f, 0.10f},   // front-left: deep green
        {0.10f, 0.44f, 0.08f},   // back-left: darkest
        {0.20f, 0.62f, 0.12f},   // front-right: bright young
        {0.38f, 0.58f, 0.14f},   // back-right: golden-green
    };
    int k = 0;
    for (int px = 0; px < 2; ++px) {
        for (int pz = 0; pz < 2; ++pz, ++k) {
            float x = PLOT_X[px], z = PLOT_Z[pz], c[3];
            cropTint(PLOT_COL[k], world.crop.growth, c);
            drawBox(dl, x, PLOT_TOP * 0.5f, z, PLOT_W, PLOT_TOP, PLOT_D, c[0], c[1], c[2]);
            // Paddy-water glints between the rows (gently shimmering).
            float shimmer = 0.92f + 0.08f * std::sin(world.clock.animTime * 1.8f + x + z);
            for (int s = 0; s < 3; ++s)
                drawBox(dl, x - 3.0f + s * 3.0f, 0.115f, z + 0.6f * s - 0.6f, 1.6f, 0.02f, 0.5f,
                        0.15f * shimmer, 0.38f * shimmer, 0.55f * shimmer);
        }
    }
    // Earthen ridges around and between the plots.
    const float ry = RIDGE_TOP * 0.5f;
    drawBoxC(dl, 0.0f, ry, 1.0f, 0.9f, RIDGE_TOP, 19.0f, COL_EARTH);
    drawBoxC(dl, 0.0f, ry, -9.0f, 23.7f, RIDGE_TOP, 0.9f, COL_EARTH);
    drawBoxC(dl, 0.0f, ry, 10.0f, 23.7f, RIDGE_TOP, 0.9f, COL_EARTH);
    drawBoxC(dl, -11.4f, ry, 1.0f, 0.9f, RIDGE_TOP, 19.0f, COL_EARTH);
    drawBoxC(dl, 11.4f, ry, 1.0f, 0.9f, RIDGE_TOP, 19.0f, COL_EARTH);
    // Main walkway between the front and back plots (the farmer's route).
    drawBox(dl, 0.0f, WALKWAY_TOP * 0.5f, WALKWAY_Z, FIELD_EDGE_X * 2.0f, WALKWAY_TOP, 2.0f,
            0.60f, 0.47f, 0.29f);
}

void drawRicePlants(DrawList &dl, const World &world) {
    const PlantLook look = plantLook(world.crop.growth);
    const int COLS = 10, ROWS = 7;
    int index = 0;
    for (int px = 0; px < 2; ++px)
        for (int pz = 0; pz < 2; ++pz)
            for (int ix = 0; ix < COLS; ++ix)
                for (int iz = 0; iz < ROWS; ++iz, ++index) {
                    float x = PLOT_X[px] - 4.05f + ix * 0.9f;
                    float z = PLOT_Z[pz] - 3.0f + iz * 1.0f;
                    float h = (1.1f + hash01(index) * 0.6f) * look.heightMul;
                    float shade = 0.85f + hash01(index + 500) * 0.3f;
                    drawRicePlant(dl, world, x, z, h, index, shade, look);
                }
}

void drawCanal(DrawList &dl, const World &world) {
    float shimmer = 0.92f + 0.08f * std::sin(world.clock.animTime * 2.0f);
    drawBox(dl, CANAL_X, 0.06f, 0.0f, 1.6f, 0.12f, 26.0f,
            0.15f * shimmer, 0.45f * shimmer, 0.75f * shimmer);
    drawBoxC(dl, CANAL_X - 1.2f, 0.12f, 0.0f, 0.8f, 0.24f, 26.0f, COL_EARTH);
    drawBoxC(dl, CANAL_X + 1.2f, 0.12f, 0.0f, 0.8f, 0.24f, 26.0f, COL_EARTH);
    // Bamboo footbridge in line with the main walkway.
    drawBox(dl, CANAL_X, 0.32f, WALKWAY_Z, 3.4f, 0.12f, 1.6f, 0.62f, 0.50f, 0.26f);
    drawBox(dl, CANAL_X, 0.62f, WALKWAY_Z - 0.72f, 3.4f, 0.08f, 0.08f, 0.45f, 0.38f, 0.16f);
    drawBox(dl, CANAL_X, 0.62f, WALKWAY_Z + 0.72f, 3.4f, 0.08f, 0.08f, 0.45f, 0.38f, 0.16f);
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2)
            drawBox(dl, CANAL_X + i * 1.6f, 0.45f, WALKWAY_Z + j * 0.72f, 0.1f, 0.5f, 0.1f,
                    0.45f, 0.38f, 0.16f);
}

// Village pond beside the hut, with bathing steps.
void drawPond(DrawList &dl, const World &world) {
    float shimmer = 0.9f + 0.1f * std::sin(world.clock.animTime * 1.3f + 2.0f);
    drawBox(dl, POND_X, 0.03f, POND_Z, 5.8f, 0.06f, 4.3f, 0.48f, 0.40f, 0.24f);
    drawBox(dl, POND_X, 0.05f, POND_Z, 5.0f, 0.06f, 3.5f,
            0.12f * shimmer, 0.38f * shimmer, 0.58f * shimmer);
    for (int i = 0; i < 3; ++i)
        drawBox(dl, POND_X - 2.6f + i * 0.35f, 0.10f - i * 0.03f, POND_Z, 0.4f, 0.12f, 1.4f,
                0.70f, 0.66f, 0.60f);
}

} // namespace dk
