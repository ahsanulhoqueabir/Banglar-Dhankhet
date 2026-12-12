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

    weather.rain = approach(weather.rain, weather.raining ? 1.0f : 0.0f, 1.2f, dt);
    crop.growth  = approach(crop.growth, static_cast<float>(crop.stage), 1.5f, dt);
    updateFarmer(*this, dt, snap);
    computeEnvironment(*this);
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
