#include "world/RiceField.h"

#include "core/MathUtil.h"
#include "core/Noise.h"
#include "renderer/Renderer.h"
#include "world/FieldLayout.h"

namespace dk {

// One clump: nine arching leaf blades and three grain strands, unit height.
void RiceField::buildClumpMesh(std::vector<float> &v, std::vector<uint32_t> &idx) {
    auto vert = [&](const glm::vec3 &p, const glm::vec3 &n, float h, float grain) {
        v.insert(v.end(), {p.x, p.y, p.z, n.x, n.y, n.z, h, grain});
        return static_cast<uint32_t>(v.size() / 8 - 1);
    };
    const int BLADES = 9;
    for (int k = 0; k < BLADES; ++k) {
        float th = k * 2.0f * PI / BLADES + (hash01(k + 40) - 0.5f) * 0.6f;
        float lean = 0.08f + 0.14f * hash01(k + 50);
        float tipY = 0.88f + 0.12f * hash01(k + 60);
        glm::vec3 out(std::cos(th), 0.0f, std::sin(th));
        glm::vec3 across(-out.z, 0.0f, out.x);
        glm::vec3 n = glm::normalize(out + glm::vec3(0.0f, 0.4f, 0.0f));
        uint32_t prevL = 0, prevR = 0;
        const float ts[3] = {0.0f, 0.55f, 1.0f};
        for (int s = 0; s < 3; ++s) {
            float t = ts[s];
            glm::vec3 c = out * (0.02f + lean * std::pow(t, 1.6f));
            c.y = tipY * t - 0.06f * t * t * t;
            float w = 0.030f * (1.0f - 0.80f * t);
            uint32_t l = vert(c - across * w, n, t, 0.0f);
            uint32_t r = vert(c + across * w, n, t, 0.0f);
            if (s > 0) idx.insert(idx.end(), {prevL, prevR, l, l, prevR, r});
            prevL = l; prevR = r;
        }
    }
    for (int k = 0; k < 3; ++k) {
        float ph = k * 2.0f * PI / 3.0f + 0.5f;
        glm::vec3 out(std::cos(ph), 0.0f, std::sin(ph));
        glm::vec3 across(-out.z, 0.0f, out.x);
        glm::vec3 n(0.0f, 1.0f, 0.0f);
        uint32_t prevL = 0, prevR = 0;
        for (int s = 0; s < 3; ++s) {
            float t = s / 2.0f;
            glm::vec3 c = out * (0.07f * t);
            c.y = 0.92f + 0.14f * t;
            float w = 0.016f * (1.0f - 0.5f * t);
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
    buildClumpMesh(v, idx);
    m_mesh.create(v, {3, 3, 2}, idx);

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
    m_mesh.setInstances(inst, {4, 4}, 3);
    return true;
}

void RiceField::draw(Renderer &renderer, const World &world) {
    renderer.applyFrameUniforms(m_shader);
    m_shader.set("uTime", world.clock.animTime);
    m_shader.set("uGrowth", world.crop.growth);
    m_shader.set("uWind", 0.2f + 0.8f * world.weather.rain);
    m_shader.set("uWindDir", glm::normalize(glm::vec2(0.8f, 0.6f)));
    glDisable(GL_BLEND);
    m_mesh.drawInstanced();
}

} // namespace dk
