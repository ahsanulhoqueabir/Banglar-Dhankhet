#include "world/Terrain.h"

#include "core/MathUtil.h"
#include "core/Noise.h"
#include "renderer/Renderer.h"
#include "world/FieldLayout.h"
#include "world/GroundTextures.h"

namespace dk {
namespace {

constexpr float NEAR_EXTENT = 160.0f;   // detailed terrain covers +/- this
constexpr float CHUNK_SIZE  = 32.0f;
constexpr float FAR_EXTENT  = 1600.0f;

// Vertex: position (3), normal (3), surface mix (4).
const std::vector<int> TERRAIN_LAYOUT = {3, 3, 4};

void pushVertex(std::vector<float> &v, const glm::vec3 &p, const glm::vec3 &n,
                const glm::vec4 &s) {
    v.insert(v.end(), {p.x, p.y, p.z, n.x, n.y, n.z, s.x, s.y, s.z, s.w});
}

// Height far from the village: the same gentle plain, a little lower so the
// detailed terrain always covers it where they overlap.
float farHeight(float x, float z) {
    return (fbm2(x / 90.0f, z / 90.0f, 3) - 0.5f) * 1.2f - 0.25f;
}

glm::vec3 terrainNormal(float x, float z, float e) {
    const FieldLayout &L = layout();
    float hl = L.terrainHeight(x - e, z), hr = L.terrainHeight(x + e, z);
    float hd = L.terrainHeight(x, z - e), hu = L.terrainHeight(x, z + e);
    return glm::normalize(glm::vec3(hl - hr, 2.0f * e, hd - hu));
}

// Does this chunk contain detail that needs a fine grid?
bool needsDetail(float x0, float z0, float size) {
    const FieldLayout &L = layout();
    glm::vec4 b = L.fieldBounds();
    float x1 = x0 + size, z1 = z0 + size;
    auto overlaps = [&](float ax0, float az0, float ax1, float az1) {
        return x1 > ax0 && x0 < ax1 && z1 > az0 && z0 < az1;
    };
    if (overlaps(b.x - 12.0f, b.y - 8.0f, b.z + 4.0f, b.w + 4.0f)) return true;   // fields, ditch
    if (overlaps(L.canalX(0.0f) - 10.0f, -NEAR_EXTENT, L.canalX(0.0f) + 10.0f, NEAR_EXTENT))
        return true;                                                               // canal
    if (overlaps(L.roadX(0.0f) - 8.0f, -NEAR_EXTENT, L.roadX(0.0f) + 8.0f, NEAR_EXTENT))
        return true;                                                               // road
    glm::vec2 p = L.pondCenter();
    for (const FieldLayout::Mound &m : L.mounds())
        if (overlaps(m.center.x - m.radii.x - 4.0f, m.center.y - m.radii.y - 4.0f,
                     m.center.x + m.radii.x + 4.0f, m.center.y + m.radii.y + 4.0f))
            return true;
    if (overlaps(p.x - 13.0f, p.y - 10.0f, p.x + 13.0f, p.y + 10.0f)) return true;
    return false;
}

} // namespace

bool Terrain::init() {
    if (!m_shader.load("terrain")) return false;
    m_ground.createArray(GROUND_TEX_SIZE, GROUND_TEX_SIZE, generateGroundLayers());
    m_macro.createR8(MACRO_TEX_SIZE, MACRO_TEX_SIZE, generateMacroMap());

    for (float z = -NEAR_EXTENT; z < NEAR_EXTENT; z += CHUNK_SIZE) {
        for (float x = -NEAR_EXTENT; x < NEAR_EXTENT; x += CHUNK_SIZE) {
            Chunk c;
            int cells = needsDetail(x, z, CHUNK_SIZE) ? 64 : 16;   // 0.5 m or 2 m grid
            buildChunk(x, z, CHUNK_SIZE, cells, c);
            m_chunks.push_back(std::move(c));
        }
    }
    buildFarRing();
    buildRidges();
    return true;
}

void Terrain::buildChunk(float x0, float z0, float size, int cells, Chunk &out) {
    const FieldLayout &L = layout();
    const float step = size / cells;
    const int n = cells + 1;
    std::vector<float> v;
    std::vector<uint32_t> idx;
    v.reserve(static_cast<size_t>(n) * n * 10 + 4 * n * 20);
    out.mn = glm::vec3(x0, 1e9f, z0);
    out.mx = glm::vec3(x0 + size, -1e9f, z0 + size);
    for (int j = 0; j < n; ++j) {
        for (int i = 0; i < n; ++i) {
            float x = x0 + i * step, z = z0 + j * step;
            float y = L.terrainHeight(x, z);
            out.mn.y = std::min(out.mn.y, y);
            out.mx.y = std::max(out.mx.y, y);
            pushVertex(v, {x, y, z}, terrainNormal(x, z, std::max(step, 0.25f) * 0.5f),
                       L.surface(x, z));
        }
    }
    for (int j = 0; j < cells; ++j) {
        for (int i = 0; i < cells; ++i) {
            uint32_t a = j * n + i, b = a + 1, c = a + n, d = c + 1;
            idx.insert(idx.end(), {a, c, b, b, c, d});
        }
    }
    // Skirts hang down from the chunk edges to hide gaps next to chunks
    // that use a different grid size.
    auto skirt = [&](int i0, int j0, int di, int dj) {
        for (int k = 0; k < cells; ++k) {
            int ia = i0 + di * k, ja = j0 + dj * k;
            int ib = ia + di, jb = ja + dj;
            uint32_t top0 = ja * n + ia, top1 = jb * n + ib;
            uint32_t base = static_cast<uint32_t>(v.size() / 10);
            for (uint32_t t : {top0, top1}) {
                const float *src = &v[t * 10];
                pushVertex(v, {src[0], src[1] - 1.0f, src[2]}, {src[3], src[4], src[5]},
                           {src[6], src[7], src[8], src[9]});
            }
            idx.insert(idx.end(), {top0, base, top1, top1, base, base + 1});
        }
    };
    skirt(0, 0, 1, 0);
    skirt(0, cells, 1, 0);
    skirt(0, 0, 0, 1);
    skirt(cells, 0, 0, 1);
    out.mn.y -= 1.0f;
    out.mesh.create(v, TERRAIN_LAYOUT, idx);
}

void Terrain::buildFarRing() {
    const int cells = 100;
    const float step = 2.0f * FAR_EXTENT / cells;
    const int n = cells + 1;
    const glm::vec4 grass(1.0f, 0.0f, 0.0f, 0.0f);
    std::vector<float> v;
    std::vector<uint32_t> idx;
    for (int j = 0; j < n; ++j) {
        for (int i = 0; i < n; ++i) {
            float x = -FAR_EXTENT + i * step, z = -FAR_EXTENT + j * step;
            float y = farHeight(x, z);
            // Sink the part under the detailed terrain so it never shows
            // through canals, ponds or paddy plots.
            if (std::fabs(x) < NEAR_EXTENT - 1.0f && std::fabs(z) < NEAR_EXTENT - 1.0f) y -= 4.0f;
            float e = step * 0.5f;
            glm::vec3 nrm = glm::normalize(glm::vec3(farHeight(x - e, z) - farHeight(x + e, z),
                                                     2.0f * e,
                                                     farHeight(x, z - e) - farHeight(x, z + e)));
            pushVertex(v, {x, y, z}, nrm, grass);
        }
    }
    for (int j = 0; j < cells; ++j)
        for (int i = 0; i < cells; ++i) {
            uint32_t a = j * n + i, b = a + 1, c = a + n, d = c + 1;
            idx.insert(idx.end(), {a, c, b, b, c, d});
        }
    m_far.create(v, TERRAIN_LAYOUT, idx);
}

// Each ridge is a long strip with a trapezoid cross-section that sits on the
// terrain: a flat walkable top and sloping grassy sides.
void Terrain::buildRidges() {
    const FieldLayout &L = layout();
    std::vector<float> v;
    std::vector<uint32_t> idx;
    int ridgeId = 0;
    for (const Ridge &r : L.ridges()) {
        glm::vec2 dir = r.b - r.a;
        float len = glm::length(dir);
        if (len < 0.1f) continue;
        dir /= len;
        glm::vec2 side(-dir.y, dir.x);
        // Run past the ends so ridges join neatly at the corners.
        glm::vec2 a = r.a - dir * (r.baseWidth * 0.5f);
        float total = len + r.baseWidth;
        int steps = std::max(2, static_cast<int>(total / 0.5f));
        const float offs[4] = {-r.baseWidth * 0.5f, -r.topWidth * 0.5f,
                               r.topWidth * 0.5f, r.baseWidth * 0.5f};
        const glm::vec4 top = r.walkway ? glm::vec4(0.08f, 0.92f, 0.0f, 0.0f)
                                        : glm::vec4(0.35f, 0.65f, 0.0f, 0.0f);
        const glm::vec4 slope(0.65f, 0.25f, 0.0f, 0.10f);
        uint32_t first = static_cast<uint32_t>(v.size() / 10);
        for (int s = 0; s <= steps; ++s) {
            float t = s * total / steps;
            glm::vec2 c = a + dir * t;
            float bump = (fbm2(c.x * 0.4f + ridgeId, c.y * 0.4f, 2) - 0.5f) * 0.08f;
            float topY = r.height + bump;
            for (int k = 0; k < 4; ++k) {
                glm::vec2 p = c + side * offs[k];
                bool isTop = (k == 1 || k == 2);
                float ground = L.terrainHeight(p.x, p.y);
                float y = isTop ? std::max(topY, ground + 0.05f) : ground - 0.05f;
                glm::vec3 n = isTop ? glm::vec3(0.0f, 1.0f, 0.0f)
                                    : glm::normalize(glm::vec3(side.x * (k == 0 ? -1.0f : 1.0f), 1.2f,
                                                               side.y * (k == 0 ? -1.0f : 1.0f)));
                pushVertex(v, {p.x, y, p.y}, n, isTop ? top : slope);
            }
        }
        for (int s = 0; s < steps; ++s) {
            uint32_t r0 = first + s * 4, r1 = r0 + 4;
            for (uint32_t k = 0; k < 3; ++k)
                idx.insert(idx.end(), {r0 + k, r1 + k, r0 + k + 1, r0 + k + 1, r1 + k, r1 + k + 1});
        }
        ++ridgeId;
    }
    m_ridges.create(v, TERRAIN_LAYOUT, idx);
}

void Terrain::draw(Renderer &renderer, const Frustum &frustum, float wetness) {
    renderer.applyFrameUniforms(m_shader);
    m_shader.set("uGround", 0);
    m_shader.set("uMacro", 1);
    m_shader.set("uWetness", wetness);
    m_ground.bind(0);
    m_macro.bind(1);
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);

    m_trisDrawn = 0;
    m_far.draw();
    m_trisDrawn += m_far.triangleCount();
    for (const Chunk &c : m_chunks) {
        if (!frustum.boxVisible(c.mn, c.mx)) continue;
        c.mesh.draw();
        m_trisDrawn += c.mesh.triangleCount();
    }
    m_ridges.draw();
    m_trisDrawn += m_ridges.triangleCount();
    glActiveTexture(GL_TEXTURE0);
}

} // namespace dk
