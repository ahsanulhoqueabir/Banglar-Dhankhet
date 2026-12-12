#include "world/Homestead.h"

#include "core/MathUtil.h"
#include "renderer/Primitives.h"
#include "world/FieldLayout.h"

#include <cmath>

namespace dk {
namespace {

// Local positions of the yard buildings (house at the origin).
constexpr float KITCHEN_X = 5.4f, KITCHEN_Z = 0.2f;
constexpr float COWSHED_X = -6.0f, COWSHED_Z = -0.6f;
constexpr float WELL_X = 3.4f, WELL_Z = 5.4f;
constexpr float LINE_X0 = -5.2f, LINE_X1 = -2.2f, LINE_Z = 5.6f;
constexpr float FENCE_Z = -5.0f, FENCE_HALF = 7.0f;
constexpr float HOUSE_W = 5.2f, HOUSE_D = 3.8f;      // neighbours' dwellings

const float THATCH[3] = {0.66f, 0.54f, 0.28f};
const float BAMBOO[3] = {0.52f, 0.44f, 0.22f};
const float MUD[3]    = {0.72f, 0.58f, 0.42f};

std::vector<Homestead> g_homes;

void build() {
    if (!g_homes.empty()) return;
    const auto &m = layout().mounds();
    // Rotation 0 would put the front on +z; -90 faces west, towards the
    // road. Neighbours turn a little from that so they do not look stamped out.
    const float rot[5] = {HOUSE_ROT, -84.0f, -102.0f, -78.0f, -95.0f};
    const int roof[5]  = {2, 0, 1, 0, 1};
    for (size_t i = 0; i < m.size() && i < 5; ++i)
        g_homes.push_back({m[i].center, m[i].radii, rot[i], roof[i], i == 0});
}

// Corrugated tin roof: two sloped sheets with ribs down the slope, a ridge
// cap and a little rust.
void tinRoof(DrawList &dl, float baseY, float w, float h, float depth, float zc, bool rusty) {
    const float sheet[3] = {rusty ? 0.58f : 0.66f, rusty ? 0.44f : 0.68f, rusty ? 0.36f : 0.70f};
    drawTriPrism(dl, 0.0f, baseY, zc, w, h, depth, sheet[0], sheet[1], sheet[2]);
    const float ang = std::atan2(h, w * 0.5f) * RAD2DEG;
    const float len = std::sqrt(h * h + w * w * 0.25f);
    const int N = static_cast<int>(depth / 0.28f);
    for (int side = -1; side <= 1; side += 2) {
        for (int k = 0; k < N; ++k) {
            float z = zc - depth * 0.5f + (k + 0.5f) * depth / N;
            float shade = (k % 2) ? 0.86f : 1.0f;
            dl.push();
            dl.translate(side * w * 0.25f, baseY + h * 0.5f, z);
            dl.rotate(-side * ang, 0.0f, 0.0f, 1.0f);
            dl.translate(0.0f, 0.03f, 0.0f);
            drawBox(dl, 0.0f, 0.0f, 0.0f, len * 0.995f, 0.035f, 0.09f,
                    sheet[0] * shade * 0.9f, sheet[1] * shade * 0.9f, sheet[2] * shade * 0.9f);
            dl.pop();
        }
    }
    drawBox(dl, 0.0f, baseY + h + 0.02f, zc, 0.22f, 0.1f, depth + 0.1f, 0.48f, 0.48f, 0.5f);
}

// Thatch: a thick golden roof with darker bands of straw laid up the slope.
void thatchRoof(DrawList &dl, float baseY, float w, float h, float depth, float zc) {
    drawTriPrism(dl, 0.0f, baseY, zc, w, h, depth, THATCH[0], THATCH[1], THATCH[2]);
    const float ang = std::atan2(h, w * 0.5f) * RAD2DEG;
    const float len = std::sqrt(h * h + w * w * 0.25f);
    for (int side = -1; side <= 1; side += 2) {
        for (int k = 0; k < 5; ++k) {
            float t = 0.15f + k * 0.2f;                          // position down the slope
            dl.push();
            dl.translate(side * w * 0.5f * t, baseY + h * (1.0f - t) + 0.04f, zc);
            dl.rotate(-side * ang, 0.0f, 0.0f, 1.0f);
            drawBox(dl, 0.0f, 0.0f, 0.0f, len * 0.16f, 0.05f, depth * 1.002f,
                    THATCH[0] * 0.78f, THATCH[1] * 0.78f, THATCH[2] * 0.78f);
            dl.pop();
        }
    }
    drawBox(dl, 0.0f, baseY + h + 0.05f, zc, 0.3f, 0.2f, depth + 0.15f, 0.55f, 0.44f, 0.22f);
}

void window(DrawList &dl, float x, float y, float z, float night) {
    drawBox(dl, x, y, z, 0.95f, 0.85f, 0.08f, 0.40f, 0.28f, 0.14f);
    dl.emission(0.95f * night, 0.70f * night, 0.30f * night);
    drawBox(dl, x, y, z + 0.03f, 0.72f, 0.62f, 0.08f, lerpf(0.20f, 0.30f, night),
            lerpf(0.42f, 0.22f, night), lerpf(0.65f, 0.08f, night));
    dl.clearEmission();
}

// A neighbour's dwelling.
void dwelling(DrawList &dl, const World &world, const Homestead &h) {
    const float night = world.env.night;
    const bool tin = (h.roof == 0);
    const float W = HOUSE_W, D = HOUSE_D, wallH = tin ? 2.2f : 2.0f, y0 = 0.25f;
    drawBox(dl, 0.0f, y0 * 0.5f - 0.1f, 0.0f, W + 0.7f, y0 + 0.2f, D + 0.7f, 0.60f, 0.46f, 0.30f);
    if (tin) {
        drawBox(dl, 0.0f, y0 + wallH * 0.5f, 0.0f, W, wallH, D, MUD[0], MUD[1], MUD[2]);
        drawBox(dl, 0.0f, y0 + 0.5f, 0.0f, W + 0.04f, 1.0f, D + 0.04f, MUD[0] * 0.82f, MUD[1] * 0.82f, MUD[2] * 0.82f);
    } else {
        drawBox(dl, 0.0f, y0 + wallH * 0.5f, 0.0f, W, wallH, D, BAMBOO[0] + 0.12f, BAMBOO[1] + 0.1f, BAMBOO[2] + 0.12f);
        for (int i = -4; i <= 4; ++i)                              // woven mat slats
            drawBox(dl, i * 0.55f, y0 + wallH * 0.5f, D * 0.5f + 0.015f, 0.05f, wallH, 0.03f, 0.42f, 0.34f, 0.17f);
    }
    for (int i = -1; i <= 1; i += 2)                               // corner posts
        for (int j = -1; j <= 1; j += 2)
            drawBox(dl, i * (W * 0.5f), y0 + wallH * 0.5f, j * (D * 0.5f), 0.16f, wallH, 0.16f, 0.48f, 0.38f, 0.20f);
    drawBox(dl, 0.0f, y0 + 0.8f, D * 0.5f + 0.02f, 0.95f, 1.6f, 0.1f, 0.33f, 0.20f, 0.10f);   // door
    window(dl, -1.7f, y0 + 1.35f, D * 0.5f + 0.03f, night);
    window(dl, 1.7f, y0 + 1.35f, D * 0.5f + 0.03f, night);
    // Porch posts carry the roof over the front.
    for (int i = -1; i <= 1; i += 2) {
        drawBox(dl, i * (W * 0.5f - 0.15f), y0 + wallH * 0.5f, D * 0.5f + 1.35f, 0.13f, wallH, 0.13f, 0.48f, 0.38f, 0.20f);
    }
    drawBox(dl, 0.0f, y0 + wallH - 0.05f, D * 0.5f + 1.35f, W - 0.1f, 0.12f, 0.13f, 0.45f, 0.35f, 0.18f);
    const float zc = 0.55f, depth = D + 2.1f;
    if (tin) tinRoof(dl, y0 + wallH, W + 1.1f, 1.35f, depth, zc, h.center.x > 100.0f);
    else     thatchRoof(dl, y0 + wallH, W + 1.5f, 1.9f, depth, zc);
    // A string of chillies drying by the door.
    drawBox(dl, 1.2f, y0 + 1.7f, D * 0.5f + 0.12f, 0.45f, 0.35f, 0.04f, 0.78f, 0.15f, 0.10f);
}

void kitchenShed(DrawList &dl, const World &world) {
    const float night = world.env.night;
    drawBox(dl, 0.0f, 0.05f, 0.0f, 3.0f, 0.3f, 2.8f, 0.58f, 0.44f, 0.28f);
    drawBox(dl, 0.0f, 0.15f + 0.8f, 0.0f, 2.6f, 1.6f, 2.2f, 0.62f, 0.50f, 0.36f);
    drawBox(dl, 0.0f, 0.15f + 0.65f, 1.11f, 0.8f, 1.3f, 0.08f, 0.30f, 0.19f, 0.10f);           // door
    drawBox(dl, 0.0f, 0.15f + 1.6f, 0.0f, 2.62f, 0.22f, 2.22f, 0.26f, 0.22f, 0.19f);           // soot under the eaves
    thatchRoof(dl, 0.15f + 1.6f, 3.4f, 1.0f, 3.0f, 0.0f);
    // Clay stove outside, with a pot, and a stack of firewood.
    drawBox(dl, 1.9f, 0.3f, 0.8f, 0.8f, 0.5f, 0.6f, 0.55f, 0.40f, 0.27f);
    drawBox(dl, 1.9f, 0.58f, 0.8f, 0.5f, 0.12f, 0.4f, 0.14f, 0.10f, 0.08f);
    dl.emission(0.5f * night, 0.2f * night, 0.05f * night);
    drawBox(dl, 1.9f, 0.45f, 1.12f, 0.3f, 0.18f, 0.04f, 0.9f, 0.4f, 0.1f);                      // embers glow at night
    dl.clearEmission();
    for (int i = 0; i < 4; ++i)
        drawBox(dl, -1.7f, 0.2f + i * 0.11f, 0.8f + 0.04f * (i % 2), 0.12f, 0.1f, 1.0f, 0.45f, 0.33f, 0.2f);
}

void cowshed(DrawList &dl, const World &world) {
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2)
            drawBox(dl, i * 2.0f, 0.95f, j * 1.4f, 0.13f, 1.9f, 0.13f, BAMBOO[0], BAMBOO[1], BAMBOO[2]);
    thatchRoof(dl, 1.9f, 5.0f, 0.95f, 3.5f, 0.0f);
    drawBox(dl, 0.0f, 0.25f, -1.2f, 3.4f, 0.5f, 0.55f, 0.50f, 0.38f, 0.22f);                  // manger
    drawBox(dl, 0.0f, 0.45f, -1.2f, 3.0f, 0.06f, 0.38f, 0.78f, 0.66f, 0.32f);                 // hay in it
    drawBox(dl, 0.0f, 0.03f, 0.0f, 4.2f, 0.06f, 2.9f, 0.40f, 0.30f, 0.20f);                   // trampled floor
    drawBox(dl, 2.6f, 0.45f, 1.9f, 0.1f, 0.9f, 0.1f, 0.45f, 0.35f, 0.18f);                    // tether post
    // Hay stacked beside it after the harvest.
    float s = smooth01(world.crop.growth - 1.0f);
    if (s > 0.02f) {
        drawBox(dl, -3.6f, 0.4f * s, -2.2f, 1.7f, 0.8f * s, 1.7f, 0.80f, 0.66f, 0.30f);
        drawPyramid(dl, -3.6f, 0.8f * s, -2.2f, 1.8f, 1.7f * s, 1.8f, 0.86f, 0.72f, 0.34f);
    }
}

void tubeWell(DrawList &dl) {
    drawBox(dl, 0.0f, 0.06f, 0.0f, 1.0f, 0.14f, 1.0f, 0.62f, 0.34f, 0.26f);                   // brick platform
    drawBox(dl, 0.0f, 0.65f, 0.0f, 0.09f, 1.1f, 0.09f, 0.28f, 0.33f, 0.38f);
    drawBox(dl, 0.0f, 1.22f, 0.0f, 0.22f, 0.22f, 0.22f, 0.20f, 0.26f, 0.32f);
    dl.push();
    dl.translate(0.0f, 1.25f, 0.0f);
    dl.rotate(20.0f, 0.0f, 0.0f, 1.0f);
    drawBox(dl, 0.35f, 0.0f, 0.0f, 0.8f, 0.05f, 0.06f, 0.18f, 0.18f, 0.2f);                   // handle
    dl.pop();
    drawBox(dl, -0.2f, 0.85f, 0.0f, 0.3f, 0.06f, 0.07f, 0.28f, 0.33f, 0.38f);                 // spout
}

void clothesline(DrawList &dl) {
    const float z = 0.0f;
    drawBox(dl, LINE_X0, 1.0f, z, 0.07f, 2.0f, 0.07f, BAMBOO[0], BAMBOO[1], BAMBOO[2]);
    drawBox(dl, LINE_X1, 1.0f, z, 0.07f, 2.0f, 0.07f, BAMBOO[0], BAMBOO[1], BAMBOO[2]);
    drawBox(dl, (LINE_X0 + LINE_X1) * 0.5f, 1.85f, z, LINE_X1 - LINE_X0, 0.02f, 0.02f, 0.3f, 0.3f, 0.3f);
    const float cloth[3][3] = {{0.75f, 0.18f, 0.20f}, {0.22f, 0.40f, 0.70f}, {0.92f, 0.80f, 0.30f}};
    for (int i = 0; i < 3; ++i)
        drawBox(dl, LINE_X0 + 0.6f + i * 0.85f, 1.45f, z, 0.62f, 0.75f, 0.03f, cloth[i][0], cloth[i][1], cloth[i][2]);
}

void fence(DrawList &dl) {
    for (float x = -FENCE_HALF; x <= FENCE_HALF + 0.01f; x += 0.9f) {
        drawBox(dl, x, 0.55f, 0.0f, 0.08f, 1.1f, 0.08f, BAMBOO[0] * 0.9f, BAMBOO[1] * 0.9f, BAMBOO[2] * 0.9f);
    }
    for (int r = 0; r < 3; ++r)
        drawBox(dl, 0.0f, 0.3f + r * 0.35f, 0.0f, FENCE_HALF * 2.0f, 0.05f, 0.05f, BAMBOO[0], BAMBOO[1], BAMBOO[2]);
    for (float x = -FENCE_HALF + 0.45f; x < FENCE_HALF; x += 0.45f)                         // woven slats
        drawBox(dl, x, 0.55f, 0.03f, 0.04f, 1.0f, 0.02f, 0.58f, 0.5f, 0.3f);
}

} // namespace

