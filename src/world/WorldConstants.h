// Layout of the scene in metres (x to the east, z towards the viewer).
#pragma once

namespace dk {

// --- Day cycle -------------------------------------------------------------
constexpr float CYCLE_SECONDS = 150.0f;   // 24 h of scene time = 2.5 min at 1x
constexpr float SPEED_STEPS[] = {0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f};
constexpr int   SPEED_COUNT   = sizeof(SPEED_STEPS) / sizeof(SPEED_STEPS[0]);
constexpr int   SPEED_DEFAULT = 2;        // index of 1.0x
constexpr float SCRUB_HOURS   = 0.5f;     // ',' and '.' step size

// --- Fields ----------------------------------------------------------------
constexpr float GROUND_SIZE  = 90.0f;
constexpr float PLOT_W       = 10.0f;
constexpr float PLOT_D       = 8.0f;
constexpr float PLOT_X[2]    = {-6.0f, 6.0f};
constexpr float PLOT_Z[2]    = {5.5f, -4.5f};   // front row, back row
constexpr float PLOT_TOP     = 0.10f;
constexpr float RIDGE_TOP    = 0.24f;
constexpr float WALKWAY_Z    = 0.5f;            // main ridge between rows
constexpr float WALKWAY_TOP  = 0.18f;
constexpr float FIELD_EDGE_X = 11.85f;
constexpr float CANAL_X      = -13.6f;
constexpr float POND_X       = 20.0f;
constexpr float POND_Z       = 4.0f;

// --- Homestead -------------------------------------------------------------
constexpr float HOUSE_X   = 16.0f;
constexpr float HOUSE_Z   = -6.0f;
constexpr float HOUSE_ROT = -12.0f;             // degrees around Y
constexpr float PLINTH_H  = 0.25f;              // raised earth base of the hut

constexpr float FARMER_HOME_X    = 14.0f;       // stool by the lantern
constexpr float FARMER_HOME_Z    = -3.4f;
constexpr float FARMER_REST_HEAD = -40.0f;      // faces the fields at rest

// --- Colours used in many places ---------------------------------------------
constexpr float COL_EARTH[3] = {0.55f, 0.42f, 0.25f};
constexpr float COL_WOOD[3]  = {0.50f, 0.34f, 0.17f};

} // namespace dk
