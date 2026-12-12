#include "world/World.h"

#include "core/MathUtil.h"
#include "world/Environment.h"
#include "world/Farmer.h"

namespace dk {

void World::update(float dt, bool snap) {
    clock.realTime += dt;
    if (clock.animate) clock.animTime += dt;
    if (!clock.paused)
        clock.hour = wrapHour(clock.hour + dt * (24.0f / CYCLE_SECONDS) * clock.speed());

    {
        const int st = weather.state;
        const float tRain  = (st == WEATHER_RAIN) ? 1.0f : 0.0f;
        const float tCloud = (st == WEATHER_CLOUDY || st == WEATHER_RAIN) ? 1.0f
                           : (st == WEATHER_FOG ? 0.35f : 0.0f);
        const float tFog   = (st == WEATHER_FOG) ? 1.0f : 0.0f;
        weather.rain  = approach(weather.rain, tRain, 0.35f, dt);
        weather.cloud = approach(weather.cloud, tCloud, 0.30f, dt);
        weather.fog   = approach(weather.fog, tFog, 0.25f, dt);
        // The ground soaks quickly and takes a long time to dry.
        weather.wet = approach(weather.wet, tRain > 0.5f ? 1.0f : 0.0f, tRain > 0.5f ? 0.3f : 0.03f, dt);
    }
    crop.growth  = approach(crop.growth, static_cast<float>(crop.stage), 1.5f, dt);
    updateFarmer(*this, dt, snap);
    computeEnvironment(*this);
}

void Weather::snapTo(int s) {
    state = s;
    rain  = (s == WEATHER_RAIN) ? 1.0f : 0.0f;
    cloud = (s == WEATHER_CLOUDY || s == WEATHER_RAIN) ? 1.0f : (s == WEATHER_FOG ? 0.35f : 0.0f);
    fog   = (s == WEATHER_FOG) ? 1.0f : 0.0f;
    wet   = (s == WEATHER_RAIN) ? 1.0f : 0.0f;
}

const char *weatherName(int state) {
    switch (state) {
        case WEATHER_CLOUDY: return "Cloudy";
        case WEATHER_RAIN:   return "Monsoon rain";
        case WEATHER_FOG:    return "Foggy";
        default:             return "Clear sky";
    }
}

void World::jumpToHour(float hour) {
    clock.hour = wrapHour(hour);
    updateFarmer(*this, 0.0f, true);
    computeEnvironment(*this);
}

const char *cropName(int stage) {
    switch (stage) {
        case CROP_SEEDLING: return "Seedlings";
        case CROP_GROWING:  return "Green, growing rice";
        default:            return "Ripe rice, ready to harvest";
    }
}

} // namespace dk
