#include "gameplay/Collision.h"

#include "core/MathUtil.h"
#include "world/FieldLayout.h"
#include "world/Homestead.h"
#include "world/Village.h"
#include "world/World.h"

#include <cmath>

namespace dk {
namespace {

// Footbridge, ditch planks and pond steps (must match world/Fields.cpp).
constexpr float BRIDGE_HALF_LEN  = 3.2f;
constexpr float BRIDGE_HALF_W    = 0.62f;   // inside the rails
constexpr float BRIDGE_DECK_TOP  = 0.445f;
constexpr float PLANK_X          = 2.0f;
constexpr float PLANK_HALF_W     = 0.30f;
constexpr float PLANK_HALF_LEN   = 1.7f;
constexpr float PLANK_TOP        = 0.085f;
constexpr int   POND_STEPS       = 6;
constexpr float STEP_HALF_W      = 1.6f;

// Haystack spots in the hut's frame (see world/Village.cpp).
const float HAYSTACKS[4][2] = {{-4.5f, -6.0f}, {-2.0f, -7.2f}, {-6.0f, -8.4f}, {-3.4f, -9.6f}};

float stepsStartZ() {
    const FieldLayout &L = layout();
    return L.pondCenter().y - L.pondRadii().y * 0.98f;
}

} // namespace

const char *surfaceName(Surface s) {
    switch (s) {
        case Surface::Grass:        return "Grass";
        case Surface::Soil:         return "Dry earth";
        case Surface::Mud:          return "Wet mud";
        case Surface::ShallowWater: return "Shallow water";
        case Surface::Wood:         return "Bamboo bridge";
        case Surface::Brick:        return "Brick steps";
    }
    return "";
}

void Collision::insert(int shape, glm::vec2 lo, glm::vec2 hi) {
    auto cell = [](float v) {
        return std::max(0, std::min(GRID - 1, static_cast<int>(std::floor(v / CELL)) + GRID / 2));
    };
    for (int j = cell(lo.y); j <= cell(hi.y); ++j)
        for (int i = cell(lo.x); i <= cell(hi.x); ++i) m_cells[j * GRID + i].push_back(shape);
}

void Collision::addCircle(glm::vec2 c, float r) {
    m_circles.push_back({c, r});
    insert(static_cast<int>(m_circles.size()) - 1, c - glm::vec2(r + 1.0f), c + glm::vec2(r + 1.0f));
}

void Collision::addBox(glm::vec2 c, glm::vec2 half, float angleDeg) {
    float a = angleDeg * DEG2RAD;
    m_boxes.push_back({c, half, std::cos(a), std::sin(a)});
    float ext = glm::length(half) + 1.0f;
    insert(-static_cast<int>(m_boxes.size()), c - glm::vec2(ext), c + glm::vec2(ext));
}

void Collision::build() {
    const FieldLayout &L = layout();
    // Trunk sizes match world/FoliageMeshes.cpp and the scales in world/Vegetation.cpp.
    for (const TreeSpot &t : leafyTrees()) addCircle({t.x, t.z}, 0.30f * 0.75f * t.s);
    for (const TreeSpot &t : palmTrees()) addCircle({t.x, t.z}, 0.26f * t.s / 9.0f);
    for (const TreeSpot &t : bananaClumps()) addCircle({t.x, t.z}, 0.55f * t.s);
    for (const TreeSpot &t : bambooGroves()) addCircle({t.x, t.z}, 1.45f * t.s);

    // The hut with its earth plinth (5 x 4 m, turned with the house) and the stool.
    addBox({HOUSE_X, HOUSE_Z}, {2.5f, 2.0f}, -HOUSE_ROT);
    float sx, sz;
    farmerHome(sx, sz);
    addCircle({sx, sz}, 0.3f);

    // The yards of all five homesteads, and the neighbours' houses.
    for (const HomesteadSolid &h : homesteadSolids()) {
        if (h.circle) addCircle(h.c, h.r);
        else          addBox(h.c, h.half, h.angleDeg);
    }

    // Bamboo footbridge rails, so the visitor stays on the deck.
    float bx = L.canalX(L.walkwayZ(L.canalX(0.0f)));
    m_bridge = {bx, L.walkwayZ(bx)};
    for (int s = -1; s <= 1; s += 2)
        addBox({bx, m_bridge.y + s * 0.74f}, {BRIDGE_HALF_LEN, 0.05f}, 0.0f);

    // Low brick walls beside the pond steps.
    glm::vec2 pc = L.pondCenter();
    float z0 = stepsStartZ();
    for (int s = -1; s <= 1; s += 2) addBox({pc.x + s * 1.75f, z0 + 0.6f}, {0.15f, 1.7f}, 0.0f);
}

void Collision::pushOutCircle(glm::vec2 &p, float radius, const Circle &c) {
    glm::vec2 d = p - c.c;
    float min = radius + c.r, len2 = glm::dot(d, d);
    if (len2 >= min * min) return;
    float len = std::sqrt(len2);
    p = (len > 1e-5f) ? c.c + d * (min / len) : c.c + glm::vec2(min, 0.0f);
}

void Collision::pushOutBox(glm::vec2 &p, float radius, const Box &b) {
    // Into the box frame.
    glm::vec2 d = p - b.c;
    glm::vec2 l(d.x * b.cosA + d.y * b.sinA, -d.x * b.sinA + d.y * b.cosA);
    glm::vec2 q = glm::clamp(l, -b.half, b.half);
    glm::vec2 off = l - q;
    float len2 = glm::dot(off, off);
    if (len2 >= radius * radius) return;
    if (len2 > 1e-8f) {
        l = q + off * (radius / std::sqrt(len2));
    } else {
        // Centre inside the box: leave through the nearest face.
        float px = b.half.x - std::fabs(l.x), pz = b.half.y - std::fabs(l.y);
        if (px < pz) l.x = (l.x < 0 ? -1.0f : 1.0f) * (b.half.x + radius);
        else         l.y = (l.y < 0 ? -1.0f : 1.0f) * (b.half.y + radius);
    }
    p = b.c + glm::vec2(l.x * b.cosA - l.y * b.sinA, l.x * b.sinA + l.y * b.cosA);
}

void Collision::resolve(glm::vec2 &p, float radius, const World &world) const {
    // A few passes let the circle settle between shapes that touch each other.
    for (int pass = 0; pass < 3; ++pass) {
        int i = std::max(0, std::min(GRID - 1, static_cast<int>(std::floor(p.x / CELL)) + GRID / 2));
        int j = std::max(0, std::min(GRID - 1, static_cast<int>(std::floor(p.y / CELL)) + GRID / 2));
        for (int s : m_cells[j * GRID + i]) {
            if (s >= 0) pushOutCircle(p, radius, m_circles[s]);
            else        pushOutBox(p, radius, m_boxes[-1 - s]);
        }
        if (world.crop.growth > 1.5f) {
            for (const auto &h : HAYSTACKS) {
                float x, z;
                houseToWorld(h[0], h[1], x, z);
                pushOutCircle(p, radius, {{x, z}, 1.0f});
            }
        }
        pushOutCircle(p, radius, {{world.farmer.x, world.farmer.z}, 0.3f});
    }
}

bool Collision::blocked(glm::vec2 p) const {
    if (std::fabs(p.x) > WORLD_LIMIT || std::fabs(p.y) > WORLD_LIMIT) return true;
    const FieldLayout &L = layout();
    // Canal: deep in the middle, crossed only on the footbridge.
    bool onBridge = std::fabs(p.x - m_bridge.x) < BRIDGE_HALF_LEN &&
                    std::fabs(p.y - m_bridge.y) < BRIDGE_HALF_W + 0.2f;
    if (!onBridge && std::fabs(p.x - L.canalX(p.y)) < 1.75f) return true;
    // Pond: walk down the steps to the water's edge, but no further.
    if (L.pondDistance(p.x, p.y) < 0.98f) {
        glm::vec2 c = L.pondCenter();
        bool onSteps = std::fabs(p.x - c.x) < STEP_HALF_W - 0.25f && p.y < stepsStartZ() + 1.2f;
        if (!onSteps) return true;
    }
    return false;
}

GroundInfo Collision::ground(glm::vec2 p, const World &world) const {
    const FieldLayout &L = layout();
    GroundInfo g;
    float terrain = L.terrainHeight(p.x, p.y);
    float ridge = L.ridgeHeight(p.x, p.y);
    g.height = std::max(terrain, ridge);

    // Structures first: they are above everything else.
    if (std::fabs(p.x - m_bridge.x) < BRIDGE_HALF_LEN && std::fabs(p.y - m_bridge.y) < 0.8f) {
        g.height = std::max(g.height, BRIDGE_DECK_TOP);
        g.surface = Surface::Wood;
        return g;
    }
    float dz = L.ditchZ(p.x);
    if (std::fabs(p.x - PLANK_X) < PLANK_HALF_W && std::fabs(p.y - dz) < PLANK_HALF_LEN) {
        g.height = std::max(g.height, PLANK_TOP);
        g.surface = Surface::Wood;
        return g;
    }
    glm::vec2 pc = L.pondCenter();
    float z0 = stepsStartZ();
    if (std::fabs(p.x - pc.x) < STEP_HALF_W && p.y > z0 - 0.65f && p.y < z0 + 2.5f) {
        int i = static_cast<int>(std::floor((p.y - (z0 - 0.65f)) / 0.45f));
        i = std::max(0, std::min(POND_STEPS - 1, i));
        float top = 0.30f - i * 0.16f;
        if (top > g.height - 0.05f || L.pondDistance(p.x, p.y) < 1.1f) {
            g.height = top;
            g.surface = Surface::Brick;
            return g;
        }
    }

    // On a ridge top: dry, packed earth.
    if (ridge >= terrain && ridge > 0.12f) {
        g.surface = Surface::Soil;
        return g;
    }

    // Inside a paddy plot: standing water until the crop ripens, then mud.
    int k = L.plotAt(p.x, p.y);
    if (k >= 0 && L.insideDistance(L.plots()[k], p.x, p.y) > 0.35f) {
        const Plot &pl = L.plots()[k];
        if (pl.type == PlotType::Fallow) {
            g.surface = Surface::Soil;
            g.speed = 0.85f;
            return g;
        }
        float offset = (pl.type == PlotType::Seedbed) ? -5.0f : pl.growthOffset;
        float growth = clampf(world.crop.growth + offset, 0.0f, 2.0f);
        bool water = growth < 1.6f;              // drains before the harvest (water shader)
        g.surface = water ? Surface::ShallowWater : Surface::Mud;
        g.speed = water ? 0.5f : 0.65f;
        g.height -= 0.06f;                       // feet sink into the soft mud
        return g;
    }

    // Wading in the ditch or at the edges of the canal and pond.
    float waterY = -10.0f;
    if (std::fabs(p.y - dz) < 1.1f && p.x > L.canalX(p.y)) waterY = -0.38f;
    if (std::fabs(p.x - L.canalX(p.y)) < 2.4f) waterY = L.canalWaterY();
    if (L.pondDistance(p.x, p.y) < 1.15f) waterY = L.pondWaterY();
    if (terrain < waterY - 0.02f) {
        g.surface = Surface::ShallowWater;
        g.speed = 0.45f;
        return g;
    }

    // Open ground: the dominant ground texture decides the surface.
    glm::vec4 w = L.surface(p.x, p.y);
    if (w.x >= w.y && w.x >= w.z && w.x >= w.w) g.surface = Surface::Grass;
    else if (w.y >= w.z && w.y >= w.w)         g.surface = Surface::Soil;
    else                                       { g.surface = Surface::Mud; g.speed = 0.8f; }
    return g;
}

} // namespace dk
