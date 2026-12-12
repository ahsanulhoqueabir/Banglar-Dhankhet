#include "world/Village.h"

#include "core/MathUtil.h"
#include "renderer/Primitives.h"
#include "world/FieldLayout.h"

namespace dk {
namespace {

std::vector<TreeSpot> g_leafy, g_palms;

void place(std::vector<TreeSpot> &list, float x, float z, float s) {
    list.push_back({x, layout().groundHeight(x, z), z, s});
}

void buildTreeLists() {
    if (!g_leafy.empty()) return;
    const FieldLayout &L = layout();
    glm::vec2 h = L.homesteadCenter();
    // Fruit trees around the homestead mound, leaving the west side (the
    // view from the fields to the hut) open.
    for (int i = 0; i < 14; ++i) {
        float a = 0.6f + i * 0.36f + (hash01(i + 200) - 0.5f) * 0.2f;
        float r = 0.86f + 0.12f * hash01(i + 210);
        place(g_leafy, h.x + std::cos(a) * 18.0f * r, h.y + std::sin(a) * 14.0f * r,
              1.3f + 0.6f * hash01(i + 220));
    }
    // Coconut and date palms near the hut and around the pond.
    glm::vec2 p = L.pondCenter();
    for (int i = 0; i < 9; ++i) {
        float a = i * 0.7f + 0.3f;
        place(g_palms, p.x + std::cos(a) * 11.5f, p.y + std::sin(a) * 8.5f, 7.5f + 3.0f * hash01(i + 230));
    }
    for (int i = 0; i < 5; ++i)
        place(g_palms, h.x - 9.0f + 4.5f * i, h.y - 11.0f + 2.0f * hash01(i + 240),
              8.0f + 3.0f * hash01(i + 250));
    // Palms and trees along the canal bank and the village road.
    for (int i = 0; i < 12; ++i) {
        float z = -130.0f + i * 22.0f + (hash01(i + 260) - 0.5f) * 8.0f;
        float x = L.canalX(z) - 5.5f - 2.0f * hash01(i + 270);
        if (i % 3 == 0) place(g_leafy, x, z, 1.2f + 0.5f * hash01(i + 280));
        else            place(g_palms, x, z, 7.0f + 4.0f * hash01(i + 290));
    }
    for (int i = 0; i < 10; ++i) {
        float z = -140.0f + i * 30.0f + (hash01(i + 300) - 0.5f) * 10.0f;
        if (std::fabs(z - h.y) < 22.0f) continue;
        float x = L.roadX(z) + 4.5f + 1.5f * hash01(i + 310);
        if (i % 2) place(g_leafy, x, z, 1.4f + 0.5f * hash01(i + 320));
        else       place(g_palms, x, z, 8.0f + 3.0f * hash01(i + 330));
    }
}

void drawLeafyTree(DrawList &dl, float x, float y, float z, float s, float r, float g, float b) {
    beginPlace(dl, x, y, z, 0.0f, s);
    drawBox(dl, 0.0f, 0.9f, 0.0f, 0.35f, 1.8f, 0.35f, 0.45f, 0.30f, 0.15f);
    drawPyramid(dl, 0.0f, 1.6f, 0.0f, 2.4f, 2.2f, 2.4f, r, g, b);
    drawPyramid(dl, 0.0f, 2.9f, 0.0f, 1.7f, 1.7f, 1.7f, r * 1.1f, g * 1.05f, b);
    endPlace(dl);
}

// Palm tree: stacked trunk boxes and triangle fronds.
void drawPalm(DrawList &dl, const World &world, float x, float y, float z, float height,
              float lean, int seed) {
    const int SEGS = 6;
    float segH = height / SEGS;
    beginPlace(dl, x, y, z, hash01(seed) * 360.0f, 1.0f);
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
    const int FRONDS = 9;
    for (int f = 0; f < FRONDS; ++f) {
        float a = (f + 0.3f * hash01(seed + f)) * 2.0f * PI / FRONDS;
        float dx = std::cos(a), dz = std::sin(a);
        float sx = -dz * 0.34f, sz = dx * 0.34f;          // side vector
        float mx = dx * 1.5f, my = 0.40f, mz = dz * 1.5f; // middle of frond
        float tx = dx * 2.9f, ty = -0.8f, tz = dz * 2.9f; // tip (drooping)
        float g = 0.42f + 0.14f * hash01(seed * 7 + f);
        dl.color(0.15f, g, 0.13f);
        dl.tri(0.0f, 0.0f, 0.0f, mx - sx, my, mz - sz, mx + sx, my, mz + sz);
        dl.tri(mx + sx, my, mz + sz, mx - sx, my, mz - sz, tx, ty, tz);
    }
    drawBox(dl, 0.0f, -0.1f, 0.0f, 0.4f, 0.3f, 0.4f, 0.35f, 0.28f, 0.15f);  // crown
    endPlace(dl);
}

// A small distant house with a tin or thatch roof.
void drawSmallHouse(DrawList &dl, float x, float y, float z, float rot, float s, bool tin) {
    beginPlace(dl, x, y, z, rot, s);
    drawBox(dl, 0.0f, 0.8f, 0.0f, 3.2f, 1.6f, 2.6f, 0.70f, 0.56f, 0.40f);
    if (tin) drawTriPrism(dl, 0.0f, 1.6f, 0.0f, 3.8f, 1.0f, 3.0f, 0.55f, 0.57f, 0.58f);
    else     drawTriPrism(dl, 0.0f, 1.6f, 0.0f, 3.8f, 1.3f, 3.0f, 0.62f, 0.52f, 0.30f);
    endPlace(dl);
}

} // namespace

const std::vector<TreeSpot> &leafyTrees() { buildTreeLists(); return g_leafy; }
const std::vector<TreeSpot> &palmTrees() { buildTreeLists(); return g_palms; }

void houseToWorld(float lx, float lz, float &wx, float &wz) {
    float a = HOUSE_ROT * DEG2RAD;
    wx = HOUSE_X + lx * std::cos(a) + lz * std::sin(a);
    wz = HOUSE_Z - lx * std::sin(a) + lz * std::cos(a);
}

void farmerHome(float &x, float &z) { houseToWorld(-1.4f, 2.96f, x, z); }

void drawTrees(DrawList &dl, const World &world) {
    const auto &leafy = leafyTrees();
    for (size_t i = 0; i < leafy.size(); ++i) {
        const TreeSpot &t = leafy[i];
        float v = hash01(static_cast<int>(i) + 900) * 0.08f;
        drawLeafyTree(dl, t.x, t.y, t.z, t.s, 0.14f + v, 0.44f + v, 0.13f);
    }
    const auto &palms = palmTrees();
    for (size_t i = 0; i < palms.size(); ++i)
        drawPalm(dl, world, palms[i].x, palms[i].y, palms[i].z, palms[i].s,
                 0.4f + 0.8f * hash01(static_cast<int>(i) + 950), static_cast<int>(i) + 17);
}

// The hut: earth plinth, clay walls, bamboo posts, gable roof, door, windows
// that glow at night and a hurricane lantern by the door.
void drawHouse(DrawList &dl, const World &world) {
    const float night = world.env.night;
    const float y0 = PLINTH_H;
    beginPlace(dl, HOUSE_X, HOUSE_Y, HOUSE_Z, HOUSE_ROT, 1.0f);
    drawBox(dl, 0.0f, y0 * 0.5f - 0.1f, 0.0f, 5.0f, y0 + 0.2f, 4.0f, 0.60f, 0.46f, 0.30f);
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
    float sx, sz;
    farmerHome(sx, sz);
    drawBox(dl, sx, HOUSE_Y + 0.2f, sz, 0.5f, 0.4f, 0.5f, 0.70f, 0.55f, 0.30f);
    drawBox(dl, sx, HOUSE_Y + 0.395f, sz, 0.56f, 0.03f, 0.56f, 0.58f, 0.42f, 0.22f);
}

// Haystacks in the courtyard once the crop is harvested.
void drawHaystacks(DrawList &dl, const World &world) {
    float s = smooth01(world.crop.growth - 1.0f);
    if (s < 0.02f) return;
    const float local[4][2] = {{-4.5f, -6.0f}, {-2.0f, -7.2f}, {-6.0f, -8.4f}, {-3.4f, -9.6f}};
    for (const auto &l : local) {
        float x, z;
        houseToWorld(l[0], l[1], x, z);
        float y = HOUSE_Y;
        drawBox(dl, x, y + 0.35f * s, z, 1.8f, 0.7f * s, 1.8f, 0.80f, 0.66f, 0.30f);
        drawPyramid(dl, x, y + 0.7f * s, z, 1.9f, 1.8f * s, 1.9f, 0.86f, 0.72f, 0.34f);
        drawBoxC(dl, x, y + 0.7f * s + 1.8f * s, z, 0.06f, 0.5f * s, 0.06f, COL_WOOD);
    }
}

// The horizon: in the flat delta every view ends in a dark line of village
// trees, with roofs showing between them.
void drawHorizon(DrawList &dl) {
    const int CLUMPS = 150;
    for (int i = 0; i < CLUMPS; ++i) {
        float a = i * 2.0f * PI / CLUMPS + (hash01(i + 400) - 0.5f) * 0.03f;
        float r = 230.0f + 90.0f * hash01(i + 410);
        float cx = std::cos(a) * r, cz = std::sin(a) * r;
        int trees = 2 + static_cast<int>(hash01(i + 420) * 3.0f);
        for (int t = 0; t < trees; ++t) {
            float ox = (hash01(i * 7 + t) - 0.5f) * 16.0f;
            float oz = (hash01(i * 11 + t) - 0.5f) * 10.0f;
            float s = 2.0f + 2.2f * hash01(i * 13 + t);
            float g = 0.30f + 0.08f * hash01(i * 17 + t);
            if (hash01(i * 19 + t) < 0.25f) {
                // Palm silhouette.
                beginPlace(dl, cx + ox, -0.3f, cz + oz, 0.0f, s * 0.5f);
                drawBox(dl, 0.0f, 6.0f, 0.0f, 0.4f, 12.0f, 0.4f, 0.35f, 0.30f, 0.22f);
                drawPyramid(dl, 0.0f, 11.0f, 0.0f, 6.0f, 2.5f, 6.0f, 0.12f, g, 0.12f);
                endPlace(dl);
            } else {
                drawLeafyTree(dl, cx + ox, -0.3f, cz + oz, s, 0.12f, g, 0.12f);
            }
        }
        if (hash01(i + 430) < 0.3f)
            drawSmallHouse(dl, cx + 6.0f, -0.2f, cz + 5.0f, a * RAD2DEG, 1.2f, hash01(i + 440) < 0.6f);
    }
}

} // namespace dk