const std::vector<Homestead> &homesteads() { build(); return g_homes; }

void homesteadToWorld(const Homestead &h, float lx, float lz, float &wx, float &wz) {
    float a = h.rotDeg * DEG2RAD;
    wx = h.center.x + lx * std::cos(a) + lz * std::sin(a);
    wz = h.center.y - lx * std::sin(a) + lz * std::cos(a);
}

void drawHomesteads(DrawList &dl, const World &world) {
    for (const Homestead &h : homesteads()) {
        beginPlace(dl, h.center.x, HOUSE_Y, h.center.y, h.rotDeg, 1.0f);
        if (!h.farmer) dwelling(dl, world, h);
        dl.push(); dl.translate(KITCHEN_X, 0.0f, KITCHEN_Z); kitchenShed(dl, world); dl.pop();
        dl.push(); dl.translate(COWSHED_X, 0.0f, COWSHED_Z); cowshed(dl, world); dl.pop();
        dl.push(); dl.translate(WELL_X, 0.0f, WELL_Z); tubeWell(dl); dl.pop();
        dl.push(); dl.translate(0.0f, 0.0f, LINE_Z); clothesline(dl); dl.pop();
        dl.push(); dl.translate(0.0f, 0.0f, FENCE_Z); fence(dl); dl.pop();
        endPlace(dl);
    }
}

