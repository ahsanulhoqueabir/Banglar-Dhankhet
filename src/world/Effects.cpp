#include "world/Effects.h"

#include "core/MathUtil.h"
#include "renderer/Primitives.h"
#include "world/Fields.h"
#include "world/Village.h"

namespace dk {
namespace {

// Soft blob shadow pushed away from the light.
void drawShadow(DrawList &dl, const Environment &env, float x, float y, float z,
                float radius, float height) {
    const float *L = env.lightDir;
    float k = height * 0.35f / std::max(L[1], 0.3f);
    float ox = clampf(-L[0] * k, -3.0f, 3.0f), oz = clampf(-L[2] * k, -3.0f, 3.0f);
    float cx = x + ox * 0.5f, cz = z + oz * 0.5f;
    const int SEG = 16;
    const glm::vec4 inner(0.0f, 0.0f, 0.0f, env.shadowAlpha), outer(0.0f);
    const glm::vec3 center(cx, y, cz);
    auto rim = [&](int i) {
        float a = i * 2.0f * PI / SEG;
        return glm::vec3(cx + std::cos(a) * (radius + std::fabs(ox) * 0.4f), y,
                         cz + std::sin(a) * (radius + std::fabs(oz) * 0.4f));
    };
    for (int i = 0; i < SEG; ++i)
        dl.triColored(center, inner, rim(i), outer, rim(i + 1), outer);
}

} // namespace

void lanternPosition(float out[3]) {
    houseToWorld(-1.2f, 2.3f, out[0], out[2]);
    out[1] = HOUSE_Y + PLINTH_H + 0.9f;
}

// Fireflies blinking over the paddy, the homestead and the pond at night.
void drawFireflies(DrawList &dl, const World &world) {
    float a = world.env.night * (1.0f - world.weather.rain);
    if (a < 0.05f) return;
    const float t = world.clock.animTime;
    for (int i = 0; i < 260; ++i) {
        float x = 10.0f + (hash01(i + 1100) - 0.5f) * 140.0f + std::sin(t * 0.4f + i) * 0.8f;
        float z = (hash01(i + 1200) - 0.5f) * 90.0f + std::cos(t * 0.3f + i) * 0.8f;
        float y = groundHeightAt(x, z) + 0.6f + hash01(i + 1300) * 1.8f
                  + std::sin(t * 0.9f + i * 2.0f) * 0.2f;
        float blink = std::max(0.0f, std::sin(t * 2.2f + i * 1.7f));
        dl.point(glm::vec3(x, y, z), glm::vec4(0.85f, 1.0f, 0.35f, blink * blink * a));
    }
}

// Monsoon rain: falling streaks around the camera target.
void drawRain(DrawList &dl, const World &world, const CameraView &view) {
    float r = world.weather.rain;
    if (r < 0.02f) return;
    const int MAX_DROPS = 2400;
    const float HEIGHT = 30.0f, FALL = 22.0f;
    int count = static_cast<int>(MAX_DROPS * r);
    float c = 0.75f * (1.0f - 0.5f * world.env.night);
    for (int i = 0; i < count; ++i) {
        float x = view.target[0] + (hash01(i + 2000) - 0.5f) * 110.0f;
        float z = view.target[2] + (hash01(i + 3000) - 0.5f) * 90.0f;
        float y = std::fmod(hash01(i + 4000) * HEIGHT - world.clock.realTime * FALL, HEIGHT);
        if (y < 0.0f) y += HEIGHT;
        dl.line(glm::vec3(x + 0.12f, y + 0.7f, z), glm::vec4(c, c, c * 1.1f, 0.0f),
                glm::vec3(x, y, z), glm::vec4(c, c, c * 1.1f, 0.55f * r));
    }
}

// Warm glow around the lantern at night.
void drawLampGlow(DrawList &dl, const World &world, const CameraView &view) {
    float n = world.env.night;
    if (n < 0.05f) return;
    float c[3];
    houseToWorld(-1.2f, 1.95f, c[0], c[2]);
    c[1] = HOUSE_Y + PLINTH_H + 0.82f;
    drawBillboardDisc(dl, c, 1.4f, view.right, view.up, 1.0f, 0.65f, 0.25f, 0.18f * n);
    drawBillboardDisc(dl, c, 0.6f, view.right, view.up, 1.0f, 0.80f, 0.40f, 0.35f * n);
}

void drawShadows(DrawList &dl, const World &world) {
    const Environment &env = world.env;
    if (env.shadowAlpha < 0.01f) return;
    const Farmer &f = world.farmer;
    drawShadow(dl, env, f.x, f.y + 0.02f, f.z, 0.55f, 1.8f);
    for (const TreeSpot &t : leafyTrees())
        drawShadow(dl, env, t.x, t.y + 0.03f, t.z, 1.5f * t.s, 4.0f * t.s);
    for (const TreeSpot &t : palmTrees())
        drawShadow(dl, env, t.x, t.y + 0.03f, t.z, 1.8f, t.s * 0.8f);
    drawShadow(dl, env, HOUSE_X, HOUSE_Y + 0.03f, HOUSE_Z, 3.4f, 3.0f);
}

} // namespace dk
