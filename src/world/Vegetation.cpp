#include "world/Vegetation.h"

#include "core/MathUtil.h"
#include "core/Noise.h"
#include "renderer/Renderer.h"
#include "world/FieldLayout.h"
#include "world/Village.h"
#include "world/World.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace dk {
namespace {

constexpr float CELL = 16.0f;

// Small random numbers for placement (deterministic).
float rnd(int i) { return hash01(i * 7 + 13); }

using Instance = Vegetation::Instance;

Instance make(float x, float y, float z, float scale, int seed, float bend) {
    return {glm::vec3(x, y, z), rnd(seed) * 2.0f * PI, scale, 0.86f + 0.28f * rnd(seed + 1),
            rnd(seed + 2) * 6.28f, bend};
}

// Is (x, z) clear of the hut, the courtyard, the bridge and the planks?
bool clearOfStructures(float x, float z) {
    const FieldLayout &L = layout();
    if (std::fabs(x - HOUSE_X) < 4.5f && std::fabs(z - HOUSE_Z) < 4.5f) return false;
    float bx = L.canalX(L.walkwayZ(L.canalX(0.0f)));
    if (std::fabs(x - bx) < 4.5f && std::fabs(z - L.walkwayZ(bx)) < 2.5f) return false;
    if (std::fabs(x - 2.0f) < 1.2f && std::fabs(z - L.ditchZ(2.0f)) < 2.5f) return false;
    glm::vec2 pc = L.pondCenter();
    if (std::fabs(x - pc.x) < 2.6f && z < pc.y - 3.5f && z > pc.y - 9.0f) return false;   // steps
    return true;
}

// Grass tufts on open grassy ground, in natural patches.
std::vector<Instance> placeGrass() {
    const FieldLayout &L = layout();
    std::vector<Instance> out;
    const float STEP = 0.75f, LIMIT = 150.0f;
    const glm::vec4 fb = L.fieldBounds();
    int n = 0;
    for (float z = -LIMIT; z < LIMIT; z += STEP) {
        for (float x = -LIMIT; x < LIMIT; x += STEP) {
            ++n;
            float px = x + (rnd(n) - 0.5f) * STEP, pz = z + (rnd(n + 50000) - 0.5f) * STEP;
            float patch = fbm2(px / 9.0f + 3.1f, pz / 9.0f, 3);
            if (rnd(n + 90000) > 0.25f + 0.75f * smooth01((patch - 0.25f) / 0.35f)) continue;
            glm::vec4 w = L.surface(px, pz);
            if (w.x < 0.65f) continue;
            bool nearFields = px > fb.x - 3.0f && px < fb.z + 3.0f && pz > fb.y - 3.0f && pz < fb.w + 3.0f;
            if (nearFields) {
                int k = L.plotAt(px, pz);
                if (k >= 0 && L.insideDistance(L.plots()[k], px, pz) > -0.4f) continue;
                if (L.ridgeHeight(px, pz) > -0.15f) continue;
            }
            float y = L.terrainHeight(px, pz);
            if (y < -0.12f || !clearOfStructures(px, pz)) continue;
            float scale = 0.9f + 0.9f * fbm2(px / 4.0f, pz / 4.0f + 9.0f, 2) + 0.3f * rnd(n + 7);
            out.push_back(make(px, y, pz, scale, n, 0.12f));
        }
    }
    return out;
}

// Reeds along the canal banks, the ditch and around the pond.
std::vector<Instance> placeReeds() {
    const FieldLayout &L = layout();
    std::vector<Instance> out;
    int n = 300000;
    auto tryPlace = [&](float x, float z) {
        ++n;
        if (fbm2(x / 7.0f, z / 7.0f + 4.0f, 2) < 0.45f || !clearOfStructures(x, z)) return;
        float y = L.terrainHeight(x, z);
        out.push_back(make(x, y, z, 0.8f + 0.45f * rnd(n), n, 0.10f));
    };
    for (float z = -150.0f; z < 150.0f; z += 0.8f)
        for (int s = -1; s <= 1; s += 2)
            tryPlace(L.canalX(z) + s * (2.0f + 0.9f * rnd(static_cast<int>(z * 10) + s * 7)), z);
    glm::vec4 fb = L.fieldBounds();
    for (float x = L.canalX(L.ditchZ(fb.x)) + 3.0f; x < fb.z; x += 1.0f)
        for (int s = -1; s <= 1; s += 2)
            tryPlace(x, L.ditchZ(x) + s * (0.9f + 0.4f * rnd(static_cast<int>(x * 10) + s)));
    glm::vec2 pc = L.pondCenter(), pr = L.pondRadii();
    for (int i = 0; i < 120; ++i) {
        float a = i * 2.0f * PI / 120.0f;
        float r = 1.0f + 0.1f * rnd(i + 400);
        tryPlace(pc.x + std::cos(a) * pr.x * r, pc.y + std::sin(a) * pr.y * r);
    }
    return out;
}

// Floating water hyacinth in drifts on the pond and the canal.
std::vector<Instance> placeHyacinth() {
    const FieldLayout &L = layout();
    std::vector<Instance> out;
    int n = 500000;
    glm::vec2 pc = L.pondCenter(), pr = L.pondRadii();
    for (int i = 0; i < 900; ++i) {
        ++n;
        float a = rnd(n) * 2.0f * PI, r = 0.35f + 0.6f * std::sqrt(rnd(n + 1));
        float x = pc.x + std::cos(a) * pr.x * r, z = pc.y + std::sin(a) * pr.y * r;
        if (fbm2(x / 3.5f, z / 3.5f, 2) < 0.55f || !clearOfStructures(x, z)) continue;
        out.push_back(make(x, L.pondWaterY(), z, 0.9f + 0.5f * rnd(n + 2), n, 0.0f));
    }
    for (float z = -150.0f; z < 150.0f; z += 0.45f) {
        ++n;
        float x = L.canalX(z) + (rnd(n) - 0.5f) * 2.8f;
        if (fbm2(x / 4.0f + 20.0f, z / 6.0f, 2) < 0.6f || !clearOfStructures(x, z)) continue;
        out.push_back(make(x, L.canalWaterY(), z, 0.8f + 0.5f * rnd(n + 2), n, 0.0f));
    }
    return out;
}

} // namespace