std::vector<HomesteadSolid> homesteadSolids() {
    std::vector<HomesteadSolid> out;
    for (const Homestead &h : homesteads()) {
        auto world = [&](float lx, float lz) {
            float x, z;
            homesteadToWorld(h, lx, lz, x, z);
            return glm::vec2(x, z);
        };
        auto box = [&](float lx, float lz, float hx, float hz) {
            HomesteadSolid s;
            s.circle = false;
            s.c = world(lx, lz);
            s.half = {hx, hz};
            s.angleDeg = -h.rotDeg;
            out.push_back(s);
        };
        auto post = [&](float lx, float lz, float r) {
            HomesteadSolid s;
            s.c = world(lx, lz);
            s.r = r;
            out.push_back(s);
        };
        if (!h.farmer) box(0.0f, 0.0f, HOUSE_W * 0.5f + 0.3f, HOUSE_D * 0.5f + 0.3f);
        box(KITCHEN_X, KITCHEN_Z, 1.45f, 1.45f);                         // kitchen shed (with its plinth)
        for (int i = -1; i <= 1; i += 2)                                  // cowshed posts and manger
            for (int j = -1; j <= 1; j += 2) post(COWSHED_X + i * 2.0f, COWSHED_Z + j * 1.4f, 0.12f);
        box(COWSHED_X, COWSHED_Z - 1.2f, 1.7f, 0.3f);
        post(WELL_X, WELL_Z, 0.45f);
        post(LINE_X0, LINE_Z, 0.1f);
        post(LINE_X1, LINE_Z, 0.1f);
        box(0.0f, FENCE_Z, FENCE_HALF, 0.08f);
    }
    return out;
}

} // namespace dk
