// All simulation state: clock, weather, crop, farmer and the lighting values
// derived from them each frame.
#pragma once

#include "world/WorldConstants.h"

namespace dk {

struct Clock {
    float hour     = 6.0f;          // 0..24
    int   speedIdx = SPEED_DEFAULT;
    bool  paused   = false;
    bool  animate  = true;          // 'F' freezes all motion
    float animTime = 0.0f;          // advances only while animate is on
    float realTime = 0.0f;          // always advances
    float speed() const { return SPEED_STEPS[speedIdx]; }
};

struct Weather {
    bool  raining = false;
    float rain    = 0.0f;           // 0..1, eased towards raining
};

enum CropStage { CROP_SEEDLING = 0, CROP_GROWING = 1, CROP_HARVEST = 2 };
struct Crop {
    int   stage  = CROP_GROWING;
    float growth = 1.0f;            // eased towards stage (0..2)
};

enum FarmerActivity { ACT_REST, ACT_TO_FIELD, ACT_WORKING, ACT_FINISHING, ACT_TO_HOME };
struct Farmer {
    float x = FARMER_HOME_X, z = FARMER_HOME_Z, y = 0.0f;
    float heading = FARMER_REST_HEAD;   // degrees, 0 = facing +z
    float walk    = 0.0f;               // 0..1 walking intensity
    float stride  = 0.0f;               // gait phase (radians)
    float sit     = 0.0f;               // 0 standing .. 1 sitting
    float bend    = 0.0f;               // forward lean while planting (deg)
    FarmerActivity activity = ACT_REST;
};

// Per-frame values derived from the clock and weather (see computeEnvironment).
struct Environment {
    float zenith[3]  = {0, 0, 0};
    float horizon[3] = {0, 0, 0};       // sky gradient
    float light[3]   = {1, 1, 1};       // sunlight colour
    float strength   = 1.0f;            // sunlight strength 0..1
    float night      = 0.0f;            // 0 day .. 1 night
    float sunDir[3]  = {0, 1, 0};       // unit vectors towards sun / moon
    float moonDir[3] = {0, 1, 0};
    float lightDir[3] = {0, 1, 0};      // direction of the main light
    float shadowAlpha = 0.0f;
};

// Camera position and basis for this frame (billboards, rain, sky).
struct CameraView {
    float eye[3]    = {0, 0, 0};
    float right[3]  = {1, 0, 0};
    float up[3]     = {0, 1, 0};
    float target[3] = {0, 0, 0};
};

struct World {
    Clock       clock;
    Weather     weather;
    Crop        crop;
    Farmer      farmer;
    Environment env;

    // Advance time, weather, crop and the farmer by dt seconds.
    // snap = true places the farmer instantly (after a time jump).
    void update(float dt, bool snap);
    // Jump the clock and place the farmer at once.
    void jumpToHour(float hour);
};

const char *cropName(int stage);

} // namespace dk