void Vegetation::addBatch(FoliageKind kind, int variant, std::vector<Instance> &list, float fadeStart,
                          float fadeEnd, bool reflect) {
    if (list.empty()) return;
    FoliageMesh fm = buildFoliage(kind, variant);
    Batch b;
    b.fadeStart = fadeStart;
    b.fadeEnd = fadeEnd;
    b.reflect = reflect;
    // Model size, for wind and the cell bounds.
    float radius = 0.0f, height = 0.01f;
    for (size_t i = 0; i < fm.vertices.size(); i += FoliageMesh::STRIDE) {
        radius = std::max(radius, std::sqrt(fm.vertices[i] * fm.vertices[i] + fm.vertices[i + 2] * fm.vertices[i + 2]));
        height = std::max(height, fm.vertices[i + 1]);
    }
    b.height = height;
    b.mesh.create(fm.vertices, {3, 3, 3, 2}, fm.indices);

    // Sort by cell so that each cell is one contiguous range.
    auto cellOf = [](const Instance &in) {
        int cx = static_cast<int>(std::floor(in.pos.x / CELL));
        int cz = static_cast<int>(std::floor(in.pos.z / CELL));
        return (cz + 1000) * 2000 + (cx + 1000);
    };
    std::stable_sort(list.begin(), list.end(),
                     [&](const Instance &a, const Instance &c) { return cellOf(a) < cellOf(c); });
    std::vector<float> data;
    data.reserve(list.size() * 8);
    for (size_t i = 0; i < list.size(); ++i) {
        const Instance &in = list[i];
        data.insert(data.end(), {in.pos.x, in.pos.y, in.pos.z, in.rot, in.scale, in.tint, in.phase, in.bend});
        int id = cellOf(in);
        if (b.cells.empty() || cellOf(list[b.cells.back().first]) != id)
            b.cells.push_back({static_cast<int>(i), 0, glm::vec3(1e9f), glm::vec3(-1e9f)});
        Cell &c = b.cells.back();
        ++c.count;
        glm::vec3 ext(radius * in.scale + 0.5f, 0.0f, radius * in.scale + 0.5f);
        c.mn = glm::min(c.mn, in.pos - ext);
        c.mx = glm::max(c.mx, in.pos + ext + glm::vec3(0.0f, height * in.scale + 0.5f, 0.0f));
    }
    b.mesh.setInstances(data, {4, 4}, 4);
    m_instances += static_cast<int>(list.size());
    m_batches.push_back(std::move(b));
}

