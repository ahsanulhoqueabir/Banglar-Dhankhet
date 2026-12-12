#include "world/Farmer.h"

#include "core/MathUtil.h"
#include "renderer/Primitives.h"
#include "world/Fields.h"

namespace dk {
namespace {

// Route between the field gate and the stool at home.
const float ROUTE[][2] = {
    {2.0f, WALKWAY_Z}, {12.2f, WALKWAY_Z}, {13.4f, -1.6f},
    {FARMER_HOME_X, FARMER_HOME_Z},
};
const int ROUTE_N = sizeof(ROUTE) / sizeof(ROUTE[0]);

// Point at fraction t (0..1, by arc length) along ROUTE.
void routePoint(float t, float &x, float &z) {
    float total = 0.0f, len[8];
    for (int i = 0; i < ROUTE_N - 1; ++i) {
        len[i] = std::hypot(ROUTE[i + 1][0] - ROUTE[i][0], ROUTE[i + 1][1] - ROUTE[i][1]);
        total += len[i];
    }
    float d = clampf(t, 0.0f, 1.0f) * total;
    for (int i = 0; i < ROUTE_N - 1; ++i) {
        if (d <= len[i] || i == ROUTE_N - 2) {
            float u = (len[i] > 0.0f) ? clampf(d / len[i], 0.0f, 1.0f) : 0.0f;
            x = lerpf(ROUTE[i][0], ROUTE[i + 1][0], u);
            z = lerpf(ROUTE[i][1], ROUTE[i + 1][1], u);
            return;
        }
        d -= len[i];
    }
}

// Back-and-forth working path through the front plots.
void workPoint(float t, float &x, float &z) {
    float p = t * 0.22f;
    x = -7.0f + 14.0f * (0.5f + 0.5f * std::sin(p));
    z = 5.0f + std::sin(p * 0.7f);
}

// Where the farmer should be at this hour, and what he is doing.
FarmerActivity farmerTarget(const Clock &clock, float &x, float &z) {
    const float hour = clock.hour;
    const float gx = ROUTE[0][0], gz = ROUTE[0][1];
    float wx, wz;
    workPoint(clock.animTime, wx, wz);
    if (hour >= 18.5f || hour < 5.0f) {
        x = FARMER_HOME_X; z = FARMER_HOME_Z; return ACT_REST;
    }
    if (hour < 6.0f) { routePoint(1.0f - smooth01(hour - 5.0f), x, z); return ACT_TO_FIELD; }
    if (hour < 6.5f) {
        float t = smooth01((hour - 6.0f) / 0.5f);
        x = lerpf(gx, wx, t); z = lerpf(gz, wz, t); return ACT_TO_FIELD;
    }
    if (hour < 16.5f) { x = wx; z = wz; return ACT_WORKING; }
    if (hour < 17.0f) {
        float t = smooth01((hour - 16.5f) / 0.5f);
        x = lerpf(wx, gx, t); z = lerpf(wz, gz, t); return ACT_FINISHING;
    }
    routePoint(smooth01((hour - 17.0f) / 1.5f), x, z);
    return ACT_TO_HOME;
}

} // namespace

const char *farmerStatus(const Farmer &farmer) {
    switch (farmer.activity) {
        case ACT_REST:      return "Resting by the lantern";
        case ACT_TO_FIELD:  return "Walking to the field";
        case ACT_WORKING:   return "Working in the paddy";
        case ACT_FINISHING: return "Finishing work";
        case ACT_TO_HOME:   return "Walking home";
    }
    return "";
}

void updateFarmer(World &world, float dt, bool snap) {
    Farmer &f = world.farmer;
    float tx, tz;
    f.activity = farmerTarget(world.clock, tx, tz);
    float dx = tx - f.x, dz = tz - f.z;
    float dist = std::sqrt(dx * dx + dz * dz);
    bool rest = (f.activity == ACT_REST);

    if (snap || dist > 3.0f) {            // time jumped: teleport, no stride
        f.x = tx; f.z = tz;
        f.y = groundHeightAt(tx, tz);
        f.sit = rest ? 1.0f : 0.0f;
        f.walk = 0.0f;
        if (rest) f.heading = FARMER_REST_HEAD;
        return;
    }
    f.x = tx; f.z = tz;
    float targetHead = f.heading;
    if (dist > 1e-4f)  targetHead = std::atan2(dx, dz) * RAD2DEG;
    else if (rest)     targetHead = FARMER_REST_HEAD;
    float diff = std::fmod(targetHead - f.heading + 540.0f, 360.0f) - 180.0f;
    f.heading += diff * std::min(1.0f, dt * 8.0f);

    f.stride += dist * 3.2f;
    float speed = (dt > 0.0f) ? dist / dt : 0.0f;
    f.walk = approach(f.walk, clampf(speed / 1.0f, 0.0f, 1.0f), 6.0f, dt);
    f.sit  = approach(f.sit, rest ? 1.0f : 0.0f, 2.5f, dt);
    float plant = 0.0f;
    if (f.activity == ACT_WORKING && world.clock.animate) {
        float c = 0.5f + 0.5f * std::sin(world.clock.animTime * 0.9f);
        plant = c * c * 30.0f;
    }
    f.bend = approach(f.bend, plant, 4.0f, dt);
    f.y = approach(f.y, groundHeightAt(f.x, f.z), 10.0f, dt);
}

// Farmer model, facing +z: white long shirt, checked blue sarong folded up
// for field work, red cotton towel over the shoulder, palm-leaf hat and a spade.
void drawFarmer(DrawList &dl, const World &world) {
    const Farmer &f = world.farmer;
    static const float SARONG[3]   = {0.15f, 0.25f, 0.55f};
    static const float SARONG_D[3] = {0.10f, 0.17f, 0.40f};
    static const float SHIRT[3]    = {0.93f, 0.91f, 0.86f};
    static const float SKIN[3]     = {0.62f, 0.44f, 0.30f};
    float swing = std::sin(f.stride) * 28.0f * f.walk;
    float hipY  = 0.76f - 0.34f * f.sit;

    beginPlace(dl, f.x, f.y, f.z, f.heading, 1.0f);
    // Legs: thigh + shin + foot, hinged at hip and knee.
    for (int s = -1; s <= 1; s += 2) {
        float thigh = s * swing - 85.0f * f.sit;
        float knee  = 85.0f * f.sit
                      + 18.0f * f.walk * std::max(0.0f, std::sin(f.stride + s * 1.6f));
        dl.push();
        dl.translate(s * 0.16f, hipY, 0.0f);
        dl.rotate(thigh, 1.0f, 0.0f, 0.0f);
        drawBoxC(dl, 0.0f, -0.19f, 0.0f, 0.26f, 0.40f, 0.28f, SARONG);
        dl.translate(0.0f, -0.38f, 0.0f);
        dl.rotate(knee, 1.0f, 0.0f, 0.0f);
        drawBoxC(dl, 0.0f, -0.17f, 0.0f, 0.20f, 0.34f, 0.22f, SKIN);
        drawBox(dl, 0.0f, -0.36f, 0.05f, 0.20f, 0.06f, 0.30f, 0.40f, 0.28f, 0.18f);
        dl.pop();
    }
    // Upper body, leaning forward from the hip while planting.
    dl.push();
    dl.translate(0.0f, hipY, 0.0f);
    dl.rotate(f.bend, 1.0f, 0.0f, 0.0f);
    drawBoxC(dl, 0.0f, -0.06f, 0.0f, 0.62f, 0.26f, 0.36f, SARONG);     // waist
    drawBoxC(dl, 0.0f, -0.10f, 0.0f, 0.63f, 0.05f, 0.37f, SARONG_D);   // check stripe
    drawBoxC(dl, 0.0f, 0.36f, 0.0f, 0.72f, 0.66f, 0.40f, SHIRT);       // shirt
    drawBox(dl, -0.27f, 0.44f, 0.0f, 0.15f, 0.62f, 0.43f, 0.85f, 0.20f, 0.15f);   // towel
    drawBox(dl, -0.27f, 0.44f, 0.0f, 0.155f, 0.06f, 0.435f, 0.95f, 0.85f, 0.75f);
    // Arms (swing opposite to the legs; rest on the knees when sitting).
    for (int s = -1; s <= 1; s += 2) {
        dl.push();
        dl.translate(s * 0.47f, 0.62f, 0.0f);
        dl.rotate(-s * swing * 0.7f - 45.0f * f.sit - f.bend * 0.8f, 1.0f, 0.0f, 0.0f);
        drawBoxC(dl, 0.0f, -0.30f, 0.0f, 0.19f, 0.60f, 0.20f, SHIRT);
        drawBoxC(dl, 0.0f, -0.66f, 0.0f, 0.16f, 0.13f, 0.16f, SKIN);
        if (s > 0 && f.sit < 0.5f) {                 // spade in the right hand
            drawBoxC(dl, 0.0f, -0.70f, 0.14f, 0.08f, 1.25f, 0.08f, COL_WOOD);
            drawBox(dl, 0.0f, -1.30f, 0.14f, 0.32f, 0.24f, 0.05f, 0.45f, 0.45f, 0.48f);
        }
        dl.pop();
    }
    // Head, hair, eyes and hat.
    drawBoxC(dl, 0.0f, 0.90f, 0.0f, 0.40f, 0.40f, 0.38f, SKIN);
    drawBox(dl, 0.0f, 0.98f, -0.10f, 0.42f, 0.24f, 0.20f, 0.10f, 0.08f, 0.07f);
    for (int s = -1; s <= 1; s += 2)
        drawBox(dl, s * 0.09f, 0.93f, 0.195f, 0.06f, 0.05f, 0.02f, 0.08f, 0.06f, 0.05f);
    drawPyramid(dl, 0.0f, 1.07f, 0.0f, 1.15f, 0.06f, 1.15f, 0.80f, 0.65f, 0.28f);
    drawPyramid(dl, 0.0f, 1.08f, 0.0f, 0.80f, 0.42f, 0.80f, 0.86f, 0.71f, 0.31f);
    dl.pop();
    endPlace(dl);
}

} // namespace dk
