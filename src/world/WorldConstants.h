// Fixed values for the simulation. Positions are in metres: x to the east,
// z to the south (towards the default camera), y up.
#pragma once

namespace dk {

// --- Day cycle -------------------------------------------------------------
constexpr float CYCLE_SECONDS = 150.0f;   // 24 h of scene time = 2.5 min at 1x
constexpr float SPEED_STEPS[] = {0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f};
constexpr int   SPEED_COUNT   = sizeof(SPEED_STEPS) / sizeof(SPEED_STEPS[0]);
constexpr int   SPEED_DEFAULT = 2;        // index of 1.0x
constexpr float SCRUB_HOURS   = 0.5f;     // ',' and '.' step size

// --- Homestead (the farmer's hut on its raised earth mound) -----------------
constexpr float HOUSE_X   = 78.0f;
constexpr float HOUSE_Z   = 2.0f;
constexpr float HOUSE_ROT = -90.0f;             // door faces west, towards the fields
constexpr float HOUSE_Y   = 0.7f;               // top of the homestead mound
constexpr float PLINTH_H  = 0.25f;              // raised earth base of the hut

constexpr float FARMER_REST_HEAD = -90.0f;      // faces the fields at rest

// --- Colours used in many places ---------------------------------------------
constexpr float COL_EARTH[3] = {0.55f, 0.42f, 0.25f};
constexpr float COL_WOOD[3]  = {0.50f, 0.34f, 0.17f};

} // namespace dk
