#include "world/RiceField.h"

#include "core/MathUtil.h"
#include "core/Noise.h"
#include "renderer/Renderer.h"
#include "world/FieldLayout.h"

#include <algorithm>
#include <cmath>

namespace dk {

namespace {
constexpr float CELL = 16.0f;
constexpr float LOD_DISTANCE = 38.0f;   // beyond this, the simpler clump is drawn
} // namespace

// One clump, unit height: arching leaf blades and grain strands. The full
// model has nine blades and three strands; the distant one has five wider
// blades with fewer segments and two strands.
void RiceField::buildClumpMesh(std::vector<float> &v, std::vector<uint32_t> &idx, bool lod) {
    auto vert = [&](const glm::vec3 &p, const glm::vec3 &n, float h, float grain) {
        v.insert(v.end(), {p.x, p.y, p.z, n.x, n.y, n.z, h, grain});
        return static_cast<uint32_t>(v.size() / 8 - 1);
    };
    const int BLADES = lod ? 5 : 9;
    const float WIDEN = lod ? 1.7f : 1.0f;
    for (int k = 0; k < BLADES; ++k) {
        float th = k * 2.0f * PI / BLADES + (hash01(k + 40) - 0.5f) * 0.6f;
        float lean = 0.08f + 0.14f * hash01(k + 50);
        float tipY = 0.88f + 0.12f * hash01(k + 60);
        glm::vec3 out(std::cos(th), 0.0f, std::sin(th));
        glm::vec3 across(-out.z, 0.0f, out.x);
        glm::vec3 n = glm::normalize(out + glm::vec3(0.0f, 0.4f, 0.0f));
        uint32_t prevL = 0, prevR = 0;
        const float ts[3] = {0.0f, 0.55f, 1.0f};
        const int segs = lod ? 2 : 3;
        for (int s = 0; s < segs; ++s) {
            float t = lod ? (s == 0 ? 0.0f : 1.0f) : ts[s];
            glm::vec3 c = out * (0.02f + lean * std::pow(t, 1.6f));
            c.y = tipY * t - 0.06f * t * t * t;
            float w = 0.030f * WIDEN * (1.0f - 0.80f * t);
            uint32_t l = vert(c - across * w, n, t, 0.0f);
            uint32_t r = vert(c + across * w, n, t, 0.0f);
            if (s > 0) idx.insert(idx.end(), {prevL, prevR, l, l, prevR, r});
            prevL = l; prevR = r;
        }
    }
    const int STRANDS = lod ? 2 : 3;
    for (int k = 0; k < STRANDS; ++k) {
        float ph = k * 2.0f * PI / STRANDS + 0.5f;
        glm::vec3 out(std::cos(ph), 0.0f, std::sin(ph));
        glm::vec3 across(-out.z, 0.0f, out.x);
        glm::vec3 n(0.0f, 1.0f, 0.0f);
        uint32_t prevL = 0, prevR = 0;
        for (int s = 0; s < 3; ++s) {
            float t = s / 2.0f;
            glm::vec3 c = out * (0.07f * t);
            c.y = 0.92f + 0.14f * t;
            float w = 0.016f * WIDEN * (1.0f - 0.5f * t);
            float h = 1.0f - t;                  // droop is strongest at the tip
            uint32_t l = vert(c - across * w, n, h, 1.0f);
            uint32_t r = vert(c + across * w, n, h, 1.0f);
            if (s > 0) idx.insert(idx.end(), {prevL, prevR, l, l, prevR, r});
            prevL = l; prevR = r;
        }
    }
}

bool RiceField::init() {
    if (!m_shader.load("rice")) return false;
    std::vector<float> v;
    std::vector<uint32_t> idx;
    buildClumpMesh(v, idx, false);
    m_mesh.create(v, {3, 3, 2}, idx);
    v.clear();
    idx.clear();
    buildClumpMesh(v, idx, true);
    m_lod.create(v, {3, 3, 2}, idx);

    const FieldLayout &L = layout();
    std::vector<float> inst;
    int n = 0;
    for (size_t k = 0; k < L.plots().size(); ++k) {
        const Plot &p = L.plots()[k];
        if (p.type == PlotType::Fallow) continue;
        const bool seedbed = (p.type == PlotType::Seedbed);
        const float rowGap = seedbed ? 0.17f : 0.38f;    // between rows
        const float plantGap = seedbed ? 0.15f : 0.34f;  // along a row
        const float margin = 0.55f;                      // keep clear of ridges
        int row = 0;
        for (float vv = -p.halfV; vv <= p.halfV; vv += rowGap, ++row) {
            float wobble = (fbm2(row * 0.3f, k * 3.1f, 2) - 0.5f) * 0.3f;
            for (float uu = -p.halfU; uu <= p.halfU; uu += plantGap) {
                ++n;
                float jx = (hash01(n * 3 + 1) - 0.5f) * 0.08f;
                float jz = (hash01(n * 3 + 2) - 0.5f) * 0.08f;
                glm::vec2 pos = p.center + p.axisU * (uu + jx)
                              + p.axisV * (vv + jz + wobble * std::sin(uu * 0.2f));
                if (L.insideDistance(p, pos.x, pos.y) < margin || L.plotAt(pos.x, pos.y) != static_cast<int>(k))
                    continue;
                // Gaps where a few plants failed, and patchy height and colour.
                if (!seedbed && hash01(n * 7 + 5) < 0.03f) continue;
                float patch = fbm2(pos.x / 6.0f, pos.y / 6.0f, 3);
                float hs = seedbed ? 0.62f + 0.12f * hash01(n)
                                   : 0.85f + 0.22f * patch + 0.10f * (hash01(n * 5) - 0.5f);
                float shade = 0.86f + 0.22f * fbm2(pos.x / 3.0f + 7.0f, pos.y / 3.0f, 2)
                              + 0.06f * (hash01(n * 11) - 0.5f);
                float offset = seedbed ? -5.0f
                                       : p.growthOffset + 0.08f * (patch - 0.5f);
                inst.insert(inst.end(), {pos.x, p.floorY, pos.y, hash01(n * 13) * 2.0f * PI,
                                         hs, shade, offset, hash01(n * 17) * 6.28f});
            }
        }
    }
    // Sort the clumps into 16 m cells: each cell is one range of instances,
    // drawn with the full or the simple model depending on distance.
    const size_t N = inst.size() / 8;
    auto cellOf = [&](size_t i) {
        int cx = static_cast<int>(std::floor(inst[i * 8] / CELL));
        int cz = static_cast<int>(std::floor(inst[i * 8 + 2] / CELL));
        return (cz + 1000) * 2000 + (cx + 1000);
    };
    std::vector<size_t> order(N);
    for (size_t i = 0; i < N; ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return cellOf(a) < cellOf(b); });
    std::vector<float> sorted;
    sorted.reserve(inst.size());
    m_cells.clear();
    for (size_t j = 0; j < N; ++j) {
        size_t i = order[j];
        sorted.insert(sorted.end(), inst.begin() + i * 8, inst.begin() + i * 8 + 8);
        if (m_cells.empty() || cellOf(order[m_cells.back().first]) != cellOf(i))
            m_cells.push_back({static_cast<int>(j), 0, glm::vec3(1e9f), glm::vec3(-1e9f)});
        Cell &c = m_cells.back();
        ++c.count;
        glm::vec3 p(inst[i * 8], inst[i * 8 + 1], inst[i * 8 + 2]);
        c.mn = glm::min(c.mn, p - glm::vec3(0.4f, 0.1f, 0.4f));
        c.mx = glm::max(c.mx, p + glm::vec3(0.4f, 1.4f, 0.4f));
    }
    m_mesh.setInstances(sorted, {4, 4}, 3);
    m_lod.setInstances(sorted, {4, 4}, 3);
    return true;
}

void RiceField::draw(Renderer &renderer, const Frustum &frustum, const World &world) {
    renderer.applyFrameUniforms(m_shader);
    m_shader.set("uTime", world.clock.animTime);
    m_shader.set("uGrowth", world.crop.growth);
    m_shader.set("uWind", 0.2f + 0.8f * world.weather.wind());
    m_shader.set("uWindDir", glm::normalize(glm::vec2(0.8f, 0.6f)));
    glDisable(GL_BLEND);
    const glm::vec3 eye = renderer.frame().eye;
    m_drawn = 0;
    for (const Cell &c : m_cells) {
        if (!frustum.boxVisible(c.mn, c.mx)) continue;
        glm::vec3 q = glm::clamp(eye, c.mn, c.mx);
        bool near = glm::length(q - eye) < LOD_DISTANCE;
        (near ? m_mesh : m_lod).drawInstancedRange(c.first, c.count);
        m_drawn += c.count * (near ? m_mesh : m_lod).triangleCount();
    }
}

} // namespace dk
