#include "world/Village.h"

#include "core/MathUtil.h"
#include "renderer/Primitives.h"

namespace dk {

const TreeSpot LEAFY_TREES[] = {
    {18.8f, -2.0f, 1.2f}, {17.0f, -10.0f, 1.0f}, {-16.0f, -11.0f, 0.9f},
    {13.0f, 12.0f, 1.0f}, {-9.0f, 13.5f, 0.8f},  {22.5f, 9.0f, 1.1f},
};
const int LEAFY_COUNT = sizeof(LEAFY_TREES) / sizeof(LEAFY_TREES[0]);
const TreeSpot PALMS[] = {
    {-15.8f, 6.5f, 6.5f}, {-16.2f, -4.0f, 7.5f}, {23.0f, 1.5f, 6.8f},
};
const int PALM_COUNT = sizeof(PALMS) / sizeof(PALMS[0]);

namespace {

void drawLeafyTree(DrawList &dl, float x, float z, float s, float r, float g, float b) {
    beginPlace(dl, x, 0.0f, z, 0.0f, s);
    drawBox(dl, 0.0f, 0.9f, 0.0f, 0.35f, 1.8f, 0.35f, 0.45f, 0.30f, 0.15f);
    drawPyramid(dl, 0.0f, 1.6f, 0.0f, 2.4f, 2.2f, 2.4f, r, g, b);
    drawPyramid(dl, 0.0f, 2.9f, 0.0f, 1.7f, 1.7f, 1.7f, r * 1.1f, g * 1.05f, b);
    endPlace(dl);
}

// Palm tree: stacked trunk boxes and triangle fronds.
void drawPalm(DrawList &dl, const World &world, float x, float z, float height,
              float lean, int seed) {
    const int SEGS = 6;
    float segH = height / SEGS;
    beginPlace(dl, x, 0.0f, z, hash01(seed) * 360.0f, 1.0f);
    for (int i = 0; i < SEGS; ++i) {
        float t = (i + 0.5f) / SEGS;
        float ox = lean * t * t;
        float shade = (i % 2) ? 0.92f : 1.0f;
        drawBox(dl, ox, segH * (i + 0.5f), 0.0f, 0.30f - i * 0.02f, segH * 1.02f,
                0.30f - i * 0.02f, 0.52f * shade, 0.40f * shade, 0.26f * shade);
    }
    const float rain = world.weather.rain;
    float wind = std::sin(world.clock.animTime * (1.1f + rain) + seed) * (3.0f + 6.0f * rain);
    dl.translate(lean, height, 0.0f);
    dl.rotate(wind, 0.0f, 0.0f, 1.0f);
    const int FRONDS = 8;
    for (int f = 0; f < FRONDS; ++f) {
        float a = (f + 0.3f * hash01(seed + f)) * 2.0f * PI / FRONDS;
        float dx = std::cos(a), dz = std::sin(a);
        float sx = -dz * 0.32f, sz = dx * 0.32f;          // side vector
        float mx = dx * 1.3f, my = 0.35f, mz = dz * 1.3f; // middle of frond
        float tx = dx * 2.5f, ty = -0.7f, tz = dz * 2.5f; // tip (drooping)
        float g = 0.45f + 0.12f * hash01(seed * 7 + f);
        dl.color(0.16f, g, 0.14f);
        dl.tri(0.0f, 0.0f, 0.0f, mx - sx, my, mz - sz, mx + sx, my, mz + sz);
        dl.tri(mx + sx, my, mz + sz, mx - sx, my, mz - sz, tx, ty, tz);
    }
    drawBox(dl, 0.0f, -0.1f, 0.0f, 0.4f, 0.3f, 0.4f, 0.35f, 0.28f, 0.15f);  // crown
    endPlace(dl);
}

} // namespace

void houseToWorld(float lx, float lz, float &wx, float &wz) {
    float a = HOUSE_ROT * DEG2RAD;
    wx = HOUSE_X + lx * std::cos(a) + lz * std::sin(a);
    wz = HOUSE_Z - lx * std::sin(a) + lz * std::cos(a);
}

void drawTrees(DrawList &dl, const World &world) {
    for (int i = 0; i < LEAFY_COUNT; ++i) {
        const TreeSpot &t = LEAFY_TREES[i];
        float v = hash01(i + 900) * 0.08f;
        drawLeafyTree(dl, t.x, t.z, t.s, 0.15f + v, 0.50f + v, 0.15f);
    }
    for (int i = 0; i < PALM_COUNT; ++i)
        drawPalm(dl, world, PALMS[i].x, PALMS[i].z, PALMS[i].s, 0.7f, i + 17);
}

// The hut: earth plinth, clay walls, bamboo posts, gable roof, door, windows
// that glow at night and a hurricane lantern by the door.
void drawHouse(DrawList &dl, const World &world) {
    const float night = world.env.night;
    const float y0 = PLINTH_H;
    beginPlace(dl, HOUSE_X, 0.0f, HOUSE_Z, HOUSE_ROT, 1.0f);
    drawBox(dl, 0.0f, y0 * 0.5f, 0.0f, 5.0f, y0, 4.0f, 0.60f, 0.46f, 0.30f);
    drawBox(dl, 0.0f, y0 + 1.1f, 0.0f, 4.4f, 2.2f, 3.4f, 0.78f, 0.60f, 0.42f);
    for (int i = -1; i <= 1; i += 2)                    // bamboo corner posts
        for (int j = -1; j <= 1; j += 2)
            drawBox(dl, i * 2.2f, y0 + 1.1f, j * 1.7f, 0.16f, 2.2f, 0.16f, 0.50f, 0.40f, 0.22f);
    drawTriPrism(dl, 0.0f, y0 + 2.2f, 0.0f, 5.4f, 1.8f, 4.2f, 0.65f, 0.30f, 0.15f);
    drawBox(dl, 0.0f, y0 + 4.0f, 0.0f, 0.18f, 0.12f, 4.3f, 0.45f, 0.22f, 0.10f);

    drawBox(dl, 0.0f, y0 + 0.75f, 1.72f, 0.9f, 1.5f, 0.1f, 0.35f, 0.20f, 0.10f);
    // Windows: blue glass by day, warm light from inside at night.
    for (int i = -1; i <= 1; i += 2) {
        drawBox(dl, i * 1.5f, y0 + 1.35f, 1.71f, 0.95f, 0.95f, 0.08f, 0.45f, 0.30f, 0.15f);
        dl.emission(0.95f * night, 0.70f * night, 0.30f * night);
        drawBox(dl, i * 1.5f, y0 + 1.35f, 1.74f, 0.75f, 0.75f, 0.08f,
                lerpf(0.20f, 0.30f, night), lerpf(0.45f, 0.22f, night),
                lerpf(0.70f, 0.08f, night));
        dl.clearEmission();
    }
    // Hurricane lantern hanging by the door.
    drawBox(dl, -1.2f, y0 + 1.15f, 1.80f, 0.04f, 0.3f, 0.04f, 0.2f, 0.2f, 0.2f);
    dl.emission(1.0f * night, 0.75f * night, 0.30f * night);
    drawBox(dl, -1.2f, y0 + 0.82f, 1.86f, 0.22f, 0.30f, 0.16f, 1.0f, 0.80f, 0.35f);
    dl.clearEmission();
    drawPyramid(dl, -1.2f, y0 + 0.97f, 1.86f, 0.26f, 0.12f, 0.2f, 0.25f, 0.25f, 0.25f);

    // Spade leaning against the wall while the farmer rests.
    if (world.farmer.sit > 0.5f) {
        dl.push();
        dl.translate(2.05f, y0, 1.95f);
        dl.rotate(-12.0f, 1.0f, 0.0f, 0.0f);
        drawBoxC(dl, 0.0f, 0.65f, 0.0f, 0.08f, 1.3f, 0.08f, COL_WOOD);
        drawBox(dl, 0.0f, 0.12f, 0.0f, 0.32f, 0.24f, 0.05f, 0.45f, 0.45f, 0.48f);
        dl.pop();
    }
    endPlace(dl);

    // Woven cane stool where the farmer sits in the evening.
    drawBox(dl, FARMER_HOME_X, 0.2f, FARMER_HOME_Z, 0.5f, 0.4f, 0.5f, 0.70f, 0.55f, 0.30f);
    drawBox(dl, FARMER_HOME_X, 0.395f, FARMER_HOME_Z, 0.56f, 0.03f, 0.56f, 0.58f, 0.42f, 0.22f);
}

// Haystacks that appear when the crop is harvested.
void drawHaystacks(DrawList &dl, const World &world) {
    float s = smooth01(world.crop.growth - 1.0f);
    if (s < 0.02f) return;
    const float spots[3][2] = {{11.6f, -11.2f}, {13.6f, -11.8f}, {12.4f, -13.4f}};
    for (int i = 0; i < 3; ++i) {
        float x = spots[i][0], z = spots[i][1];
        drawBox(dl, x, 0.35f * s, z, 1.8f, 0.7f * s, 1.8f, 0.80f, 0.66f, 0.30f);
        drawPyramid(dl, x, 0.7f * s, z, 1.9f, 1.8f * s, 1.9f, 0.86f, 0.72f, 0.34f);
        drawBoxC(dl, x, 0.7f * s + 1.8f * s, z, 0.06f, 0.5f * s, 0.06f, COL_WOOD);
    }
}

void drawDistantVillage(DrawList &dl) {
    struct SmallHouse { float x, z, s; };
    static const SmallHouse houses[] = {
        {-18.0f, -22.0f, 0.55f}, {-8.0f, -24.0f, 0.5f}, {4.0f, -23.0f, 0.6f},
        {14.0f, -22.0f, 0.5f},   {22.0f, -24.0f, 0.55f},
    };
    for (const SmallHouse &h : houses) {
        beginPlace(dl, h.x, 0.0f, h.z, 0.0f, h.s);
        drawBox(dl, 0.0f, 0.8f, 0.0f, 3.2f, 1.6f, 2.6f, 0.70f, 0.55f, 0.40f);
        drawTriPrism(dl, 0.0f, 1.6f, 0.0f, 3.8f, 1.3f, 3.0f, 0.55f, 0.28f, 0.15f);
        endPlace(dl);
        drawLeafyTree(dl, h.x + 2.5f, h.z + 1.0f, 0.45f, 0.18f, 0.45f, 0.16f);
    }
}

void drawHills(DrawList &dl) {
    drawPyramid(dl, -34.0f, 0.0f, -40.0f, 26.0f, 8.0f, 8.0f, 0.36f, 0.50f, 0.42f);
    drawPyramid(dl, 30.0f, 0.0f, -42.0f, 28.0f, 9.0f, 8.0f, 0.36f, 0.50f, 0.42f);
    drawPyramid(dl, -20.0f, 0.0f, -32.0f, 22.0f, 7.0f, 6.0f, 0.35f, 0.50f, 0.35f);
    drawPyramid(dl, 0.0f, 0.0f, -34.0f, 26.0f, 9.0f, 6.0f, 0.30f, 0.45f, 0.38f);
    drawPyramid(dl, 20.0f, 0.0f, -32.0f, 20.0f, 6.0f, 6.0f, 0.35f, 0.50f, 0.35f);
}

} // namespace dk
