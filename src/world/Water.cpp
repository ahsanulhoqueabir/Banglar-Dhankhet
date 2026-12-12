#include "world/Water.h"

#include "core/MathUtil.h"
#include "renderer/Renderer.h"
#include "world/FieldLayout.h"

namespace dk {
namespace {

enum Kind { PADDY = 0, CANAL = 1, POND = 2 };

struct Builder {
    std::vector<float> v;
    std::vector<uint32_t> idx;
    uint32_t vertex(float x, float y, float z, float kind, float offset) {
        v.insert(v.end(), {x, y, z, kind, offset});
        return static_cast<uint32_t>(v.size() / 5 - 1);
    }
    // A strip of water following a centre line given by a function.
    template <typename F>
    void strip(F centre, float t0, float t1, float halfWidth, float y, bool alongZ) {
        const int steps = static_cast<int>((t1 - t0) / 1.0f);
        for (int s = 0; s <= steps; ++s) {
            float t = t0 + (t1 - t0) * s / steps;
            float c = centre(t);
            uint32_t a, b;
            if (alongZ) {
                a = vertex(c - halfWidth, y, t, CANAL, 0.0f);
                b = vertex(c + halfWidth, y, t, CANAL, 0.0f);
            } else {
                a = vertex(t, y, c - halfWidth, CANAL, 0.0f);
                b = vertex(t, y, c + halfWidth, CANAL, 0.0f);
            }
            if (s > 0) idx.insert(idx.end(), {a - 2, a, a - 1, a - 1, a, b});
        }
    }
};

} // namespace

bool Water::init() {
    if (!m_shader.load("water")) return false;
    const FieldLayout &L = layout();
    Builder b;

    // Shallow standing water in every paddy plot.
    for (const Plot &p : L.plots()) {
        if (p.type == PlotType::Fallow) continue; // left dry this season
        float y = p.floorY + 0.07f;
        float offset = (p.type == PlotType::Seedbed) ? -5.0f : p.growthOffset;
        uint32_t first = static_cast<uint32_t>(b.v.size() / 5);
        for (const glm::vec2 &c : p.corners) b.vertex(c.x, y, c.y, PADDY, offset);
        b.idx.insert(b.idx.end(), {first, first + 1, first + 2, first, first + 2, first + 3});
    }
    // Canal (north-south) and drainage ditch (east-west, into the canal).
    b.strip([&](float z) { return L.canalX(z); }, -160.0f, 160.0f, 2.3f, L.canalWaterY(), true);
    glm::vec4 fb = L.fieldBounds();
    b.strip([&](float x) { return L.ditchZ(x); }, L.canalX(L.ditchZ(fb.x)), fb.z + 2.0f, 1.1f,
            -0.38f, false);

    // Pond: an ellipse slightly larger than the basin; the banks hide the edge.
    glm::vec2 c = L.pondCenter(), r = L.pondRadii() * 1.12f;
    // For the pond, the second value is the depth (1 in the middle, 0 at the edge).
    uint32_t centre = b.vertex(c.x, L.pondWaterY(), c.y, POND, 1.0f);
    const int SEG = 48;
    for (int i = 0; i <= SEG; ++i) {
        float a = i * 2.0f * PI / SEG;
        uint32_t k = b.vertex(c.x + std::cos(a) * r.x, L.pondWaterY(), c.y + std::sin(a) * r.y,
                              POND, 0.0f);
        if (i > 0) b.idx.insert(b.idx.end(), {centre, k, k - 1});
    }
    m_mesh.create(b.v, {3, 2}, b.idx);
    return true;
}

void Water::draw(Renderer &renderer, const World &world, unsigned int reflection, int width,
                 int height) {
    const Environment &e = world.env;
    renderer.applyFrameUniforms(m_shader);
    m_shader.set("uReflection", 0);
    m_shader.set("uHasReflection", reflection ? 1 : 0);
    m_shader.set("uViewport", glm::vec2(static_cast<float>(width), static_cast<float>(height)));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, reflection);
    m_shader.set("uTime", world.clock.animTime);
    m_shader.set("uGrowth", world.crop.growth);
    m_shader.set("uRain", world.weather.rain);
    m_shader.set("uSkyHorizon", glm::vec3(e.horizon[0], e.horizon[1], e.horizon[2]));
    m_shader.set("uSkyZenith", glm::vec3(e.zenith[0], e.zenith[1], e.zenith[2]));
    m_shader.set("uSunStrength", e.strength * (1.0f - e.night));
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    m_mesh.draw();
    glDepthMask(GL_TRUE);
    glBindTexture(GL_TEXTURE_2D, 0);
}

} // namespace dk
