#include "world/Environment.h"

#include "core/MathUtil.h"

#include <cstdio>

namespace dk {
namespace {

struct SkyKey { float hour; float sky[3]; float light[3]; float strength; };
const SkyKey SKY_KEYS[] = {
    { 0.0f, {0.02f, 0.03f, 0.10f}, {0.25f, 0.30f, 0.50f}, 0.05f},  // midnight
    { 5.0f, {0.10f, 0.12f, 0.30f}, {0.35f, 0.35f, 0.55f}, 0.10f},  // pre-dawn
    { 6.5f, {0.98f, 0.55f, 0.25f}, {1.00f, 0.60f, 0.30f}, 0.55f},  // dawn
    { 8.0f, {0.45f, 0.70f, 0.95f}, {1.00f, 0.95f, 0.85f}, 0.85f},  // morning
    {12.0f, {0.35f, 0.65f, 0.98f}, {1.00f, 1.00f, 0.95f}, 1.00f},  // noon
    {16.0f, {0.50f, 0.70f, 0.95f}, {1.00f, 0.90f, 0.70f}, 0.90f},  // afternoon
    {18.0f, {0.95f, 0.45f, 0.25f}, {1.00f, 0.55f, 0.25f}, 0.50f},  // dusk
    {19.5f, {0.25f, 0.15f, 0.35f}, {0.45f, 0.35f, 0.60f}, 0.20f},  // twilight
    {21.0f, {0.05f, 0.06f, 0.16f}, {0.30f, 0.35f, 0.60f}, 0.08f},  // night
    {24.0f, {0.02f, 0.03f, 0.10f}, {0.25f, 0.30f, 0.50f}, 0.05f},  // midnight
};
const int SKY_KEY_COUNT = sizeof(SKY_KEYS) / sizeof(SKY_KEYS[0]);

// Direction to a body that rises in the east (+x) at 06:00 (hour offset
// applied), peaks at noon and sets in the west (-x) at 18:00. 'height' sets
// how high the arc climbs (the moon uses a lower arc so it stays in view).
void celestialDir(float hour, float height, float out[3]) {
    float ang = (hour - 6.0f) / 12.0f * PI;
    out[0] = std::cos(ang) * 38.0f;
    out[1] = std::sin(ang) * height + 1.0f;
    out[2] = -50.0f;
    normalize3(out);
}

float nightFactor(float hour) {
    if (hour >= 19.5f || hour < 5.0f) return 1.0f;
    if (hour >= 18.0f) return (hour - 18.0f) / 1.5f;
    if (hour < 6.5f)   return 1.0f - (hour - 5.0f) / 1.5f;
    return 0.0f;
}

} // namespace

void sampleSky(float hour, float sky[3], float light[3], float &strength) {
    const SkyKey *a = &SKY_KEYS[0], *b = &SKY_KEYS[SKY_KEY_COUNT - 1];
    for (int i = 0; i < SKY_KEY_COUNT - 1; ++i) {
        if (hour >= SKY_KEYS[i].hour && hour <= SKY_KEYS[i + 1].hour) {
            a = &SKY_KEYS[i]; b = &SKY_KEYS[i + 1]; break;
        }
    }
    float span = b->hour - a->hour;
    float t = (span > 0.0f) ? (hour - a->hour) / span : 0.0f;
    lerp3(a->sky, b->sky, t, sky);
    lerp3(a->light, b->light, t, light);
    strength = lerpf(a->strength, b->strength, t);
}

const char *phaseName(float hour) {
    if (hour < 5.0f)  return "Night";
    if (hour < 7.0f)  return "Dawn";
    if (hour < 11.0f) return "Morning";
    if (hour < 14.0f) return "Noon";
    if (hour < 17.0f) return "Afternoon";
    if (hour < 19.0f) return "Dusk";
    return "Night";
}

void formatTime(float hour, char *buf, int size) {
    int total = static_cast<int>(hour * 60.0f) % (24 * 60);
    int h = total / 60, m = total % 60;
    int h12 = h % 12; if (h12 == 0) h12 = 12;
    std::snprintf(buf, size, "%02d:%02d %s", h12, m, h < 12 ? "AM" : "PM");
}

void computeEnvironment(World &world) {
    Environment &e = world.env;
    const float hour = world.clock.hour;
    const Weather &wx = world.weather;
    const float rain = wx.rain, cloud = wx.cloud, fog = wx.fog;
    float sky[3];
    sampleSky(hour, sky, e.light, e.strength);
    e.night = nightFactor(hour);

    // Overcast: pull the sky towards grey and dim the sun under cloud, in
    // the rain and in fog.
    e.overcast = clampf(std::max(0.65f * rain + 0.35f * cloud * 0.0f, 0.55f * cloud) + 0.8f * fog, 0.0f, 1.0f);
    float grey = 0.46f * (1.0f - 0.8f * e.night);
    const float overcast[3] = {grey, grey * 1.04f, grey * 1.12f};
    float amount = std::max(0.65f * rain, 0.5f * cloud);
    lerp3(sky, overcast, amount, e.zenith);
    // Fog turns the whole sky into a pale, lit haze.
    float foggy = 0.78f * (1.0f - 0.75f * e.night);
    const float fogSky[3] = {foggy * 0.96f, foggy, foggy * 1.03f};
    float tmp[3] = {e.zenith[0], e.zenith[1], e.zenith[2]};
    lerp3(tmp, fogSky, 0.85f * fog, e.zenith);
    e.strength *= 1.0f - 0.55f * rain - 0.30f * cloud * (1.0f - rain) - 0.35f * fog;

    // Horizon is lighter and warmer than the zenith (sky gradient + fog).
    const float haze[3] = {0.95f, 0.88f, 0.80f};
    float hazeAmt = 0.35f * (1.0f - e.night) + 0.10f;
    lerp3(e.zenith, haze, hazeAmt * (1.0f - 0.5f * std::max(rain, 0.6f * cloud)), e.horizon);
    float tmp2[3] = {e.horizon[0], e.horizon[1], e.horizon[2]};
    lerp3(tmp2, fogSky, fog, e.horizon);
    for (int i = 0; i < 3; ++i) e.horizon[i] = std::min(e.horizon[i], 1.0f);

    celestialDir(hour, 30.0f, e.sunDir);
    celestialDir(wrapHour(hour - 12.0f), 11.0f, e.moonDir);

    // Main light: the sun by day, the moon by night (blended at dusk/dawn).
    // The light never goes below about 14 degrees, so that low sun still
    // lights the ground and casts shadows of a sensible length.
    auto lifted = [](const float d[3], float out[3]) {
        float hl = std::sqrt(d[0] * d[0] + d[2] * d[2]);
        out[0] = d[0]; out[1] = std::max(d[1], 0.25f * hl); out[2] = d[2];
    };
    float sunUp[3], moonUp[3];
    lifted(e.sunDir, sunUp);
    lifted(e.moonDir, moonUp);
    lerp3(sunUp, moonUp, e.night, e.lightDir);
    normalize3(e.lightDir);

    e.shadowAlpha = 0.38f * (1.0f - e.night) * (1.0f - 0.75f * std::max(rain, e.overcast));

    // Distance fog: far in clear weather, close in the rain, a wall in fog.
    // A light mist also hangs over the fields around dawn.
    float mist = std::exp(-((hour - 5.9f) * (hour - 5.9f)) / 1.1f);
    float start = lerpf(110.0f, 30.0f, rain);
    float end   = lerpf(560.0f, 230.0f, rain);
    start = lerpf(start, 6.0f, fog);
    end   = lerpf(end, 95.0f, fog);
    start = lerpf(start, 25.0f, 0.5f * mist * (1.0f - fog));
    end   = lerpf(end, 300.0f, 0.5f * mist * (1.0f - fog));
    e.fogStart = start;
    e.fogEnd = end;
}

} // namespace dk
