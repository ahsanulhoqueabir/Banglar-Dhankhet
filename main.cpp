// ============================================================================
//  Banglar Dhankhet  -  A Day in the Rice Fields of Bangladesh
//  Computer Graphics course project (3D, OpenGL fixed pipeline + GLUT)
//
//  One complete source file. No textures, no external assets, no extra
//  libraries: everything is drawn from code with OpenGL + GLUT primitives.
//
//  Modelling rule
//  --------------
//  The scene is built from RECTANGLES (boxes made from a scaled unit cube)
//  and TRIANGLES (pyramids, triangular prisms, palm fronds, bird wings and
//  triangle-fan discs). Points and lines are used only for particle-style
//  effects: stars, fireflies and rain drops.
//
//  Features
//  --------
//  * Full 24-hour day/night cycle with smooth sky, sun, moon and stars
//  * Sky gradient, distance fog, soft blob shadows that follow the sun
//  * Animated farmer with a daily routine (walk to field, work, walk home,
//    sit by the lantern at night)
//  * Interactive: monsoon rain, three crop stages (seedling/growing/harvest),
//    follow-the-farmer camera, time scrubbing, speed control, presets,
//    help overlay, on-screen notifications, screenshots, fullscreen
//
//  Build (Linux):   g++ -O2 main.cpp -o dhankhet -lglut -lGLU -lGL
//  Build (Windows): g++ -O2 main.cpp -o dhankhet.exe -lfreeglut -lglu32 -lopengl32
//  See README.md for full instructions and the list of controls.
// ============================================================================

#include <GL/glut.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// ============================================================================
// 1. CONSTANTS
// ============================================================================
static const char *APP_TITLE =
    "Banglar Dhankhet - A Day in the Rice Fields of Bangladesh";
static const int   WINDOW_W = 1280;
static const int   WINDOW_H = 720;

static const float PI_F    = 3.14159265358979f;
static const float DEG2RAD = PI_F / 180.0f;
static const float RAD2DEG = 180.0f / PI_F;

// --- Day cycle -------------------------------------------------------------
static const float CYCLE_SECONDS   = 150.0f;   // 24 h of scene time = 2.5 min
static const float SPEED_STEPS[]   = {0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f};
static const int   SPEED_COUNT     = sizeof(SPEED_STEPS) / sizeof(SPEED_STEPS[0]);
static const int   SPEED_DEFAULT   = 2;        // index of 1.0x
static const float SCRUB_HOURS     = 0.5f;     // ',' and '.' step size

// --- Camera ----------------------------------------------------------------
static const float CAM_MIN_DIST   = 8.0f;
static const float CAM_MAX_DIST   = 60.0f;
static const float CAM_MIN_PITCH  = 0.06f;     // never below the ground
static const float CAM_MAX_PITCH  = 1.25f;
static const float CAM_MOVE_STEP  = 1.2f;
static const float CAM_ZOOM_STEP  = 2.0f;
static const float CAM_ORBIT_STEP = 0.06f;
static const float CAM_FOV        = 60.0f;
static const float CAM_NEAR       = 0.3f;
static const float CAM_FAR        = 220.0f;
static const float SKY_RADIUS     = 140.0f;    // sky dome drawn around the eye

// --- World layout ----------------------------------------------------------
static const float GROUND_SIZE  = 90.0f;
static const float PLOT_W       = 10.0f;
static const float PLOT_D       = 8.0f;
static const float PLOT_X[2]    = {-6.0f, 6.0f};
static const float PLOT_Z[2]    = {5.5f, -4.5f};   // front row, back row
static const float PLOT_TOP     = 0.10f;
static const float RIDGE_TOP    = 0.24f;
static const float WALKWAY_Z    = 0.5f;            // main ridge between rows
static const float WALKWAY_TOP  = 0.18f;
static const float FIELD_EDGE_X = 11.85f;
static const float CANAL_X      = -13.6f;
static const float POND_X = 20.0f, POND_Z = 4.0f;

static const float HOUSE_X   = 16.0f;
static const float HOUSE_Z   = -6.0f;
static const float HOUSE_ROT = -12.0f;             // degrees around Y
static const float PLINTH_H  = 0.25f;              // raised mud base of the hut

static const float FARMER_HOME_X    = 14.0f;       // stool by the lantern
static const float FARMER_HOME_Z    = -3.4f;
static const float FARMER_REST_HEAD = -40.0f;      // faces the fields at rest

// --- Colours used in many places -------------------------------------------
static const float COL_EARTH[3] = {0.55f, 0.42f, 0.25f};
static const float COL_WOOD[3]  = {0.50f, 0.34f, 0.17f};

