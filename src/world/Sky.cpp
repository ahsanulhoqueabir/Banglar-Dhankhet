#include "world/Sky.h"

#include "core/MathUtil.h"
#include "renderer/Primitives.h"

namespace dk {
namespace {
constexpr float SKY_RADIUS   = 140.0f;   // sky cylinder drawn around the eye
constexpr float SKY_DISTANCE = 120.0f;   // distance of stars, sun and moon
} // namespace

// Gradient sky cylinder centred on the eye so it looks infinitely far away.
void drawSkyDome(DrawList &dl, const World &world, const CameraView &view) {
    const float *e = view.eye;
    const Environment &env = world.env;
    const int SEG = 36;
    const float rings[4] = {-40.0f, 4.0f, 55.0f, 110.0f};
    const float *cols[4] = {env.horizon, env.horizon, env.zenith, env.zenith};
    for (int r = 0; r < 3; ++r) {
        glm::vec4 c0(cols[r][0], cols[r][1], cols[r][2], 1.0f);
        glm::vec4 c1(cols[r + 1][0], cols[r + 1][1], cols[r + 1][2], 1.0f);
        for (int i = 0; i < SEG; ++i) {
            float a0 = i * 2.0f * PI / SEG, a1 = (i + 1) * 2.0f * PI / SEG;
            float x0 = e[0] + std::cos(a0) * SKY_RADIUS, z0 = e[2] + std::sin(a0) * SKY_RADIUS;
            float x1 = e[0] + std::cos(a1) * SKY_RADIUS, z1 = e[2] + std::sin(a1) * SKY_RADIUS;
            glm::vec3 p00(x0, rings[r], z0), p10(x1, rings[r], z1);
            glm::vec3 p11(x1, rings[r + 1], z1), p01(x0, rings[r + 1], z0);
            dl.triColored(p00, c0, p10, c0, p11, c1);
            dl.triColored(p00, c0, p11, c1, p01, c1);
        }
    }
}

// Stars: fixed directions on the dome, twinkling, hidden by rain.
void drawStars(DrawList &dl, const World &world, const CameraView &view) {
    float starA = world.env.night * (1.0f - clampf(std::max(world.weather.rain, std::max(world.weather.cloud, world.weather.fog)), 0.0f, 1.0f));
    if (starA <= 0.02f) return;
    const float *e = view.eye;
    for (int i = 0; i < 260; ++i) {
        float az = hash01(i) * 2.0f * PI;
        float el = 0.08f + hash01(i + 300) * 1.3f;
        float d[3] = {std::cos(el) * std::cos(az), std::sin(el), std::cos(el) * std::sin(az)};
        float b = (0.45f + 0.55f * hash01(i + 600))
                  * (0.75f + 0.25f * std::sin(world.clock.realTime * 3.0f + i));
        dl.point(glm::vec3(e[0] + d[0] * SKY_DISTANCE, e[1] + d[1] * SKY_DISTANCE,
                           e[2] + d[2] * SKY_DISTANCE),
                 glm::vec4(1.0f, 1.0f, 0.95f, b * starA));
    }
}

void drawSunAndMoon(DrawList &dl, const World &world, const CameraView &view) {
    const float *e = view.eye;
    const float rain = std::max(world.weather.rain, std::max(0.5f * world.weather.cloud, 0.9f * world.weather.fog));
    // Sun with a soft halo; warmer near the horizon.
    const float *s = world.env.sunDir;
    if (s[1] > -0.06f) {
        float c[3] = {e[0] + s[0] * SKY_DISTANCE, e[1] + s[1] * SKY_DISTANCE,
                      e[2] + s[2] * SKY_DISTANCE};
        float warm = clampf(s[1] * 3.0f, 0.0f, 1.0f);
        float vis = 1.0f - 0.75f * rain;
        drawBillboardDisc(dl, c, 11.0f, view.right, view.up,
                          1.0f, lerpf(0.6f, 0.9f, warm), 0.4f, 0.22f * vis);
        drawBillboardDisc(dl, c, 7.5f, view.right, view.up,
                          1.0f, lerpf(0.65f, 0.92f, warm), 0.5f, 0.25f * vis);
        drawBillboardDisc(dl, c, 5.0f, view.right, view.up,
                          1.0f, lerpf(0.55f, 0.95f, warm), lerpf(0.2f, 0.7f, warm), vis);
    }
    // Moon with two craters, fading in at night.
    const float *m = world.env.moonDir;
    float moonA = world.env.night * (1.0f - 0.7f * rain);
    if (m[1] > -0.06f && moonA > 0.02f) {
        float c[3] = {e[0] + m[0] * SKY_DISTANCE, e[1] + m[1] * SKY_DISTANCE,
                      e[2] + m[2] * SKY_DISTANCE};
        drawBillboardDisc(dl, c, 7.0f, view.right, view.up, 0.8f, 0.85f, 1.0f, 0.10f * moonA);
        drawBillboardDisc(dl, c, 3.6f, view.right, view.up, 0.94f, 0.94f, 0.86f, moonA);
        float c1[3], c2[3];
        for (int i = 0; i < 3; ++i) {
            c1[i] = c[i] + view.right[i] * 1.1f + view.up[i] * 0.8f;
            c2[i] = c[i] - view.right[i] * 0.9f - view.up[i] * 1.0f;
        }
        drawBillboardDisc(dl, c1, 0.8f, view.right, view.up, 0.78f, 0.78f, 0.74f, moonA);
        drawBillboardDisc(dl, c2, 0.55f, view.right, view.up, 0.80f, 0.80f, 0.76f, moonA);
    }
}

// Clouds: flattened boxes that drift and wrap. More and darker in rain.
void drawClouds(DrawList &dl, const World &world) {
    static const float baseX[7] = {-100.0f, -32.0f, 40.0f, 96.0f, -64.0f, 8.0f, 72.0f};
    static const float baseY[7] = {62.0f, 72.0f, 58.0f, 66.0f, 52.0f, 56.0f, 50.0f};
    static const float speed[7] = {1.2f, 0.9f, 1.4f, 1.0f, 1.6f, 1.3f, 1.5f};
    const float rain = std::max(world.weather.rain, world.weather.cloud);   // cover
    const float thin = 1.0f - 0.85f * world.weather.fog;                   // fog hides clouds
    float light = 0.35f + 0.65f * (1.0f - world.env.night);
    float c = light * (1.0f - 0.45f * std::max(world.weather.rain, 0.6f * world.weather.cloud));
    float tint[3];
    for (int i = 0; i < 3; ++i) tint[i] = c * lerpf(1.0f, world.env.light[i], 0.25f);
    for (int i = 0; i < 7; ++i) {
        float size = ((i < 4) ? 1.0f : smooth01(rain * 1.5f - (i - 4) * 0.15f)) * thin;
        if (size < 0.02f) continue;
        float x = baseX[i] + world.clock.animTime * speed[i] * (1.0f + world.weather.rain);
        x = std::fmod(x + 160.0f, 320.0f); if (x < 0.0f) x += 320.0f; x -= 160.0f;
        float y = baseY[i], z = -110.0f - i * 9.0f;
        float w = size * 4.0f;
        drawBox(dl, x, y, z, 5.0f * w, 1.2f * w, 1.5f * w, tint[0], tint[1], tint[2]);
        drawBox(dl, x - 1.8f * w, y - 0.2f * w, z, 3.0f * w, 1.0f * w, 1.5f * w,
                tint[0] * 0.95f, tint[1] * 0.95f, tint[2] * 0.95f);
        drawBox(dl, x + 1.8f * w, y - 0.2f * w, z, 3.0f * w, 1.0f * w, 1.5f * w,
                tint[0] * 0.95f, tint[1] * 0.95f, tint[2] * 0.95f);
    }
}

// A small flock of birds flying over the fields by day.
void drawBirds(DrawList &dl, const World &world) {
    if (world.env.night > 0.3f || world.weather.rain > 0.5f || world.weather.fog > 0.5f) return;
    const float t = world.clock.animTime;
    const float PATH = 110.0f;
    float along = std::fmod(t * 3.0f, PATH) - PATH * 0.5f;
    const float dirX = 0.6f, dirZ = 0.8f;
    float head = std::atan2(dirX, dirZ) * RAD2DEG;
    dl.color(0.12f, 0.12f, 0.14f);
    for (int b = 0; b < 5; ++b) {
        int row = (b + 1) / 2, side = (b % 2) ? -1 : 1;
        float bx = along * dirX, bz = along * dirZ;
        float flap = std::sin(t * 9.0f + b) * 0.35f;
        beginPlace(dl, bx, 20.0f + 0.4f * std::sin(t + b), bz - 6.0f, head, 1.0f);
        dl.translate(side * row * 1.1f, 0.0f, -row * 1.2f);
        dl.tri(0.0f, 0.0f, 0.25f, -0.9f, flap, -0.1f, 0.0f, 0.0f, -0.2f);
        dl.tri(0.0f, 0.0f, 0.25f, 0.0f, 0.0f, -0.2f, 0.9f, flap, -0.1f);
        endPlace(dl);
    }
}

} // namespace dk
