#include "world/FieldLayout.h"

#include "core/MathUtil.h"
#include "core/Noise.h"

#include <cfloat>

namespace dk {
namespace {

float cross2(const glm::vec2 &a, const glm::vec2 &b) { return a.x * b.y - a.y * b.x; }

float segmentDistance(const glm::vec2 &p, const glm::vec2 &a, const glm::vec2 &b) {
    glm::vec2 ab = b - a;
    float t = clampf(glm::dot(p - a, ab) / std::max(glm::dot(ab, ab), 1e-6f), 0.0f, 1.0f);
    return glm::length(p - (a + ab * t));
}

// Point where line x = xl.x + xl.y * z meets line z = zl.x + zl.y * x.
glm::vec2 intersect(const glm::vec2 &xl, const glm::vec2 &zl) {
    float z = (zl.x + zl.y * xl.x) / (1.0f - zl.y * xl.y);
    return {xl.x + xl.y * z, z};
}

} // namespace

const FieldLayout &layout() {
    static FieldLayout instance;
    return instance;
}

FieldLayout::FieldLayout() {
    buildGrid();
    // The farmer's homestead and four neighbours, all east of the village road.
    m_mounds = {{{76.0f, 4.0f}, {18.0f, 14.0f}},
                {{82.0f, -38.0f}, {14.0f, 11.0f}},
                {{112.0f, 18.0f}, {13.0f, 10.0f}},
                {{84.0f, 66.0f}, {14.0f, 11.0f}},
                {{114.0f, -30.0f}, {13.0f, 10.0f}}};
}

void FieldLayout::buildGrid() {
    // Base grid: 6 columns of about 16 m and 7 rows of about 12 m.
    const float xs[7] = {-50.0f, -34.0f, -18.0f, -2.0f, 14.0f, 30.0f, 46.0f};
    const float zs[8] = {-44.0f, -32.0f, -20.0f, -8.0f, 4.0f, 16.0f, 28.0f, 40.0f};
    for (int i = 0; i < 7; ++i) {
        bool edge = (i == 0 || i == 6);
        float jitter = edge ? 0.0f : (hash01(i * 31 + 7) - 0.5f) * 5.0f;
        float slope  = (hash01(i * 17 + 3) - 0.5f) * (edge ? 0.04f : 0.12f);
        m_xLines.push_back({xs[i] + jitter, slope});
    }
    for (int j = 0; j < 8; ++j) {
        bool edge = (j == 0 || j == 7);
        float jitter = edge ? 0.0f : (hash01(j * 29 + 11) - 0.5f) * 4.0f;
        float slope  = (hash01(j * 13 + 5) - 0.5f) * (edge ? 0.04f : 0.10f);
        if (j == m_walkwayLine) { jitter = 0.0f; slope = 0.025f; }
        m_zLines.push_back({zs[j] + jitter, slope});
    }
    m_bounds = {xs[0], zs[0], xs[6], zs[7]};

    // Plots, row by row. Some neighbours in a row are merged into one plot.
    for (int j = 0; j < 7; ++j) {
        int i = 0;
        while (i < 6) {
            int span = 1;
            if (i < 5 && hash01(j * 101 + i * 7 + 1) < 0.28f) span = 2;
            Plot p;
            p.corners[0] = intersect(m_xLines[i], m_zLines[j + 1]);
            p.corners[1] = intersect(m_xLines[i + span], m_zLines[j + 1]);
            p.corners[2] = intersect(m_xLines[i + span], m_zLines[j]);
            p.corners[3] = intersect(m_xLines[i], m_zLines[j]);
            p.center = (p.corners[0] + p.corners[1] + p.corners[2] + p.corners[3]) * 0.25f;
            // Rows run along the plot's longer side.
            glm::vec2 e0 = p.corners[1] - p.corners[0];
            glm::vec2 e1 = p.corners[3] - p.corners[0];
            glm::vec2 u = glm::length(e0) >= glm::length(e1) ? e0 : e1;
            p.axisU = glm::normalize(u);
            p.axisV = glm::vec2(-p.axisU.y, p.axisU.x);
            for (const glm::vec2 &c : p.corners) {
                glm::vec2 d = c - p.center;
                p.halfU = std::max(p.halfU, std::fabs(glm::dot(d, p.axisU)));
                p.halfV = std::max(p.halfV, std::fabs(glm::dot(d, p.axisV)));
            }
            int id = static_cast<int>(m_plots.size());
            p.floorY = -0.18f + (hash01(id * 53 + 9) - 0.5f) * 0.10f;
            p.growthOffset = (hash01(id * 71 + 2) - 0.5f) * 0.5f;
            float r = hash01(id * 97 + 13);
            if (r < 0.08f) p.type = PlotType::Fallow;
            m_plots.push_back(p);

            // Ridge on the west side of this plot (the east side of the
            // previous one); the field edge gets its own ridge too.
            Ridge west;
            west.a = p.corners[3]; west.b = p.corners[0];
            m_ridges.push_back(west);
            i += span;
            if (i == 6) {
                Ridge east;
                east.a = p.corners[2]; east.b = p.corners[1];
                m_ridges.push_back(east);
            }
        }
    }
    // Two seedbeds in the plots nearest the homestead.
    int seedbeds = 0;
    for (int k = static_cast<int>(m_plots.size()) - 1; k >= 0 && seedbeds < 2; --k) {
        Plot &p = m_plots[k];
        if (p.center.x > 25.0f && p.center.y > -10.0f && p.center.y < 20.0f &&
            p.type == PlotType::Rice) {
            p.type = PlotType::Seedbed;
            ++seedbeds;
        }
    }
    // Ridges along every row line; the walkway line is wider and higher and
    // carries on east to the village road.
    for (int j = 0; j < 8; ++j) {
        Ridge r;
        r.a = intersect(m_xLines[0], m_zLines[j]);
        r.b = intersect(m_xLines[6], m_zLines[j]);
        if (j == m_walkwayLine) {
            r.walkway = true;
            r.topWidth = 1.5f; r.baseWidth = 2.6f; r.height = 0.38f;
            r.a.x = canalX(r.a.y) + 2.6f;
            r.a.y = walkwayZ(r.a.x);
            r.b.x = roadX(r.b.y) - 1.0f;
            r.b.y = walkwayZ(r.b.x);
        }
        m_ridges.push_back(r);
    }
}

float FieldLayout::canalX(float z) const { return -56.0f + 3.0f * std::sin(z / 40.0f); }
float FieldLayout::roadX(float z) const { return 58.0f + 2.0f * std::sin(z / 50.0f + 1.0f); }
float FieldLayout::walkwayZ(float x) const {
    const glm::vec2 &l = m_zLines[m_walkwayLine];
    return l.x + l.y * x;
}
float FieldLayout::ditchZ(float x) const {
    const glm::vec2 &l = m_zLines[0];
    return l.x + l.y * x - 3.0f;
}

float FieldLayout::homesteadDistance(float x, float z) const {
    float best = 1e9f;
    for (const Mound &m : m_mounds) {
        float dx = (x - m.center.x) / m.radii.x, dz = (z - m.center.y) / m.radii.y;
        best = std::min(best, std::sqrt(dx * dx + dz * dz));
    }
    return best;
}

float FieldLayout::pondDistance(float x, float z) const {
    glm::vec2 c = pondCenter(), r = pondRadii();
    float dx = (x - c.x) / r.x, dz = (z - c.y) / r.y;
    return std::sqrt(dx * dx + dz * dz);
}

int FieldLayout::plotAt(float x, float z) const {
    const glm::vec4 &b = m_bounds;
    if (x < b.x - 1.0f || x > b.z + 1.0f || z < b.y - 3.0f || z > b.w + 3.0f) return -1;
    glm::vec2 p(x, z);
    for (size_t k = 0; k < m_plots.size(); ++k) {
        const Plot &pl = m_plots[k];
        bool pos = false, neg = false;
        for (int e = 0; e < 4; ++e) {
            const glm::vec2 &a = pl.corners[e], &c = pl.corners[(e + 1) % 4];
            float cr = cross2(c - a, p - a);
            if (cr > 0.0f) pos = true;
            if (cr < 0.0f) neg = true;
        }
        if (!(pos && neg)) return static_cast<int>(k);
    }
    return -1;
}

float FieldLayout::insideDistance(const Plot &pl, float x, float z) const {
    glm::vec2 p(x, z);
    float d = FLT_MAX;
    for (int e = 0; e < 4; ++e)
        d = std::min(d, segmentDistance(p, pl.corners[e], pl.corners[(e + 1) % 4]));
    return d;
}

float FieldLayout::terrainHeight(float x, float z) const {
    // Gentle undulation of the delta plain, almost flat inside the fields.
    const glm::vec4 &b = m_bounds;
    float outside = std::max(std::max(b.x - x, x - b.z), std::max(b.y - z, z - b.w));
    float atten = 0.12f + 0.88f * smooth01(outside / 25.0f);
    float h = (fbm2(x / 90.0f, z / 90.0f, 3) - 0.5f) * 1.2f * atten;

    // Paddy plots are sunk below the ridges; the edge slope hides under them.
    int k = plotAt(x, z);
    if (k >= 0) {
        const Plot &pl = m_plots[k];
        float d = insideDistance(pl, x, z);
        h = lerpf(h, pl.floorY, smooth01((d - 0.1f) / 0.6f));
    }

    // Raised village road.
    float dr = std::fabs(x - roadX(z));
    h = std::max(h, lerpf(0.35f, h, smooth01((dr - 1.8f) / 1.8f)));

    // Raised earth mound of the homestead (safe from floods).
    float e = homesteadDistance(x, z);
    h = lerpf(std::max(h, homesteadHeight()), h, smooth01((e - 0.78f) / 0.3f));

    // Irrigation canal with low banks.
    float dc = std::fabs(x - canalX(z));
    h += 0.22f * std::exp(-((dc - 3.4f) * (dc - 3.4f)) / 0.8f);
    h = lerpf(-1.0f, h, smooth01((dc - 1.3f) / 1.4f));

    // Drainage ditch along the north edge of the fields, running to the canal.
    if (x > canalX(z) && x < b.z + 2.0f) {
        float dd = std::fabs(z - ditchZ(x));
        h = lerpf(-0.6f, h, smooth01((dd - 0.5f) / 0.9f));
    }

    // Village pond.
    float ep = pondDistance(x, z);
    h = lerpf(-1.6f, h, smooth01((ep - 0.82f) / 0.32f));
    return h;
}

float FieldLayout::ridgeHeight(float x, float z) const {
    glm::vec2 p(x, z);
    float best = -FLT_MAX;
    for (const Ridge &r : m_ridges) {
        float d = segmentDistance(p, r.a, r.b);
        float half = r.baseWidth * 0.5f;
        if (d > half) continue;
        float top = r.topWidth * 0.5f;
        float t = (d <= top) ? 1.0f : 1.0f - (d - top) / (half - top);
        best = std::max(best, lerpf(-0.2f, r.height, t));
    }
    return best;
}

float FieldLayout::groundHeight(float x, float z) const {
    return std::max(terrainHeight(x, z), ridgeHeight(x, z));
}

glm::vec4 FieldLayout::surface(float x, float z) const {
    // grass, dry soil, wet mud, wet bank
    float patch = fbm2(x / 7.0f + 13.0f, z / 7.0f - 4.0f, 3);
    glm::vec4 w(1.0f, 0.0f, 0.0f, 0.0f);
    float worn = smooth01((patch - 0.58f) / 0.12f) * 0.6f;
    w = glm::vec4(1.0f - worn, worn, 0.0f, 0.0f);

    int k = plotAt(x, z);
    if (k >= 0) {
        const Plot &pl = m_plots[k];
        float d = insideDistance(pl, x, z);
        float in = smooth01((d - 0.2f) / 0.5f);
        glm::vec4 floor = (pl.type == PlotType::Fallow) ? glm::vec4(0.0f, 0.35f, 0.65f, 0.0f)
                                                        : glm::vec4(0.0f, 0.0f, 1.0f, 0.0f);
        w = glm::mix(w, floor, in);
    }
    float dr = std::fabs(x - roadX(z));
    w = glm::mix(w, glm::vec4(0.1f, 0.9f, 0.0f, 0.0f), 1.0f - smooth01((dr - 1.2f) / 1.4f));

    float e = homesteadDistance(x, z);
    w = glm::mix(w, glm::vec4(0.15f, 0.85f, 0.0f, 0.0f), 1.0f - smooth01((e - 0.35f) / 0.25f));

    float dc = std::fabs(x - canalX(z));
    w = glm::mix(w, glm::vec4(0.15f, 0.0f, 0.0f, 0.85f), 1.0f - smooth01((dc - 1.6f) / 1.6f));
    float ep = pondDistance(x, z);
    w = glm::mix(w, glm::vec4(0.2f, 0.0f, 0.0f, 0.8f), 1.0f - smooth01((ep - 0.95f) / 0.3f));
    if (x > canalX(z) && x < m_bounds.z + 2.0f) {
        float dd = std::fabs(z - ditchZ(x));
        w = glm::mix(w, glm::vec4(0.2f, 0.0f, 0.0f, 0.8f), 1.0f - smooth01((dd - 0.6f) / 1.0f));
    }
    float sum = w.x + w.y + w.z + w.w;
    return w / std::max(sum, 1e-4f);
}

} // namespace dk