// ============================================================================
// 2. SMALL MATH HELPERS
// ============================================================================
static float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static float smooth01(float t) {                    // smoothstep 0..1
    t = clampf(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
// Frame-rate independent exponential approach towards a target.
static float approach(float cur, float target, float rate, float dt) {
    return cur + (target - cur) * (1.0f - std::exp(-rate * dt));
}
// Deterministic pseudo-random number in [0,1) from an integer index, so every
// plant, star and raindrop is identical on every run.
static float hash01(int i) {
    float v = std::sin(i * 12.9898f) * 43758.5453f;
    return v - std::floor(v);
}
static void lerp3(const float a[3], const float b[3], float t, float out[3]) {
    for (int i = 0; i < 3; ++i) out[i] = lerpf(a[i], b[i], t);
}
static void normalize3(float v[3]) {
    float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (len > 1e-6f) { v[0] /= len; v[1] /= len; v[2] /= len; }
}

// ============================================================================
// 3. APPLICATION STATE
// ============================================================================
struct Camera {
    float yaw = 0.0f, pitch = 0.32f, dist = 28.0f;   // orbit
    float tx = 0.0f, ty = 1.0f, tz = -2.0f;          // look-at target
    bool  follow = false;                            // follow the farmer
    int   lastX = 0, lastY = 0;
    bool  orbiting = false, panning = false;
};

struct Clock {
    float hour      = 6.0f;            // 0..24
    int   speedIdx  = SPEED_DEFAULT;
    bool  paused    = false;
    bool  animate   = true;            // 'F' freezes all motion
    float animTime  = 0.0f;            // advances only while animate is on
    float realTime  = 0.0f;            // always advances
    float speed() const { return SPEED_STEPS[speedIdx]; }
};

struct Weather {
    bool  raining = false;
    float rain    = 0.0f;              // 0..1, eased towards raining
};

enum CropStage { CROP_SEEDLING = 0, CROP_GROWING = 1, CROP_HARVEST = 2 };
struct Crop {
    int   stage  = CROP_GROWING;
    float growth = 1.0f;               // eased towards stage (0..2)
};

enum FarmerActivity { ACT_REST, ACT_TO_FIELD, ACT_WORKING, ACT_FINISHING,
                      ACT_TO_HOME };
struct Farmer {
    float x = FARMER_HOME_X, z = FARMER_HOME_Z, y = 0.0f;
    float heading = FARMER_REST_HEAD;  // degrees, 0 = facing +z
    float walk    = 0.0f;              // 0..1 walking intensity
    float stride  = 0.0f;              // gait phase (radians)
    float sit     = 0.0f;              // 0 standing .. 1 sitting
    float bend    = 0.0f;              // forward lean while planting (deg)
    FarmerActivity activity = ACT_REST;
};

struct Ui {
    bool  showHelp   = true;
    bool  fullscreen = false;
    char  toast[320] = "";
    float toastTimer = 0.0f;
    bool  shotPending   = false;
    bool  exitAfterShot = false;
    char  shotPath[256] = "";
};

// Per-frame values derived from the clock and weather (filled by computeEnv).
struct Environment {
    float zenith[3], horizon[3];       // sky gradient
    float light[3];                    // sunlight colour
    float strength;                    // sunlight strength 0..1
    float night;                       // 0 day .. 1 night
    float sunDir[3], moonDir[3];       // unit vectors towards sun / moon
    float lightDir[3];                 // direction of the main light
    float shadowAlpha;
};

// Camera basis for this frame (used for billboards in the sky).
struct View { float eye[3], right[3], up[3]; };

static Camera      g_cam;
static Clock       g_clock;
static Weather     g_weather;
static Crop        g_crop;
static Farmer      g_farmer;
static Ui          g_ui;
static Environment g_env;
static View        g_view;

static void showToast(const char *msg) {
    std::snprintf(g_ui.toast, sizeof(g_ui.toast), "%s", msg);
    g_ui.toastTimer = 2.2f;
}

// ============================================================================
// 4. PRIMITIVES  (rectangles and triangles, all with correct normals)
// ============================================================================
static void setColor(float r, float g, float b) { glColor3f(r, g, b); }
static void setColor4(float r, float g, float b, float a) { glColor4f(r, g, b, a); }

// Emission makes an object glow regardless of lighting (lamp, lit windows).
static void setEmission(float r, float g, float b) {
    float e[4] = {r, g, b, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, e);
}
static void clearEmission() { setEmission(0.0f, 0.0f, 0.0f); }

// One triangle with a face normal computed from its winding (CCW = front).
static void emitTri(float ax, float ay, float az, float bx, float by, float bz,
                    float cx, float cy, float cz) {
    float ux = bx - ax, uy = by - ay, uz = bz - az;
    float vx = cx - ax, vy = cy - ay, vz = cz - az;
    glNormal3f(uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx);
    glVertex3f(ax, ay, az); glVertex3f(bx, by, bz); glVertex3f(cx, cy, cz);
}

// The project's RECTANGLE primitive: a box centred at (cx, cy, cz).
static void drawBox(float cx, float cy, float cz, float w, float h, float d,
                    float r, float g, float b) {
    glPushMatrix();
    glTranslatef(cx, cy, cz);
    glScalef(w, h, d);
    setColor(r, g, b);
    glutSolidCube(1.0f);
    glPopMatrix();
}
static void drawBoxC(float cx, float cy, float cz, float w, float h, float d,
                     const float c[3]) {
    drawBox(cx, cy, cz, w, h, d, c[0], c[1], c[2]);
}

// Four-sided pyramid: base at cy, apex at cy + h. (Foliage, hats, hills.)
static void drawPyramid(float cx, float cy, float cz, float w, float h, float d,
                        float r, float g, float b) {
    const float hw = w * 0.5f, hd = d * 0.5f, ay = cy + h;
    setColor(r, g, b);
    glBegin(GL_TRIANGLES);
    emitTri(cx - hw, cy, cz + hd, cx + hw, cy, cz + hd, cx, ay, cz);   // front
    emitTri(cx + hw, cy, cz - hd, cx - hw, cy, cz - hd, cx, ay, cz);   // back
    emitTri(cx - hw, cy, cz - hd, cx - hw, cy, cz + hd, cx, ay, cz);   // left
    emitTri(cx + hw, cy, cz + hd, cx + hw, cy, cz - hd, cx, ay, cz);   // right
    glEnd();
}

// Triangular prism along z (the classic hut roof).
static void drawTriPrism(float cx, float cy, float cz, float w, float h,
                         float depth, float r, float g, float b) {
    const float hw = w * 0.5f, hd = depth * 0.5f, ty = cy + h;
    setColor(r, g, b);
    glBegin(GL_TRIANGLES);
    emitTri(cx - hw, cy, cz + hd, cx + hw, cy, cz + hd, cx, ty, cz + hd);
    emitTri(cx + hw, cy, cz - hd, cx - hw, cy, cz - hd, cx, ty, cz - hd);
    emitTri(cx - hw, cy, cz - hd, cx - hw, cy, cz + hd, cx, ty, cz + hd);
    emitTri(cx - hw, cy, cz - hd, cx, ty, cz + hd, cx, ty, cz - hd);
    emitTri(cx + hw, cy, cz + hd, cx + hw, cy, cz - hd, cx, ty, cz - hd);
    emitTri(cx + hw, cy, cz + hd, cx, ty, cz - hd, cx, ty, cz + hd);
    glEnd();
}

// A disc that always faces the camera (sun, moon, lamp glow). Unlit.
static void drawBillboardDisc(const float c[3], float radius,
                              float r, float g, float b, float a) {
    setColor4(r, g, b, a);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(c[0], c[1], c[2]);
    const int SEG = 32;
    for (int i = 0; i <= SEG; ++i) {
        float t = i * 2.0f * PI_F / SEG;
        float cs = std::cos(t) * radius, sn = std::sin(t) * radius;
        glVertex3f(c[0] + g_view.right[0] * cs + g_view.up[0] * sn,
                   c[1] + g_view.right[1] * cs + g_view.up[1] * sn,
                   c[2] + g_view.right[2] * cs + g_view.up[2] * sn);
    }
    glEnd();
}

// Local frame helper: move, rotate around Y, scale uniformly.
static void beginPlace(float x, float y, float z, float rotY, float s) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(rotY, 0.0f, 1.0f, 0.0f);
    glScalef(s, s, s);
}
static void endPlace() { glPopMatrix(); }

// Convert a point in the hut's local frame to world coordinates.
static void houseToWorld(float lx, float lz, float &wx, float &wz) {
    float a = HOUSE_ROT * DEG2RAD;
    wx = HOUSE_X + lx * std::cos(a) + lz * std::sin(a);
    wz = HOUSE_Z - lx * std::sin(a) + lz * std::cos(a);
}

// ============================================================================
// 5. 24-HOUR CYCLE
// ============================================================================
struct SkyKey { float hour; float sky[3]; float light[3]; float strength; };
static const SkyKey SKY_KEYS[] = {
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
static const int SKY_KEY_COUNT = sizeof(SKY_KEYS) / sizeof(SKY_KEYS[0]);

static void sampleSky(float hour, float sky[3], float light[3], float &strength) {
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

static const char *phaseName(float hour) {
    if (hour < 5.0f)  return "Night";
    if (hour < 7.0f)  return "Dawn";
    if (hour < 11.0f) return "Morning";
    if (hour < 14.0f) return "Noon";
    if (hour < 17.0f) return "Afternoon";
    if (hour < 19.0f) return "Dusk";
    return "Night";
}

// Direction to a body that rises in the east (+x) at 06:00 (hour offset
// applied), peaks at noon and sets in the west (-x) at 18:00.
// 'height' sets how high the arc climbs (the moon uses a lower arc so it
// stays in view from the default camera).
static void celestialDir(float hour, float height, float out[3]) {
    float ang = (hour - 6.0f) / 12.0f * PI_F;
    out[0] = std::cos(ang) * 38.0f;
    out[1] = std::sin(ang) * height + 1.0f;
    out[2] = -50.0f;
    normalize3(out);
}

static float nightFactor(float hour) {
    if (hour >= 19.5f || hour < 5.0f) return 1.0f;
    if (hour >= 18.0f) return (hour - 18.0f) / 1.5f;
    if (hour < 6.5f)   return 1.0f - (hour - 5.0f) / 1.5f;
    return 0.0f;
}

static void formatTime(float hour, char *buf, int size) {
    int total = static_cast<int>(hour * 60.0f) % (24 * 60);
    int h = total / 60, m = total % 60;
    int h12 = h % 12; if (h12 == 0) h12 = 12;
    std::snprintf(buf, size, "%02d:%02d %s", h12, m, h < 12 ? "AM" : "PM");
}

static float wrapHour(float h) {
    while (h >= 24.0f) h -= 24.0f;
    while (h < 0.0f)   h += 24.0f;
    return h;
}

// Fill g_env from the clock and weather. Called once per frame.
static void computeEnv() {
    Environment &e = g_env;
    float sky[3];
    sampleSky(g_clock.hour, sky, e.light, e.strength);
    e.night = nightFactor(g_clock.hour);
    float rain = g_weather.rain;

    // Overcast: pull the sky towards grey and dim the sun when it rains.
    float grey = 0.46f * (1.0f - 0.8f * e.night);
    const float overcast[3] = {grey, grey * 1.04f, grey * 1.12f};
    lerp3(sky, overcast, 0.65f * rain, e.zenith);
    e.strength *= 1.0f - 0.55f * rain;

    // Horizon is lighter and warmer than the zenith (sky gradient + fog).
    const float haze[3] = {0.95f, 0.88f, 0.80f};
    float hazeAmt = 0.35f * (1.0f - e.night) + 0.10f;
    lerp3(e.zenith, haze, hazeAmt * (1.0f - 0.5f * rain), e.horizon);
    for (int i = 0; i < 3; ++i) e.horizon[i] = std::min(e.horizon[i], 1.0f);

    celestialDir(g_clock.hour, 30.0f, e.sunDir);
    celestialDir(wrapHour(g_clock.hour - 12.0f), 11.0f, e.moonDir);

    // Main light: the sun by day, the moon by night (blended at dusk/dawn).
    float sunUp[3] = {e.sunDir[0], std::max(e.sunDir[1], 0.15f), e.sunDir[2]};
    float moonUp[3] = {e.moonDir[0], std::max(e.moonDir[1], 0.15f), e.moonDir[2]};
    lerp3(sunUp, moonUp, e.night, e.lightDir);
    normalize3(e.lightDir);

    e.shadowAlpha = 0.38f * (1.0f - e.night) * (1.0f - 0.75f * rain);
}

// ============================================================================
// 6. SCENE: GROUND, FIELDS, WATER
// ============================================================================
// Height of the walkable surface (the farmer stands on this).
static float groundHeightAt(float x, float z) {
    if (std::fabs(x) <= FIELD_EDGE_X && std::fabs(z - WALKWAY_Z) <= 1.0f)
        return WALKWAY_TOP;
    if (std::fabs(x) <= 0.45f && z > -8.5f && z < 10.5f) return RIDGE_TOP;
    if (std::fabs(x) <= FIELD_EDGE_X && z > -8.5f && z < 9.5f) return PLOT_TOP;
    return 0.0f;
}

static void drawGround() {
    drawBox(0.0f, -0.15f, 0.0f, GROUND_SIZE, 0.3f, GROUND_SIZE,
            0.32f, 0.48f, 0.20f);
    // Stepping-stone dirt path from the main ridge to the hut door.
    const float x0 = 12.5f, z0 = 0.3f, x1 = 14.4f, z1 = -2.8f;
    for (int i = 0; i < 5; ++i) {
        float t = i / 4.0f;
        drawBox(lerpf(x0, x1, t), 0.02f, lerpf(z0, z1, t), 1.3f, 0.04f, 1.1f,
                0.62f, 0.48f, 0.28f);
    }
}

// Blend a plot colour by crop stage: watery at seedling, golden at harvest.
static void cropTint(const float base[3], float growth, float out[3]) {
    static const float WATERY[3] = {0.20f, 0.42f, 0.36f};
    static const float GOLDEN[3] = {0.66f, 0.56f, 0.22f};
    if (growth < 1.0f) lerp3(WATERY, base, 0.4f + 0.6f * growth, out);
    else               lerp3(base, GOLDEN, 0.65f * (growth - 1.0f), out);
}

static void drawField() {
    static const float PLOT_COL[4][3] = {
        {0.14f, 0.52f, 0.10f},   // front-left: deep green
        {0.10f, 0.44f, 0.08f},   // back-left: darkest
        {0.20f, 0.62f, 0.12f},   // front-right: bright young
        {0.38f, 0.58f, 0.14f},   // back-right: golden-green
    };
    int k = 0;
    for (int px = 0; px < 2; ++px) {
        for (int pz = 0; pz < 2; ++pz, ++k) {
            float x = PLOT_X[px], z = PLOT_Z[pz], c[3];
            cropTint(PLOT_COL[k], g_crop.growth, c);
            drawBox(x, PLOT_TOP * 0.5f, z, PLOT_W, PLOT_TOP, PLOT_D, c[0], c[1], c[2]);
            // Paddy-water glints between the rows (gently shimmering).
            float shimmer = 0.92f + 0.08f * std::sin(g_clock.animTime * 1.8f + x + z);
            for (int s = 0; s < 3; ++s)
                drawBox(x - 3.0f + s * 3.0f, 0.115f, z + 0.6f * s - 0.6f,
                        1.6f, 0.02f, 0.5f,
                        0.15f * shimmer, 0.38f * shimmer, 0.55f * shimmer);
        }
    }
    // Earthen ridges (al) around and between the plots.
    const float ry = RIDGE_TOP * 0.5f;
    drawBoxC(0.0f, ry, 1.0f, 0.9f, RIDGE_TOP, 19.0f, COL_EARTH);
    drawBoxC(0.0f, ry, -9.0f, 23.7f, RIDGE_TOP, 0.9f, COL_EARTH);
    drawBoxC(0.0f, ry, 10.0f, 23.7f, RIDGE_TOP, 0.9f, COL_EARTH);
    drawBoxC(-11.4f, ry, 1.0f, 0.9f, RIDGE_TOP, 19.0f, COL_EARTH);
    drawBoxC(11.4f, ry, 1.0f, 0.9f, RIDGE_TOP, 19.0f, COL_EARTH);
    // Main walkway between the front and back plots (farmer's route).
    drawBox(0.0f, WALKWAY_TOP * 0.5f, WALKWAY_Z, FIELD_EDGE_X * 2.0f,
            WALKWAY_TOP, 2.0f, 0.60f, 0.47f, 0.29f);
}

// Rice plant appearance for the current growth value.
struct PlantLook {
    float heightMul, stem[3], leaf[3], grain, droop;
};
static PlantLook plantLook(float g) {
    static const float STEM[3][3] = {
        {0.32f, 0.78f, 0.22f}, {0.20f, 0.62f, 0.16f}, {0.78f, 0.66f, 0.24f}};
    PlantLook p;
    int   i = (g < 1.0f) ? 0 : 1;
    float t = clampf(g - i, 0.0f, 1.0f);
    p.heightMul = (g < 1.0f) ? lerpf(0.45f, 1.0f, t) : lerpf(1.0f, 1.12f, t);
    lerp3(STEM[i], STEM[i + 1], t, p.stem);
    for (int c = 0; c < 3; ++c)
        p.leaf[c] = std::min(p.stem[c] * (c == 2 ? 1.0f : 1.2f), 1.0f);
    p.grain = (g < 1.0f) ? std::max(0.0f, g * 1.4f - 0.4f) : 1.0f + 0.5f * t;
    p.droop = (g < 1.0f) ? 0.0f : t;
    return p;
}

// One rice plant: stem (rectangle), four leaves (triangles), grain head.
static void drawRicePlant(float x, float z, float h, int index, float shade,
                          const PlantLook &look) {
    float wind = 1.0f + 1.5f * g_weather.rain;
    float sway = std::sin(g_clock.animTime * 1.4f * wind + index * 0.7f)
                 * (3.0f + 5.0f * g_weather.rain);
    glPushMatrix();
    glTranslatef(x, PLOT_TOP, z);
    glRotatef(sway, 0.0f, 0.0f, 1.0f);
    drawBox(0.0f, h * 0.5f, 0.0f, 0.07f, h, 0.07f,
            look.stem[0] * shade, look.stem[1] * shade, look.stem[2] * shade);

    float lw = 0.34f * clampf(h / 1.3f, 0.55f, 1.0f);
    setColor(look.leaf[0] * shade, look.leaf[1] * shade, look.leaf[2] * shade);
    glBegin(GL_TRIANGLES);
    emitTri(0.0f, h * 0.55f, 0.0f, -lw, h * 0.95f, 0.06f, 0.05f, h, 0.0f);
    emitTri(0.0f, h * 0.55f, 0.0f, lw, h * 0.95f, -0.06f, -0.05f, h, 0.0f);
    emitTri(0.0f, h * 0.55f, 0.0f, 0.06f, h * 0.90f, lw, 0.0f, h * 0.98f, 0.05f);
    emitTri(0.0f, h * 0.55f, 0.0f, -0.06f, h * 0.90f, -lw, 0.0f, h * 0.98f, -0.05f);
    glEnd();

    if (look.grain > 0.02f) {      // grain head, drooping when ripe
        glTranslatef(0.0f, h, 0.0f);
        glRotatef(look.droop * 55.0f, 0.0f, 0.0f, 1.0f);
        float s = look.grain;
        drawBox(0.0f, 0.08f * s, 0.0f, 0.10f * s, 0.18f * s, 0.10f * s,
                0.88f, 0.72f, 0.25f);
    }
    glPopMatrix();
}

static void drawRicePlants() {
    const PlantLook look = plantLook(g_crop.growth);
    const int COLS = 10, ROWS = 7;
    int index = 0;
    for (int px = 0; px < 2; ++px)
        for (int pz = 0; pz < 2; ++pz)
            for (int ix = 0; ix < COLS; ++ix)
                for (int iz = 0; iz < ROWS; ++iz, ++index) {
                    float x = PLOT_X[px] - 4.05f + ix * 0.9f;
                    float z = PLOT_Z[pz] - 3.0f + iz * 1.0f;
                    float h = (1.1f + hash01(index) * 0.6f) * look.heightMul;
                    float shade = 0.85f + hash01(index + 500) * 0.3f;
                    drawRicePlant(x, z, h, index, shade, look);
                }
}

static void drawCanal() {
    float shimmer = 0.92f + 0.08f * std::sin(g_clock.animTime * 2.0f);
    drawBox(CANAL_X, 0.06f, 0.0f, 1.6f, 0.12f, 26.0f,
            0.15f * shimmer, 0.45f * shimmer, 0.75f * shimmer);
    drawBoxC(CANAL_X - 1.2f, 0.12f, 0.0f, 0.8f, 0.24f, 26.0f, COL_EARTH);
    drawBoxC(CANAL_X + 1.2f, 0.12f, 0.0f, 0.8f, 0.24f, 26.0f, COL_EARTH);
    // Bamboo bridge in line with the main walkway.
    drawBox(CANAL_X, 0.32f, WALKWAY_Z, 3.4f, 0.12f, 1.6f, 0.62f, 0.50f, 0.26f);
    drawBox(CANAL_X, 0.62f, WALKWAY_Z - 0.72f, 3.4f, 0.08f, 0.08f, 0.45f, 0.38f, 0.16f);
    drawBox(CANAL_X, 0.62f, WALKWAY_Z + 0.72f, 3.4f, 0.08f, 0.08f, 0.45f, 0.38f, 0.16f);
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2)
            drawBox(CANAL_X + i * 1.6f, 0.45f, WALKWAY_Z + j * 0.72f,
                    0.1f, 0.5f, 0.1f, 0.45f, 0.38f, 0.16f);
}

// Village pond (pukur) beside the hut.
static void drawPond() {
    float shimmer = 0.9f + 0.1f * std::sin(g_clock.animTime * 1.3f + 2.0f);
    drawBox(POND_X, 0.03f, POND_Z, 5.8f, 0.06f, 4.3f, 0.48f, 0.40f, 0.24f);
    drawBox(POND_X, 0.05f, POND_Z, 5.0f, 0.06f, 3.5f,
            0.12f * shimmer, 0.38f * shimmer, 0.58f * shimmer);
    // Ghat steps leading into the water.
    for (int i = 0; i < 3; ++i)
        drawBox(POND_X - 2.6f + i * 0.35f, 0.10f - i * 0.03f, POND_Z,
                0.4f, 0.12f, 1.4f, 0.70f, 0.66f, 0.60f);
}

// ============================================================================
// 7. SCENE: VILLAGE OBJECTS
// ============================================================================
static void drawLeafyTree(float x, float z, float s, float r, float g, float b) {
    beginPlace(x, 0.0f, z, 0.0f, s);
    drawBox(0.0f, 0.9f, 0.0f, 0.35f, 1.8f, 0.35f, 0.45f, 0.30f, 0.15f);
    drawPyramid(0.0f, 1.6f, 0.0f, 2.4f, 2.2f, 2.4f, r, g, b);
    drawPyramid(0.0f, 2.9f, 0.0f, 1.7f, 1.7f, 1.7f, r * 1.1f, g * 1.05f, b);
    endPlace();
}

// Palm tree (taal / narkel gach): stacked trunk boxes + triangle fronds.
static void drawPalm(float x, float z, float height, float lean, int seed) {
    const int SEGS = 6;
    float segH = height / SEGS;
    float topX = 0.0f, topY = 0.0f;
    beginPlace(x, 0.0f, z, hash01(seed) * 360.0f, 1.0f);
    for (int i = 0; i < SEGS; ++i) {
        float t = (i + 0.5f) / SEGS;
        float ox = lean * t * t;
        float shade = (i % 2) ? 0.92f : 1.0f;
        drawBox(ox, segH * (i + 0.5f), 0.0f, 0.30f - i * 0.02f, segH * 1.02f,
                0.30f - i * 0.02f, 0.52f * shade, 0.40f * shade, 0.26f * shade);
        topX = lean; topY = height;
    }
    float wind = std::sin(g_clock.animTime * (1.1f + g_weather.rain) + seed)
                 * (3.0f + 6.0f * g_weather.rain);
    glTranslatef(topX, topY, 0.0f);
    glRotatef(wind, 0.0f, 0.0f, 1.0f);
    const int FRONDS = 8;
    for (int f = 0; f < FRONDS; ++f) {
        float a = (f + 0.3f * hash01(seed + f)) * 2.0f * PI_F / FRONDS;
        float dx = std::cos(a), dz = std::sin(a);
        float sx = -dz * 0.32f, sz = dx * 0.32f;          // side vector
        float mx = dx * 1.3f, my = 0.35f, mz = dz * 1.3f; // middle of frond
        float tx = dx * 2.5f, ty = -0.7f, tz = dz * 2.5f; // tip (drooping)
        float g = 0.45f + 0.12f * hash01(seed * 7 + f);
        setColor(0.16f, g, 0.14f);
        glBegin(GL_TRIANGLES);
        emitTri(0.0f, 0.0f, 0.0f, mx - sx, my, mz - sz, mx + sx, my, mz + sz);
        emitTri(mx + sx, my, mz + sz, mx - sx, my, mz - sz, tx, ty, tz);
        glEnd();
    }
    drawBox(0.0f, -0.1f, 0.0f, 0.4f, 0.3f, 0.4f, 0.35f, 0.28f, 0.15f);  // crown
    endPlace();
}

struct TreeSpot { float x, z, s; };
static const TreeSpot LEAFY_TREES[] = {
    {18.8f, -2.0f, 1.2f}, {17.0f, -10.0f, 1.0f}, {-16.0f, -11.0f, 0.9f},
    {13.0f, 12.0f, 1.0f}, {-9.0f, 13.5f, 0.8f},  {22.5f, 9.0f, 1.1f},
};
static const TreeSpot PALMS[] = {
    {-15.8f, 6.5f, 6.5f}, {-16.2f, -4.0f, 7.5f}, {23.0f, 1.5f, 6.8f},
};
static const int LEAFY_COUNT = sizeof(LEAFY_TREES) / sizeof(LEAFY_TREES[0]);
static const int PALM_COUNT  = sizeof(PALMS) / sizeof(PALMS[0]);

static void drawTrees() {
    for (int i = 0; i < LEAFY_COUNT; ++i) {
        const TreeSpot &t = LEAFY_TREES[i];
        float v = hash01(i + 900) * 0.08f;
        drawLeafyTree(t.x, t.z, t.s, 0.15f + v, 0.50f + v, 0.15f);
    }
    for (int i = 0; i < PALM_COUNT; ++i)
        drawPalm(PALMS[i].x, PALMS[i].z, PALMS[i].s, 0.7f, i + 17);
}

// The hut (kureghar): mud plinth, clay walls, bamboo posts, triangle roof,
// door, windows that glow at night and a hurricane lantern by the door.
static void drawHouse() {
    const float night = g_env.night;
    const float y0 = PLINTH_H;
    beginPlace(HOUSE_X, 0.0f, HOUSE_Z, HOUSE_ROT, 1.0f);
    drawBox(0.0f, y0 * 0.5f, 0.0f, 5.0f, y0, 4.0f, 0.60f, 0.46f, 0.30f);
    drawBox(0.0f, y0 + 1.1f, 0.0f, 4.4f, 2.2f, 3.4f, 0.78f, 0.60f, 0.42f);
    for (int i = -1; i <= 1; i += 2)                    // bamboo corner posts
        for (int j = -1; j <= 1; j += 2)
            drawBox(i * 2.2f, y0 + 1.1f, j * 1.7f, 0.16f, 2.2f, 0.16f,
                    0.50f, 0.40f, 0.22f);
    drawTriPrism(0.0f, y0 + 2.2f, 0.0f, 5.4f, 1.8f, 4.2f, 0.65f, 0.30f, 0.15f);
    drawBox(0.0f, y0 + 4.0f, 0.0f, 0.18f, 0.12f, 4.3f, 0.45f, 0.22f, 0.10f);

    drawBox(0.0f, y0 + 0.75f, 1.72f, 0.9f, 1.5f, 0.1f, 0.35f, 0.20f, 0.10f);
    // Windows: blue glass by day, warm light from inside at night.
    for (int i = -1; i <= 1; i += 2) {
        drawBox(i * 1.5f, y0 + 1.35f, 1.71f, 0.95f, 0.95f, 0.08f, 0.45f, 0.30f, 0.15f);
        setEmission(0.95f * night, 0.70f * night, 0.30f * night);
        drawBox(i * 1.5f, y0 + 1.35f, 1.74f, 0.75f, 0.75f, 0.08f,
                lerpf(0.20f, 0.30f, night), lerpf(0.45f, 0.22f, night),
                lerpf(0.70f, 0.08f, night));
        clearEmission();
    }
    // Hurricane lantern hanging by the door.
    drawBox(-1.2f, y0 + 1.15f, 1.80f, 0.04f, 0.3f, 0.04f, 0.2f, 0.2f, 0.2f);
    setEmission(1.0f * night, 0.75f * night, 0.30f * night);
    drawBox(-1.2f, y0 + 0.82f, 1.86f, 0.22f, 0.30f, 0.16f,
            1.0f, 0.80f, 0.35f);
    clearEmission();
    drawPyramid(-1.2f, y0 + 0.97f, 1.86f, 0.26f, 0.12f, 0.2f, 0.25f, 0.25f, 0.25f);

    // Spade leaning against the wall while the farmer rests.
    if (g_farmer.sit > 0.5f) {
        glPushMatrix();
        glTranslatef(2.05f, y0, 1.95f);
        glRotatef(-12.0f, 1.0f, 0.0f, 0.0f);
        drawBoxC(0.0f, 0.65f, 0.0f, 0.08f, 1.3f, 0.08f, COL_WOOD);
        drawBox(0.0f, 0.12f, 0.0f, 0.32f, 0.24f, 0.05f, 0.45f, 0.45f, 0.48f);
        glPopMatrix();
    }
    endPlace();

    // Cane stool (mora) where the farmer sits in the evening.
    drawBox(FARMER_HOME_X, 0.2f, FARMER_HOME_Z, 0.5f, 0.4f, 0.5f, 0.70f, 0.55f, 0.30f);
    drawBox(FARMER_HOME_X, 0.395f, FARMER_HOME_Z, 0.56f, 0.03f, 0.56f, 0.58f, 0.42f, 0.22f);
}

// Haystacks (kher-er gada) that appear when the crop is harvested.
static void drawHaystacks() {
    float s = smooth01(g_crop.growth - 1.0f);
    if (s < 0.02f) return;
    const float spots[3][2] = {{11.6f, -11.2f}, {13.6f, -11.8f}, {12.4f, -13.4f}};
    for (int i = 0; i < 3; ++i) {
        float x = spots[i][0], z = spots[i][1];
        drawBox(x, 0.35f * s, z, 1.8f, 0.7f * s, 1.8f, 0.80f, 0.66f, 0.30f);
        drawPyramid(x, 0.7f * s, z, 1.9f, 1.8f * s, 1.9f, 0.86f, 0.72f, 0.34f);
        drawBoxC(x, 0.7f * s + 1.8f * s, z, 0.06f, 0.5f * s, 0.06f, COL_WOOD);
    }
}

static void drawDistantVillage() {
    struct SmallHouse { float x, z, s; };
    static const SmallHouse houses[] = {
        {-18.0f, -22.0f, 0.55f}, {-8.0f, -24.0f, 0.5f}, {4.0f, -23.0f, 0.6f},
        {14.0f, -22.0f, 0.5f},   {22.0f, -24.0f, 0.55f},
    };
    for (const SmallHouse &h : houses) {
        beginPlace(h.x, 0.0f, h.z, 0.0f, h.s);
        drawBox(0.0f, 0.8f, 0.0f, 3.2f, 1.6f, 2.6f, 0.70f, 0.55f, 0.40f);
        drawTriPrism(0.0f, 1.6f, 0.0f, 3.8f, 1.3f, 3.0f, 0.55f, 0.28f, 0.15f);
        endPlace();
        drawLeafyTree(h.x + 2.5f, h.z + 1.0f, 0.45f, 0.18f, 0.45f, 0.16f);
    }
}

static void drawHills() {
    drawPyramid(-34.0f, 0.0f, -40.0f, 26.0f, 8.0f, 8.0f, 0.36f, 0.50f, 0.42f);
    drawPyramid(30.0f, 0.0f, -42.0f, 28.0f, 9.0f, 8.0f, 0.36f, 0.50f, 0.42f);
    drawPyramid(-20.0f, 0.0f, -32.0f, 22.0f, 7.0f, 6.0f, 0.35f, 0.50f, 0.35f);
    drawPyramid(0.0f, 0.0f, -34.0f, 26.0f, 9.0f, 6.0f, 0.30f, 0.45f, 0.38f);
    drawPyramid(20.0f, 0.0f, -32.0f, 20.0f, 6.0f, 6.0f, 0.35f, 0.50f, 0.35f);
}

// ============================================================================
// 8. THE FARMER
// ============================================================================
// Route between the field gate and the stool at home.
static const float ROUTE[][2] = {
    {2.0f, WALKWAY_Z}, {12.2f, WALKWAY_Z}, {13.4f, -1.6f},
    {FARMER_HOME_X, FARMER_HOME_Z},
};
static const int ROUTE_N = sizeof(ROUTE) / sizeof(ROUTE[0]);

// Point at fraction t (0..1, by arc length) along ROUTE.
static void routePoint(float t, float &x, float &z) {
    float total = 0.0f, len[8];
    for (int i = 0; i < ROUTE_N - 1; ++i) {
        len[i] = std::hypot(ROUTE[i + 1][0] - ROUTE[i][0],
                            ROUTE[i + 1][1] - ROUTE[i][1]);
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
static void workPoint(float t, float &x, float &z) {
    float p = t * 0.22f;
    x = -7.0f + 14.0f * (0.5f + 0.5f * std::sin(p));
    z = 5.0f + std::sin(p * 0.7f);
}

// Where the farmer should be at this hour, and what he is doing.
static FarmerActivity farmerTarget(float hour, float &x, float &z) {
    const float gx = ROUTE[0][0], gz = ROUTE[0][1];
    float wx, wz;
    workPoint(g_clock.animTime, wx, wz);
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

static const char *farmerStatus() {
    switch (g_farmer.activity) {
        case ACT_REST:      return "Resting by the lantern";
        case ACT_TO_FIELD:  return "Walking to the field";
        case ACT_WORKING:   return "Working in the paddy";
        case ACT_FINISHING: return "Finishing work";
        case ACT_TO_HOME:   return "Walking home";
    }
    return "";
}

static void updateFarmer(float dt, bool snap) {
    Farmer &f = g_farmer;
    float tx, tz;
    f.activity = farmerTarget(g_clock.hour, tx, tz);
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
    if (f.activity == ACT_WORKING && g_clock.animate) {
        float c = 0.5f + 0.5f * std::sin(g_clock.animTime * 0.9f);
        plant = c * c * 30.0f;
    }
    f.bend = approach(f.bend, plant, 4.0f, dt);
    f.y = approach(f.y, groundHeightAt(f.x, f.z), 10.0f, dt);
}

// Farmer model, facing +z. White panjabi, checked blue lungi folded up for
// field work, red gamchha, palm-leaf hat (mathal) and a spade (kodal).
static void drawFarmer() {
    const Farmer &f = g_farmer;
    static const float LUNGI[3] = {0.15f, 0.25f, 0.55f};
    static const float LUNGI_D[3] = {0.10f, 0.17f, 0.40f};
    static const float SHIRT[3] = {0.93f, 0.91f, 0.86f};
    static const float SKIN[3]  = {0.62f, 0.44f, 0.30f};
    float swing = std::sin(f.stride) * 28.0f * f.walk;
    float hipY  = 0.76f - 0.34f * f.sit;

    beginPlace(f.x, f.y, f.z, f.heading, 1.0f);
    // Legs: thigh + shin + foot, hinged at hip and knee.
    for (int s = -1; s <= 1; s += 2) {
        float thigh = s * swing - 85.0f * f.sit;
        float knee  = 85.0f * f.sit
                      + 18.0f * f.walk * std::max(0.0f, std::sin(f.stride + s * 1.6f));
        glPushMatrix();
        glTranslatef(s * 0.16f, hipY, 0.0f);
        glRotatef(thigh, 1.0f, 0.0f, 0.0f);
        drawBoxC(0.0f, -0.19f, 0.0f, 0.26f, 0.40f, 0.28f, LUNGI);
        glTranslatef(0.0f, -0.38f, 0.0f);
        glRotatef(knee, 1.0f, 0.0f, 0.0f);
        drawBoxC(0.0f, -0.17f, 0.0f, 0.20f, 0.34f, 0.22f, SKIN);
        drawBox(0.0f, -0.36f, 0.05f, 0.20f, 0.06f, 0.30f, 0.40f, 0.28f, 0.18f);
        glPopMatrix();
    }
    // Upper body, leaning forward from the hip while planting.
    glPushMatrix();
    glTranslatef(0.0f, hipY, 0.0f);
    glRotatef(f.bend, 1.0f, 0.0f, 0.0f);
    drawBoxC(0.0f, -0.06f, 0.0f, 0.62f, 0.26f, 0.36f, LUNGI);       // lungi waist
    drawBoxC(0.0f, -0.10f, 0.0f, 0.63f, 0.05f, 0.37f, LUNGI_D);     // check stripe
    drawBoxC(0.0f, 0.36f, 0.0f, 0.72f, 0.66f, 0.40f, SHIRT);        // panjabi
    drawBox(-0.27f, 0.44f, 0.0f, 0.15f, 0.62f, 0.43f, 0.85f, 0.20f, 0.15f);
    drawBox(-0.27f, 0.44f, 0.0f, 0.155f, 0.06f, 0.435f, 0.95f, 0.85f, 0.75f);
    // Arms (swing opposite to the legs; rest on the knees when sitting).
    for (int s = -1; s <= 1; s += 2) {
        glPushMatrix();
        glTranslatef(s * 0.47f, 0.62f, 0.0f);
        glRotatef(-s * swing * 0.7f - 45.0f * f.sit - f.bend * 0.8f,
                  1.0f, 0.0f, 0.0f);
        drawBoxC(0.0f, -0.30f, 0.0f, 0.19f, 0.60f, 0.20f, SHIRT);
        drawBoxC(0.0f, -0.66f, 0.0f, 0.16f, 0.13f, 0.16f, SKIN);
        if (s > 0 && f.sit < 0.5f) {                 // spade in right hand
            drawBoxC(0.0f, -0.70f, 0.14f, 0.08f, 1.25f, 0.08f, COL_WOOD);
            drawBox(0.0f, -1.30f, 0.14f, 0.32f, 0.24f, 0.05f, 0.45f, 0.45f, 0.48f);
        }
        glPopMatrix();
    }
    // Head, hair, eyes and hat.
    drawBoxC(0.0f, 0.90f, 0.0f, 0.40f, 0.40f, 0.38f, SKIN);
    drawBox(0.0f, 0.98f, -0.10f, 0.42f, 0.24f, 0.20f, 0.10f, 0.08f, 0.07f);
    for (int s = -1; s <= 1; s += 2)
        drawBox(s * 0.09f, 0.93f, 0.195f, 0.06f, 0.05f, 0.02f, 0.08f, 0.06f, 0.05f);
    drawPyramid(0.0f, 1.07f, 0.0f, 1.15f, 0.06f, 1.15f, 0.80f, 0.65f, 0.28f);
    drawPyramid(0.0f, 1.08f, 0.0f, 0.80f, 0.42f, 0.80f, 0.86f, 0.71f, 0.31f);
    glPopMatrix();
    endPlace();
}

// ============================================================================
// 9. SKY, WEATHER AND AMBIENT LIFE
// ============================================================================
// Gradient sky cylinder + stars + sun + moon, centred on the eye so they
// look infinitely far away. Drawn first with depth writes off.
static void drawSkyDome() {
    const float *e = g_view.eye;
    const int SEG = 36;
    const float rings[4] = {-40.0f, 4.0f, 55.0f, 110.0f};
    const float *cols[4] = {g_env.horizon, g_env.horizon, g_env.zenith, g_env.zenith};
    glBegin(GL_QUADS);
    for (int r = 0; r < 3; ++r) {
        for (int i = 0; i < SEG; ++i) {
            float a0 = i * 2.0f * PI_F / SEG, a1 = (i + 1) * 2.0f * PI_F / SEG;
            float x0 = e[0] + std::cos(a0) * SKY_RADIUS, z0 = e[2] + std::sin(a0) * SKY_RADIUS;
            float x1 = e[0] + std::cos(a1) * SKY_RADIUS, z1 = e[2] + std::sin(a1) * SKY_RADIUS;
            glColor3fv(cols[r]);
            glVertex3f(x0, rings[r], z0); glVertex3f(x1, rings[r], z1);
            glColor3fv(cols[r + 1]);
            glVertex3f(x1, rings[r + 1], z1); glVertex3f(x0, rings[r + 1], z0);
        }
    }
    glEnd();

    // Stars: fixed directions on the dome, twinkling, hidden by rain.
    float starA = g_env.night * (1.0f - g_weather.rain);
    if (starA > 0.02f) {
        glPointSize(2.0f);
        glBegin(GL_POINTS);
        for (int i = 0; i < 260; ++i) {
            float az = hash01(i) * 2.0f * PI_F;
            float el = 0.08f + hash01(i + 300) * 1.3f;
            float d[3] = {std::cos(el) * std::cos(az), std::sin(el),
                          std::cos(el) * std::sin(az)};
            float b = (0.45f + 0.55f * hash01(i + 600))
                      * (0.75f + 0.25f * std::sin(g_clock.realTime * 3.0f + i));
            glColor4f(1.0f, 1.0f, 0.95f, b * starA);
            glVertex3f(e[0] + d[0] * 120.0f, e[1] + d[1] * 120.0f, e[2] + d[2] * 120.0f);
        }
        glEnd();
    }

    // Sun with a soft halo; warmer near the horizon.
    const float *s = g_env.sunDir;
    if (s[1] > -0.06f) {
        float c[3] = {e[0] + s[0] * 120.0f, e[1] + s[1] * 120.0f, e[2] + s[2] * 120.0f};
        float warm = clampf(s[1] * 3.0f, 0.0f, 1.0f);
        float vis = 1.0f - 0.75f * g_weather.rain;
        drawBillboardDisc(c, 11.0f, 1.0f, lerpf(0.6f, 0.9f, warm), 0.4f, 0.22f * vis);
        drawBillboardDisc(c, 7.5f, 1.0f, lerpf(0.65f, 0.92f, warm), 0.5f, 0.25f * vis);
        drawBillboardDisc(c, 5.0f, 1.0f, lerpf(0.55f, 0.95f, warm),
                          lerpf(0.2f, 0.7f, warm), vis);
    }
    // Moon with two craters, fading in at night.
    const float *m = g_env.moonDir;
    float moonA = g_env.night * (1.0f - 0.7f * g_weather.rain);
    if (m[1] > -0.06f && moonA > 0.02f) {
        float c[3] = {e[0] + m[0] * 120.0f, e[1] + m[1] * 120.0f, e[2] + m[2] * 120.0f};
        drawBillboardDisc(c, 7.0f, 0.8f, 0.85f, 1.0f, 0.10f * moonA);
        drawBillboardDisc(c, 3.6f, 0.94f, 0.94f, 0.86f, moonA);
        float c1[3], c2[3];
        for (int i = 0; i < 3; ++i) {
            c1[i] = c[i] + g_view.right[i] * 1.1f + g_view.up[i] * 0.8f;
            c2[i] = c[i] - g_view.right[i] * 0.9f - g_view.up[i] * 1.0f;
        }
        drawBillboardDisc(c1, 0.8f, 0.78f, 0.78f, 0.74f, moonA);
        drawBillboardDisc(c2, 0.55f, 0.80f, 0.80f, 0.76f, moonA);
    }
}

// Clouds: flattened boxes that drift and wrap. More and darker in rain.
static void drawClouds() {
    static const float baseX[7] = {-25.0f, -8.0f, 10.0f, 24.0f, -16.0f, 2.0f, 18.0f};
    static const float baseY[7] = {15.0f, 17.5f, 14.5f, 16.5f, 13.0f, 14.0f, 12.5f};
    static const float speed[7] = {0.6f, 0.45f, 0.7f, 0.5f, 0.8f, 0.65f, 0.75f};
    float light = 0.35f + 0.65f * (1.0f - g_env.night);
    float c = light * (1.0f - 0.45f * g_weather.rain);
    float tint[3];
    for (int i = 0; i < 3; ++i) tint[i] = c * lerpf(1.0f, g_env.light[i], 0.25f);
    for (int i = 0; i < 7; ++i) {
        float size = (i < 4) ? 1.0f : smooth01(g_weather.rain * 1.5f - (i - 4) * 0.15f);
        if (size < 0.02f) continue;
        float x = baseX[i] + g_clock.animTime * speed[i] * (1.0f + g_weather.rain);
        x = std::fmod(x + 40.0f, 80.0f); if (x < 0.0f) x += 80.0f; x -= 40.0f;
        float y = baseY[i], z = -18.0f - i * 2.0f;
        float w = size;
        drawBox(x, y, z, 5.0f * w, 1.2f * w, 1.5f, tint[0], tint[1], tint[2]);
        drawBox(x - 1.8f * w, y - 0.2f, z, 3.0f * w, 1.0f * w, 1.5f,
                tint[0] * 0.95f, tint[1] * 0.95f, tint[2] * 0.95f);
        drawBox(x + 1.8f * w, y - 0.2f, z, 3.0f * w, 1.0f * w, 1.5f,
                tint[0] * 0.95f, tint[1] * 0.95f, tint[2] * 0.95f);
    }
}

// A small flock of birds flying over the fields by day (triangle wings).
static void drawBirds() {
    if (g_env.night > 0.3f || g_weather.rain > 0.5f) return;
    const float PATH = 110.0f;
    float along = std::fmod(g_clock.animTime * 3.0f, PATH) - PATH * 0.5f;
    const float dirX = 0.6f, dirZ = 0.8f;
    float head = std::atan2(dirX, dirZ) * RAD2DEG;
    setColor(0.12f, 0.12f, 0.14f);
    for (int b = 0; b < 5; ++b) {
        int row = (b + 1) / 2, side = (b % 2) ? -1 : 1;
        float bx = along * dirX, bz = along * dirZ;
        float flap = std::sin(g_clock.animTime * 9.0f + b) * 0.35f;
        beginPlace(bx, 14.0f + 0.4f * std::sin(g_clock.animTime + b), bz - 6.0f,
                   head, 1.0f);
        glTranslatef(side * row * 1.1f, 0.0f, -row * 1.2f);
        glBegin(GL_TRIANGLES);
        emitTri(0.0f, 0.0f, 0.25f, -0.9f, flap, -0.1f, 0.0f, 0.0f, -0.2f);
        emitTri(0.0f, 0.0f, 0.25f, 0.0f, 0.0f, -0.2f, 0.9f, flap, -0.1f);
        glEnd();
        endPlace();
    }
}

// Fireflies (jonaki) blinking over the paddy and canal at night.
static void drawFireflies() {
    float a = g_env.night * (1.0f - g_weather.rain);
    if (a < 0.05f) return;
    glPointSize(4.0f);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glBegin(GL_POINTS);
    for (int i = 0; i < 60; ++i) {
        float t = g_clock.animTime;
        float x = (hash01(i + 1100) - 0.5f) * 32.0f + std::sin(t * 0.4f + i) * 0.8f;
        float z = (hash01(i + 1200) - 0.5f) * 22.0f + 0.5f + std::cos(t * 0.3f + i) * 0.8f;
        float y = 0.5f + hash01(i + 1300) * 1.8f + std::sin(t * 0.9f + i * 2.0f) * 0.2f;
        float blink = std::max(0.0f, std::sin(t * 2.2f + i * 1.7f));
        glColor4f(0.85f, 1.0f, 0.35f, blink * blink * a);
        glVertex3f(x, y, z);
    }
    glEnd();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

// Monsoon rain: falling streaks around the camera target.
static void drawRain() {
    float r = g_weather.rain;
    if (r < 0.02f) return;
    const int MAX_DROPS = 900;
    const float HEIGHT = 24.0f, FALL = 20.0f;
    int count = static_cast<int>(MAX_DROPS * r);
    float c = 0.75f * (1.0f - 0.5f * g_env.night);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (int i = 0; i < count; ++i) {
        float x = g_cam.tx + (hash01(i + 2000) - 0.5f) * 60.0f;
        float z = g_cam.tz + (hash01(i + 3000) - 0.5f) * 50.0f;
        float y = std::fmod(hash01(i + 4000) * HEIGHT - g_clock.realTime * FALL, HEIGHT);
        if (y < 0.0f) y += HEIGHT;
        glColor4f(c, c, c * 1.1f, 0.0f);
        glVertex3f(x + 0.12f, y + 0.7f, z);
        glColor4f(c, c, c * 1.1f, 0.55f * r);
        glVertex3f(x, y, z);
    }
    glEnd();
}

// Warm glow around the lantern at night.
static void drawLampGlow() {
    float n = g_env.night;
    if (n < 0.05f) return;
    float c[3];
    houseToWorld(-1.2f, 1.95f, c[0], c[2]);
    c[1] = PLINTH_H + 0.82f;
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    drawBillboardDisc(c, 1.4f, 1.0f, 0.65f, 0.25f, 0.18f * n);
    drawBillboardDisc(c, 0.6f, 1.0f, 0.80f, 0.40f, 0.35f * n);
    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

// Soft blob shadow (triangle fan) pushed away from the light.
static void drawShadow(float x, float y, float z, float radius, float height) {
    const float *L = g_env.lightDir;
    float k = height * 0.35f / std::max(L[1], 0.3f);
    float ox = clampf(-L[0] * k, -3.0f, 3.0f), oz = clampf(-L[2] * k, -3.0f, 3.0f);
    float cx = x + ox * 0.5f, cz = z + oz * 0.5f;
    const int SEG = 16;
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0.0f, 0.0f, 0.0f, g_env.shadowAlpha);
    glVertex3f(cx, y, cz);
    glColor4f(0.0f, 0.0f, 0.0f, 0.0f);
    for (int i = 0; i <= SEG; ++i) {
        float a = i * 2.0f * PI_F / SEG;
        glVertex3f(cx + std::cos(a) * (radius + std::fabs(ox) * 0.4f), y,
                   cz + std::sin(a) * (radius + std::fabs(oz) * 0.4f));
    }
    glEnd();
}

static void drawShadows() {
    if (g_env.shadowAlpha < 0.01f) return;
    glDisable(GL_LIGHTING);
    glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);
    drawShadow(g_farmer.x, g_farmer.y + 0.01f, g_farmer.z, 0.55f, 1.8f);
    for (int i = 0; i < LEAFY_COUNT; ++i)
        drawShadow(LEAFY_TREES[i].x, 0.01f, LEAFY_TREES[i].z,
                   1.5f * LEAFY_TREES[i].s, 4.0f * LEAFY_TREES[i].s);
    for (int i = 0; i < PALM_COUNT; ++i)
        drawShadow(PALMS[i].x, 0.01f, PALMS[i].z, 1.6f, PALMS[i].s * 0.8f);
    drawShadow(HOUSE_X, 0.01f, HOUSE_Z, 3.4f, 3.0f);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDepthMask(GL_TRUE);
    glEnable(GL_LIGHTING);
}

// ============================================================================
// 10. CAMERA AND LIGHTING
// ============================================================================
static void applyCamera() {
    float cp = std::cos(g_cam.pitch), sp = std::sin(g_cam.pitch);
    float cy = std::cos(g_cam.yaw),   sy = std::sin(g_cam.yaw);
    View &v = g_view;
    v.eye[0] = g_cam.tx + g_cam.dist * cp * sy;
    v.eye[1] = g_cam.ty + g_cam.dist * sp;
    v.eye[2] = g_cam.tz + g_cam.dist * cp * cy;
    v.right[0] = cy;        v.right[1] = 0.0f; v.right[2] = -sy;
    v.up[0]    = -sp * sy;  v.up[1]    = cp;   v.up[2]    = -sp * cy;
    gluLookAt(v.eye[0], v.eye[1], v.eye[2], g_cam.tx, g_cam.ty, g_cam.tz,
              0.0f, 1.0f, 0.0f);
}

static void resetCamera() {
    g_cam.yaw = 0.0f; g_cam.pitch = 0.32f; g_cam.dist = 28.0f;
    g_cam.tx = 0.0f;  g_cam.ty = 1.0f;     g_cam.tz = -2.0f;
    g_cam.follow = false;
}

// Move the target on the ground plane, relative to the view direction.
static void moveCamera(float forward, float right) {
    float sy = std::sin(g_cam.yaw), cy = std::cos(g_cam.yaw);
    g_cam.tx += -sy * forward + cy * right;
    g_cam.tz += -cy * forward - sy * right;
    g_cam.tx = clampf(g_cam.tx, -35.0f, 35.0f);
    g_cam.tz = clampf(g_cam.tz, -35.0f, 35.0f);
    if (g_cam.follow) { g_cam.follow = false; showToast("Camera: free"); }
}

static void zoomCamera(float delta) {
    g_cam.dist = clampf(g_cam.dist + delta, CAM_MIN_DIST, CAM_MAX_DIST);
}

// Lights are set AFTER the camera so their positions are in world space.
static void applyLights() {
    const Environment &e = g_env;
    float base = 0.30f + 0.20f * e.strength;          // never pitch black
    float amb[4], diff[4];
    for (int i = 0; i < 3; ++i) {
        amb[i]  = base * (0.6f + 0.4f * e.light[i]);
        diff[i] = 0.75f * e.light[i] * e.strength
                  + 0.12f * e.night * (i == 2 ? 1.2f : 0.9f);   // moonlight
    }
    amb[3] = diff[3] = 1.0f;
    float pos[4] = {e.lightDir[0], e.lightDir[1], e.lightDir[2], 0.0f};
    glLightfv(GL_LIGHT0, GL_AMBIENT, amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diff);
    glLightfv(GL_LIGHT0, GL_POSITION, pos);

    // Lantern point light at the hut, only at night.
    if (e.night > 0.01f) {
        float lx, lz;
        houseToWorld(-1.2f, 2.3f, lx, lz);
        float lpos[4] = {lx, PLINTH_H + 0.9f, lz, 1.0f};
        float ldif[4] = {1.6f * e.night, 1.1f * e.night, 0.55f * e.night, 1.0f};
        float zero[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        glEnable(GL_LIGHT1);
        glLightfv(GL_LIGHT1, GL_POSITION, lpos);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, ldif);
        glLightfv(GL_LIGHT1, GL_AMBIENT, zero);
        glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.25f);
        glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.10f);
    } else {
        glDisable(GL_LIGHT1);
    }

    // Distance fog in the horizon colour (thicker in the rain).
    float fogCol[4] = {e.horizon[0], e.horizon[1], e.horizon[2], 1.0f};
    glFogfv(GL_FOG_COLOR, fogCol);
    glFogf(GL_FOG_START, lerpf(40.0f, 14.0f, g_weather.rain));
    glFogf(GL_FOG_END,   lerpf(135.0f, 65.0f, g_weather.rain));
}

// ============================================================================
// 11. HUD (2D overlay)
// ============================================================================
static void *const FONT_L = GLUT_BITMAP_HELVETICA_18;
static void *const FONT_S = GLUT_BITMAP_HELVETICA_12;

static int textWidth(void *font, const char *s) {
    return glutBitmapLength(font, reinterpret_cast<const unsigned char *>(s));
}
static void drawText(float x, float y, void *font, const char *s,
                     float r = 1.0f, float g = 1.0f, float b = 1.0f, float a = 1.0f) {
    glColor4f(r, g, b, a);
    glRasterPos2f(x, y);
    for (const char *p = s; *p; ++p) glutBitmapCharacter(font, *p);
}
static void drawRect2D(float x, float y, float w, float h,
                       float r, float g, float b, float a) {
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2f(x, y); glVertex2f(x + w, y);
    glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}
static void drawPanel(float x, float y, float w, float h) {
    drawRect2D(x, y, w, h, 0.04f, 0.06f, 0.09f, 0.62f);
    drawRect2D(x, y + h - 3.0f, w, 3.0f, 0.95f, 0.72f, 0.25f, 0.9f);  // accent
}

static const char *cropName(int stage) {
    switch (stage) {
        case CROP_SEEDLING: return "Seedling (chara)";
        case CROP_GROWING:  return "Growing (sobuj dhan)";
        default:            return "Harvest (paka dhan)";
    }
}

static void drawInfoPanel(int h) {
    char timeBuf[16], line[128];
    formatTime(g_clock.hour, timeBuf, sizeof(timeBuf));
    const float x = 16.0f, w = 330.0f, ph = 158.0f, top = h - 16.0f;
    drawPanel(x, top - ph, w, ph);
    float tx = x + 14.0f, y = top - 28.0f;
    drawText(tx, y, FONT_L, "BANGLAR DHANKHET", 0.98f, 0.78f, 0.32f);
    y -= 26.0f;
    std::snprintf(line, sizeof(line), "%s   -   %s", timeBuf, phaseName(g_clock.hour));
    drawText(tx, y, FONT_L, line);
    y -= 22.0f;
    std::snprintf(line, sizeof(line), "Speed %gx   |   %s   |   Motion %s",
                  g_clock.speed(), g_clock.paused ? "PAUSED" : "Running",
                  g_clock.animate ? "on" : "off");
    drawText(tx, y, FONT_S, line, 0.85f, 0.88f, 0.92f);
    y -= 18.0f;
    std::snprintf(line, sizeof(line), "Weather:  %s",
                  g_weather.raining ? "Monsoon rain" : "Clear sky");
    drawText(tx, y, FONT_S, line, 0.85f, 0.88f, 0.92f);
    y -= 18.0f;
    std::snprintf(line, sizeof(line), "Crop:  %s", cropName(g_crop.stage));
    drawText(tx, y, FONT_S, line, 0.85f, 0.88f, 0.92f);
    y -= 18.0f;
    std::snprintf(line, sizeof(line), "Farmer:  %s", farmerStatus());
    drawText(tx, y, FONT_S, line, 0.85f, 0.88f, 0.92f);
    y -= 18.0f;
    std::snprintf(line, sizeof(line), "Camera:  %s",
                  g_cam.follow ? "Following the farmer" : "Free orbit");
    drawText(tx, y, FONT_S, line, 0.85f, 0.88f, 0.92f);
}

// 24-hour timeline coloured by the sky, with a marker for the current time.
// Sits directly under the info panel, leaving the sky on the right clear.
static void drawTimeline(int h) {
    const float bw = 302.0f, bh = 14.0f;
    const float x = 30.0f, y = h - 16.0f - 158.0f - 10.0f - 44.0f;
    drawPanel(x - 14.0f, y - 30.0f, bw + 28.0f, 78.0f);
    const int STEPS = 96;
    glBegin(GL_QUADS);
    for (int i = 0; i < STEPS; ++i) {
        float sky0[3], sky1[3], l[3], s;
        sampleSky(24.0f * i / STEPS, sky0, l, s);
        sampleSky(24.0f * (i + 1) / STEPS, sky1, l, s);
        float x0 = x + bw * i / STEPS, x1 = x + bw * (i + 1) / STEPS;
        glColor3fv(sky0); glVertex2f(x0, y); glVertex2f(x0, y + bh);
        glColor3fv(sky1); glVertex2f(x1, y + bh); glVertex2f(x1, y);
    }
    glEnd();
    const char *labels[5] = {"0", "6", "12", "18", "24"};
    for (int i = 0; i < 5; ++i) {
        float lx = x + bw * i / 4.0f;
        drawRect2D(lx - 0.5f, y - 4.0f, 1.0f, 4.0f, 1, 1, 1, 0.6f);
        drawText(lx - textWidth(FONT_S, labels[i]) * 0.5f, y - 17.0f, FONT_S,
                 labels[i], 0.8f, 0.82f, 0.86f);
    }
    float mx = x + bw * g_clock.hour / 24.0f;
    drawRect2D(mx - 1.5f, y - 3.0f, 3.0f, bh + 6.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glBegin(GL_TRIANGLES);
    glVertex2f(mx - 6.0f, y + bh + 10.0f); glVertex2f(mx + 6.0f, y + bh + 10.0f);
    glVertex2f(mx, y + bh + 3.0f);
    glEnd();
    drawText(x, y + bh + 15.0f, FONT_S, g_clock.paused ? "24-HOUR CYCLE  -  PAUSED"
                                                     : "24-HOUR CYCLE",
             g_clock.paused ? 1.0f : 0.8f, g_clock.paused ? 0.75f : 0.82f,
             g_clock.paused ? 0.3f : 0.86f);
}

static void drawHelpPanel() {
    static const char *ROWS[][2] = {
        {"Mouse L-drag", "Orbit camera"},     {"Mouse R-drag", "Pan camera"},
        {"Wheel / + -", "Zoom"},              {"W A S D", "Move camera"},
        {"Arrow keys", "Orbit camera"},       {"C", "Follow the farmer"},
        {"R", "Reset camera"},                {"Space", "Pause / resume time"},
        {"[  ]", "Slower / faster"},          {",  .", "Scrub time -/+ 30 min"},
        {"1 - 6", "Dawn/Morn/Noon/Aft/Dusk/Night"}, {"T", "Restart day (05:00)"},
        {"M", "Monsoon rain on/off"},         {"G", "Next crop stage"},
        {"F", "Freeze / resume motion"},      {"P", "Save screenshot (.bmp)"},
        {"F11", "Fullscreen"},                {"H", "Hide this panel"},
        {"Esc", "Quit"},
    };
    const int N = sizeof(ROWS) / sizeof(ROWS[0]);
    const int PER_COL = (N + 1) / 2;
    const float lineH = 17.0f, colW = 300.0f, x = 16.0f, w = colW * 2.0f + 10.0f;
    const float ph = PER_COL * lineH + 40.0f, y0 = 16.0f;
    drawPanel(x, y0, w, ph);
    drawText(x + 14.0f, y0 + ph - 24.0f, FONT_L, "Controls", 0.98f, 0.78f, 0.32f);
    for (int i = 0; i < N; ++i) {
        float cx = x + 14.0f + (i / PER_COL) * colW;
        float y = y0 + ph - 46.0f - (i % PER_COL) * lineH;
        drawText(cx, y, FONT_S, ROWS[i][0], 1.0f, 0.86f, 0.55f);
        drawText(cx + 100.0f, y, FONT_S, ROWS[i][1], 0.88f, 0.90f, 0.94f);
    }
}

static void drawToast(int w, int h) {
    if (g_ui.toastTimer <= 0.0f || !g_ui.toast[0]) return;
    float a = clampf(g_ui.toastTimer / 0.5f, 0.0f, 1.0f);
    float tw = static_cast<float>(textWidth(FONT_L, g_ui.toast));
    float x = (w - tw) * 0.5f, y = h - 48.0f;
    drawRect2D(x - 18.0f, y - 12.0f, tw + 36.0f, 38.0f, 0.04f, 0.06f, 0.09f, 0.7f * a);
    drawText(x, y, FONT_L, g_ui.toast, 1.0f, 0.95f, 0.85f, a);
}

static void drawHUD() {
    int w = glutGet(GLUT_WINDOW_WIDTH), h = glutGet(GLUT_WINDOW_HEIGHT);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, w, 0.0, h);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);

    drawInfoPanel(h);
    drawTimeline(h);
    if (g_ui.showHelp) {
        drawHelpPanel();
    } else {
        const char *hint = "Press H for controls";
        drawText(w - textWidth(FONT_S, hint) - 16.0f, 16.0f, FONT_S, hint,
                 1.0f, 1.0f, 1.0f, 0.8f);
    }
    drawToast(w, h);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// ============================================================================
// 12. SCREENSHOT (24-bit BMP, no libraries needed)
// ============================================================================
static void put16(unsigned char *p, unsigned v) { p[0] = v & 255; p[1] = (v >> 8) & 255; }
static void put32(unsigned char *p, unsigned v) {
    for (int i = 0; i < 4; ++i) p[i] = (v >> (8 * i)) & 255;
}

static bool saveBMP(const char *path) {
    int w = glutGet(GLUT_WINDOW_WIDTH), h = glutGet(GLUT_WINDOW_HEIGHT);
    int rowBytes = (w * 3 + 3) & ~3;
    unsigned char *pixels = static_cast<unsigned char *>(std::malloc(rowBytes * h));
    if (!pixels) return false;
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels);
    for (int y = 0; y < h; ++y)                    // RGB -> BGR
        for (int x = 0; x < w; ++x)
            std::swap(pixels[y * rowBytes + x * 3], pixels[y * rowBytes + x * 3 + 2]);

    unsigned char header[54] = {'B', 'M'};
    put32(header + 2, 54 + rowBytes * h);
    put32(header + 10, 54);
    put32(header + 14, 40);
    put32(header + 18, w);
    put32(header + 22, h);
    put16(header + 26, 1);
    put16(header + 28, 24);
    put32(header + 34, rowBytes * h);
    FILE *f = std::fopen(path, "wb");
    bool ok = false;
    if (f) {
        ok = std::fwrite(header, 1, 54, f) == 54 &&
             std::fwrite(pixels, 1, rowBytes * h, f) == static_cast<size_t>(rowBytes * h);
        std::fclose(f);
    }
    std::free(pixels);
    return ok;
}

static void nextScreenshotName(char *buf, int size) {
    for (int i = 1; i < 1000; ++i) {
        std::snprintf(buf, size, "dhankhet_%03d.bmp", i);
        FILE *f = std::fopen(buf, "rb");
        if (!f) return;
        std::fclose(f);
    }
}

// ============================================================================
// 13. FRAME: RENDER AND UPDATE
// ============================================================================
static void display() {
    computeEnv();
    glClearColor(g_env.zenith[0], g_env.zenith[1], g_env.zenith[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    applyCamera();
    applyLights();

    // Sky: unlit, no fog, no depth writes (everything else draws over it).
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDepthMask(GL_FALSE);
    drawSkyDome();
    glDepthMask(GL_TRUE);
    glEnable(GL_LIGHTING);

    // Solid, lit, fogged world.
    glEnable(GL_FOG);
    drawHills();
    drawDistantVillage();
    drawGround();
    drawField();
    drawRicePlants();
    drawCanal();
    drawPond();
    drawHouse();
    drawHaystacks();
    drawTrees();
    drawFarmer();
    glDisable(GL_FOG);
    drawShadows();

    // Unlit effects.
    glDisable(GL_LIGHTING);
    drawClouds();
    drawBirds();
    drawFireflies();
    drawLampGlow();
    glDepthMask(GL_FALSE);
    drawRain();
    glDepthMask(GL_TRUE);
    glEnable(GL_LIGHTING);

    drawHUD();

    if (g_ui.shotPending) {
        g_ui.shotPending = false;
        char msg[300];
        if (saveBMP(g_ui.shotPath))
            std::snprintf(msg, sizeof(msg), "Screenshot saved: %s", g_ui.shotPath);
        else
            std::snprintf(msg, sizeof(msg), "Could not save %s", g_ui.shotPath);
        std::printf("%s\n", msg);
        if (g_ui.exitAfterShot) std::exit(0);
        showToast(msg);
    }
    glutSwapBuffers();
}

// Advance everything that changes over time.
static void updateScene(float dt, bool snap) {
    g_clock.realTime += dt;
    if (g_clock.animate) g_clock.animTime += dt;
    if (!g_clock.paused)
        g_clock.hour = wrapHour(g_clock.hour + dt * (24.0f / CYCLE_SECONDS) * g_clock.speed());

    g_weather.rain = approach(g_weather.rain, g_weather.raining ? 1.0f : 0.0f, 1.2f, dt);
    g_crop.growth  = approach(g_crop.growth, static_cast<float>(g_crop.stage), 1.5f, dt);
    updateFarmer(dt, snap);

    if (g_cam.follow) {                  // ease the camera onto the farmer
        g_cam.tx = approach(g_cam.tx, g_farmer.x, 3.0f, dt);
        g_cam.tz = approach(g_cam.tz, g_farmer.z, 3.0f, dt);
    }
    if (g_ui.toastTimer > 0.0f) g_ui.toastTimer -= dt;
}

static void timer(int) {
    static int last = -1;
    int now = glutGet(GLUT_ELAPSED_TIME);
    if (last < 0) last = now;
    float dt = std::min((now - last) / 1000.0f, 0.1f);   // clamp after a hitch
    last = now;
    updateScene(dt, false);
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

static void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(CAM_FOV, static_cast<double>(w) / h, CAM_NEAR, CAM_FAR);
    glMatrixMode(GL_MODELVIEW);
}

// ============================================================================
// 14. INPUT
// ============================================================================
static void jumpToHour(float hour, const char *label) {
    g_clock.hour = wrapHour(hour);
    updateFarmer(0.0f, true);
    if (label) showToast(label);
}

static void keyboard(unsigned char key, int, int) {
    char msg[96];
    switch (key) {
        case 27: std::exit(0);
        case ' ':
            g_clock.paused = !g_clock.paused;
            showToast(g_clock.paused ? "Time paused" : "Time running");
            break;
        case '[': case ']':
            g_clock.speedIdx = std::max(0, std::min(SPEED_COUNT - 1,
                                  g_clock.speedIdx + (key == ']' ? 1 : -1)));
            std::snprintf(msg, sizeof(msg), "Speed %gx", g_clock.speed());
            showToast(msg);
            break;
        case ',': case '<': jumpToHour(g_clock.hour - SCRUB_HOURS, nullptr); break;
        case '.': case '>': jumpToHour(g_clock.hour + SCRUB_HOURS, nullptr); break;
        case 't': case 'T':
            g_clock.paused = false;
            jumpToHour(5.0f, "New day - 05:00 AM");
            break;
        case 'f': case 'F':
            g_clock.animate = !g_clock.animate;
            showToast(g_clock.animate ? "Motion resumed" : "Motion frozen");
            break;
        case 'm': case 'M':
            g_weather.raining = !g_weather.raining;
            showToast(g_weather.raining ? "Monsoon rain begins" : "The rain clears");
            break;
        case 'g': case 'G':
            g_crop.stage = (g_crop.stage + 1) % 3;
            std::snprintf(msg, sizeof(msg), "Crop: %s", cropName(g_crop.stage));
            showToast(msg);
            break;
        case 'c': case 'C':
            g_cam.follow = !g_cam.follow;
            showToast(g_cam.follow ? "Camera: following the farmer" : "Camera: free");
            break;
        case 'r': case 'R': resetCamera(); showToast("Camera reset"); break;
        case 'h': case 'H': g_ui.showHelp = !g_ui.showHelp; break;
        case 'p': case 'P':
            nextScreenshotName(g_ui.shotPath, sizeof(g_ui.shotPath));
            g_ui.shotPending = true;
            break;
        case '+': case '=': zoomCamera(-CAM_ZOOM_STEP); break;
        case '-': case '_': zoomCamera(CAM_ZOOM_STEP);  break;
        case 'w': case 'W': moveCamera(CAM_MOVE_STEP, 0.0f);  break;
        case 's': case 'S': moveCamera(-CAM_MOVE_STEP, 0.0f); break;
        case 'a': case 'A': moveCamera(0.0f, -CAM_MOVE_STEP); break;
        case 'd': case 'D': moveCamera(0.0f, CAM_MOVE_STEP);  break;
        case '1': case '2': case '3': case '4': case '5': case '6': {
            static const float HOURS[6] = {6.0f, 9.0f, 12.0f, 16.0f, 18.5f, 22.0f};
            static const char *NAMES[6] = {"Dawn - 06:00 AM", "Morning - 09:00 AM",
                                           "Noon - 12:00 PM", "Afternoon - 04:00 PM",
                                           "Dusk - 06:30 PM", "Night - 10:00 PM"};
            int i = key - '1';
            g_clock.paused = true;           // presets freeze time for demos
            jumpToHour(HOURS[i], NAMES[i]);
            break;
        }
        default: break;
    }
    glutPostRedisplay();
}

static void special(int key, int, int) {
    switch (key) {
        case GLUT_KEY_LEFT:  g_cam.yaw -= CAM_ORBIT_STEP; break;
        case GLUT_KEY_RIGHT: g_cam.yaw += CAM_ORBIT_STEP; break;
        case GLUT_KEY_UP:
            g_cam.pitch = clampf(g_cam.pitch + CAM_ORBIT_STEP, CAM_MIN_PITCH, CAM_MAX_PITCH);
            break;
        case GLUT_KEY_DOWN:
            g_cam.pitch = clampf(g_cam.pitch - CAM_ORBIT_STEP, CAM_MIN_PITCH, CAM_MAX_PITCH);
            break;
        case GLUT_KEY_F11:
            g_ui.fullscreen = !g_ui.fullscreen;
            if (g_ui.fullscreen) glutFullScreen();
            else { glutReshapeWindow(WINDOW_W, WINDOW_H); glutPositionWindow(80, 60); }
            break;
        default: break;
    }
    glutPostRedisplay();
}

static void mouse(int button, int state, int x, int y) {
    bool down = (state == GLUT_DOWN);
    if (button == GLUT_LEFT_BUTTON)  g_cam.orbiting = down;
    if (button == GLUT_RIGHT_BUTTON) g_cam.panning = down;
    if (down && button == 3) zoomCamera(-CAM_ZOOM_STEP);   // wheel up (freeglut)
    if (down && button == 4) zoomCamera(CAM_ZOOM_STEP);    // wheel down
    g_cam.lastX = x; g_cam.lastY = y;
}

static void mouseMotion(int x, int y) {
    int dx = x - g_cam.lastX, dy = y - g_cam.lastY;
    g_cam.lastX = x; g_cam.lastY = y;
    if (g_cam.orbiting) {
        g_cam.yaw  += dx * 0.005f;
        g_cam.pitch = clampf(g_cam.pitch + dy * 0.005f, CAM_MIN_PITCH, CAM_MAX_PITCH);
    } else if (g_cam.panning) {
        float k = g_cam.dist * 0.0025f;
        moveCamera(dy * k, -dx * k);
    }
    glutPostRedisplay();
}

// ============================================================================
// 15. ENTRY POINT
// ============================================================================
static void printUsage() {
    std::printf(
        "Usage: dhankhet [options]\n"
        "  --time H          start at hour H (0-24), e.g. --time 18.5\n"
        "  --rain            start with monsoon rain\n"
        "  --crop N          crop stage: 0 seedling, 1 growing, 2 harvest\n"
        "  --paused          start with time paused\n"
        "  --no-help         start with the controls panel hidden\n"
        "  --screenshot F    render one frame to F (.bmp) and exit\n");
}

static bool parseArgs(int argc, char **argv) {
    for (int i = 1; i < argc; ++i) {
        const char *a = argv[i];
        bool hasNext = (i + 1 < argc);
        if (!std::strcmp(a, "--time") && hasNext) {
            g_clock.hour = wrapHour(static_cast<float>(std::atof(argv[++i])));
        } else if (!std::strcmp(a, "--rain")) {
            g_weather.raining = true; g_weather.rain = 1.0f;
        } else if (!std::strcmp(a, "--crop") && hasNext) {
            g_crop.stage = std::max(0, std::min(2, std::atoi(argv[++i])));
            g_crop.growth = static_cast<float>(g_crop.stage);
        } else if (!std::strcmp(a, "--paused")) {
            g_clock.paused = true;
        } else if (!std::strcmp(a, "--no-help")) {
            g_ui.showHelp = false;
        } else if (!std::strcmp(a, "--screenshot") && hasNext) {
            std::snprintf(g_ui.shotPath, sizeof(g_ui.shotPath), "%s", argv[++i]);
            g_ui.shotPending = g_ui.exitAfterShot = true;
        } else if (!std::strcmp(a, "--help") || !std::strcmp(a, "-h")) {
            printUsage(); return false;
        } else {
            std::printf("Unknown option: %s\n", a); printUsage(); return false;
        }
    }
    return true;
}

static void initGL() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_NORMALIZE);              // keep normals unit length after glScale
    glEnable(GL_COLOR_MATERIAL);         // glColor sets ambient + diffuse
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);   // thin leaves lit both sides
    glShadeModel(GL_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glHint(GL_FOG_HINT, GL_NICEST);
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    if (!parseArgs(argc, argv)) return 0;

    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutInitWindowPosition(80, 60);
    glutCreateWindow(APP_TITLE);
    initGL();

    resetCamera();
    updateScene(0.0f, true);             // place the farmer before frame 1
    if (!g_ui.exitAfterShot) showToast("Welcome to Banglar Dhankhet");

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    glutMouseFunc(mouse);
    glutMotionFunc(mouseMotion);
    glutTimerFunc(16, timer, 0);

    std::printf("Banglar Dhankhet - press H in the window for controls, Esc to quit.\n");
    glutMainLoop();
    return 0;
}
