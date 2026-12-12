#include "world/Village.h"

#include "core/MathUtil.h"
#include "renderer/Primitives.h"
#include "world/FieldLayout.h"
#include "world/Homestead.h"

namespace dk {
namespace {

std::vector<TreeSpot> g_leafy, g_palms, g_banana, g_bamboo;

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

    // Banana clumps inside the homestead's tree ring, away from the open
    // west side, and a few by the pond.
    for (int i = 0; i < 10; ++i) {
        float a = 0.9f + i * 0.42f + (hash01(i + 340) - 0.5f) * 0.25f;
        float r = 0.66f + 0.1f * hash01(i + 350);
        float x = h.x + std::cos(a) * 18.0f * r, z = h.y + std::sin(a) * 14.0f * r;
        place(g_banana, x, z, 0.85f + 0.3f * hash01(i + 360));
    }
    for (int i = 0; i < 4; ++i) {
        float a = 3.6f + i * 0.5f;
        place(g_banana, p.x + std::cos(a) * 13.5f, p.y + std::sin(a) * 10.0f, 0.8f + 0.3f * hash01(i + 370));
    }
    // Bamboo groves behind the homestead and along the road and canal.
    const float grove[6][2] = {{h.x + 14.0f, h.y - 14.0f}, {h.x + 20.0f, h.y + 3.0f},
                               {h.x + 13.0f, h.y + 16.0f}, {L.roadX(-70.0f) + 9.0f, -70.0f},
                               {L.roadX(80.0f) + 8.0f, 80.0f}, {L.canalX(-95.0f) - 9.0f, -95.0f}};
    for (int i = 0; i < 6; ++i) place(g_bamboo, grove[i][0], grove[i][1], 0.85f + 0.3f * hash01(i + 380));

    // The neighbours' homesteads: a ring of trees open at the front (west),
    // banana clumps close in, palms, and a bamboo grove behind.
    const auto &mounds = L.mounds();
    for (size_t m = 1; m < mounds.size(); ++m) {
        const glm::vec2 c = mounds[m].center, r = mounds[m].radii;
        const int seed = 1000 + static_cast<int>(m) * 100;
        const float PI_F = 3.14159265f;
        for (int i = 0; i < 11; ++i) {
            float a = -PI_F + 0.8f + i * (2.0f * PI_F - 1.6f) / 10.0f + (hash01(seed + i) - 0.5f) * 0.18f;
            float rr = 0.84f + 0.12f * hash01(seed + 20 + i);
            place(g_leafy, c.x + std::cos(a) * r.x * rr, c.y + std::sin(a) * r.y * rr,
                  1.2f + 0.55f * hash01(seed + 40 + i));
        }
        for (int i = 0; i < 6; ++i) {
            float a = -1.9f + i * 0.75f + (hash01(seed + 60 + i) - 0.5f) * 0.2f;
            float rr = 0.62f + 0.1f * hash01(seed + 70 + i);
            place(g_banana, c.x + std::cos(a) * r.x * rr, c.y + std::sin(a) * r.y * rr,
                  0.85f + 0.3f * hash01(seed + 80 + i));
        }
        for (int i = 0; i < 4; ++i) {
            float a = -1.2f + i * 0.9f;
            place(g_palms, c.x + std::cos(a) * r.x * 0.9f, c.y + std::sin(a) * r.y * 0.9f,
                  7.5f + 3.0f * hash01(seed + 90 + i));
        }
        place(g_bamboo, c.x + r.x * 0.95f, c.y + 2.0f * (hash01(seed) - 0.5f) * r.y * 0.4f,
              0.85f + 0.3f * hash01(seed + 99));
    }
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
const std::vector<TreeSpot> &bananaClumps() { buildTreeLists(); return g_banana; }
const std::vector<TreeSpot> &bambooGroves() { buildTreeLists(); return g_bamboo; }

void houseToWorld(float lx, float lz, float &wx, float &wz) {
    float a = HOUSE_ROT * DEG2RAD;
    wx = HOUSE_X + lx * std::cos(a) + lz * std::sin(a);
    wz = HOUSE_Z - lx * std::sin(a) + lz * std::cos(a);
}

void farmerHome(float &x, float &z) { houseToWorld(-1.4f, 2.96f, x, z); }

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
    // The tree lines themselves are drawn by world/Vegetation (horizonTrees).
    const int CLUMPS = 150;
    for (int i = 0; i < CLUMPS; ++i) {
        float a = i * 2.0f * PI / CLUMPS + (hash01(i + 400) - 0.5f) * 0.03f;
        float r = 230.0f + 90.0f * hash01(i + 410);
        float cx = std::cos(a) * r, cz = std::sin(a) * r;
        if (hash01(i + 430) < 0.3f)
            drawSmallHouse(dl, cx + 6.0f, -0.2f, cz + 5.0f, a * RAD2DEG, 1.2f, hash01(i + 440) < 0.6f);
    }
}

void horizonTrees(std::vector<TreeSpot> &leafy, std::vector<TreeSpot> &palms) {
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
            TreeSpot spot{cx + ox, -0.3f, cz + oz, s};
            if (hash01(i * 19 + t) < 0.25f) palms.push_back(spot);
            else                            leafy.push_back(spot);
        }
    }
}

} // namespace dk