bool Vegetation::init() {
    if (!m_shader.load("foliage")) return false;
    const FieldLayout &L = layout();
    (void)L;
    // Spread the instances of one kind over a few model variations.
    auto split = [](const std::vector<Instance> &all, int variants) {
        std::vector<std::vector<Instance>> out(variants);
        for (size_t i = 0; i < all.size(); ++i)
            out[static_cast<size_t>(hash01(static_cast<int>(i) * 31 + 5) * variants) % variants].push_back(all[i]);
        return out;
    };

    std::vector<Instance> palms, mango, jack, banana, bamboo;
    int seed = 1000;
    for (const TreeSpot &t : palmTrees()) palms.push_back(make(t.x, t.y, t.z, t.s / 9.0f, seed++, 0.05f));
    for (size_t i = 0; i < leafyTrees().size(); ++i) {
        const TreeSpot &t = leafyTrees()[i];
        Instance in = make(t.x, t.y, t.z, 0.75f * t.s, seed++, 0.025f);
        (i % 3 == 1 ? jack : mango).push_back(in);
    }
    for (const TreeSpot &t : bananaClumps()) banana.push_back(make(t.x, t.y, t.z, t.s, seed++, 0.06f));
    for (const TreeSpot &t : bambooGroves()) bamboo.push_back(make(t.x, t.y, t.z, t.s, seed++, 0.07f));

    auto addAll = [&](FoliageKind k, const std::vector<Instance> &all, int variants, float f0, float f1, bool refl) {
        auto parts = split(all, variants);
        for (int v = 0; v < variants; ++v) addBatch(k, v, parts[v], f0, f1, refl);
    };
    // Tree lines of the distant villages, with a simpler tree model.
    std::vector<TreeSpot> farLeafy, farPalms;
    horizonTrees(farLeafy, farPalms);
    std::vector<Instance> farTrees;
    for (const TreeSpot &t : farLeafy) farTrees.push_back(make(t.x, t.y, t.z, 0.62f * t.s, seed++, 0.02f));
    for (const TreeSpot &t : farPalms) palms.push_back(make(t.x, t.y, t.z, 0.55f * t.s, seed++, 0.04f));
    addBatch(FoliageKind::MangoTree, 5, farTrees, 1e6f, 2e6f, true);

    addAll(FoliageKind::CoconutPalm, palms, 3, 1e6f, 2e6f, true);
    addAll(FoliageKind::MangoTree, mango, 2, 1e6f, 2e6f, true);
    addAll(FoliageKind::JackfruitTree, jack, 2, 1e6f, 2e6f, true);
    addAll(FoliageKind::Banana, banana, 3, 1e6f, 2e6f, true);
    addAll(FoliageKind::Bamboo, bamboo, 2, 1e6f, 2e6f, true);
    addAll(FoliageKind::Reeds, placeReeds(), 2, 70.0f, 95.0f, true);
    addAll(FoliageKind::Hyacinth, placeHyacinth(), 2, 55.0f, 75.0f, false);
    addAll(FoliageKind::Grass, placeGrass(), 4, 38.0f, 55.0f, false);
    return true;
}

void Vegetation::draw(Renderer &renderer, const Frustum &frustum, const World &world, Pass pass) {
    renderer.applyFrameUniforms(m_shader);
    m_shader.set("uTime", world.clock.animTime);
    m_shader.set("uWind", world.weather.wind());
    m_shader.set("uWindDir", glm::normalize(glm::vec2(0.8f, 0.6f)));
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    const glm::vec3 eye = renderer.frame().eye;
    m_drawn = 0;
    for (const Batch &b : m_batches) {
        if (pass == Pass::Reflection && !b.reflect) continue;
        if (pass == Pass::Shadow && b.fadeEnd < 1e5f) continue;      // small plants cast no shadow
        m_shader.set("uFade", glm::vec2(b.fadeStart, b.fadeEnd));
        m_shader.set("uModelHeight", b.height);
        for (const Cell &c : b.cells) {
            if (b.fadeEnd < 1e5f) {
                glm::vec3 q = glm::clamp(eye, c.mn, c.mx);
                if (glm::length(glm::vec2(q.x - eye.x, q.z - eye.z)) > b.fadeEnd) continue;
            }
            if (!frustum.boxVisible(c.mn, c.mx)) continue;
            b.mesh.drawInstancedRange(c.first, c.count);
            m_drawn += c.count;
        }
    }
}

} // namespace dk
