#include "world/FoliageMeshes.h"

#include "core/MathUtil.h"

#include <cmath>

namespace dk {
namespace {

constexpr glm::vec3 UP(0.0f, 1.0f, 0.0f);

// Deterministic random numbers for a model: r(k) is in [0, 1).
struct Dice {
    int seed;
    float operator()(int k) const { return hash01(seed * 7919 + k * 104729 + 17); }
    float range(int k, float a, float b) const { return a + (b - a) * (*this)(k); }
};

glm::vec3 sideOf(glm::vec3 t) {
    glm::vec3 s = glm::cross(t, UP);
    float l = glm::length(s);
    return l > 1e-4f ? s / l : glm::vec3(1.0f, 0.0f, 0.0f);
}

glm::vec3 horiz(float angle) { return {std::cos(angle), 0.0f, std::sin(angle)}; }

// A thin leaf shaped like a kite from 'base' towards 'tip'.
void kiteLeaf(FoliageMesh &m, glm::vec3 base, glm::vec3 tip, glm::vec3 across, float width,
              glm::vec3 col, float sway, float flutterBase) {
    glm::vec3 mid = base + (tip - base) * 0.42f;
    glm::vec3 l = mid - across * width, r = mid + across * width;
    glm::vec3 sw(sway), fl(flutterBase, flutterBase + 0.3f, flutterBase + 0.6f);
    m.flatTri(base, r, tip, col, sw, glm::vec3(fl.x, fl.y, fl.z));
    m.flatTri(base, tip, l, col * 0.94f, sw, glm::vec3(fl.x, fl.z, fl.y));
}

// --- Coconut palm (reference height 9 m) --------------------------------------
FoliageMesh coconutPalm(int variant) {
    FoliageMesh m;
    Dice d{variant + 11};
    const float H = 9.0f;
    const float lean = 0.7f + 0.9f * variant + d(1) * 0.4f;
    const int RINGS = 22;
    std::vector<glm::vec3> path, col;
    std::vector<float> rad;
    for (int i = 0; i < RINGS; ++i) {
        float t = static_cast<float>(i) / (RINGS - 1);
        path.push_back({lean * t * t, H * t, 0.25f * std::sin(t * 3.0f + variant)});
        rad.push_back(0.14f + 0.07f * (1.0f - t) + 0.13f * std::exp(-t * 18.0f));
        float band = (i % 2) ? 0.86f : 1.0f;                 // growth rings
        col.push_back(glm::vec3(0.47f, 0.42f, 0.34f) * band * (0.9f + 0.2f * t));
    }
    m.tube(path, rad, col, 7, 0.0f, 0.85f);
    glm::vec3 top = path.back();

    m.blob(top + glm::vec3(0.0f, -0.15f, 0.0f), glm::vec3(0.34f, 0.3f, 0.34f),
           glm::vec3(0.36f, 0.31f, 0.18f), 3 + variant, 0.9f, 0.0f, 0.15f);
    for (int k = 0; k < 7; ++k) {                           // coconuts under the crown
        float a = k * 0.9f + d(k + 20);
        glm::vec3 c = top + horiz(a) * 0.28f + glm::vec3(0.0f, -0.42f - 0.12f * d(k + 30), 0.0f);
        glm::vec3 nut = (k % 3 == 0) ? glm::vec3(0.45f, 0.34f, 0.16f) : glm::vec3(0.36f, 0.46f, 0.14f);
        m.blob(c, glm::vec3(0.14f), nut, 50 + k, 0.9f, 0.0f, 0.1f);
    }

    const int FRONDS = 16;
    for (int f = 0; f < FRONDS; ++f) {
        float k = static_cast<float>(f) / (FRONDS - 1);      // 0 newest .. 1 oldest
        float az = f * 2.39996f + d(f + 40) * 0.4f;          // golden angle spiral
        glm::vec3 dir = horiz(az);
        float L = 3.3f + 0.9f * d(f + 60) - 0.4f * k * k;
        float rise = lerpf(1.0f, -0.05f, k);                 // initial angle (radians)
        float droop = 0.32f + 0.5f * k;
        auto P = [&](float s) {
            return top + dir * (L * s * std::cos(rise)) + UP * (L * (s * std::sin(rise) - droop * s * s));
        };
        glm::vec3 green = glm::vec3(0.20f, 0.46f, 0.15f) * (0.85f + 0.3f * d(f + 80));
        glm::vec3 old(0.56f, 0.48f, 0.22f);
        glm::vec3 c = (k > 0.88f) ? old : glm::mix(green, glm::vec3(0.36f, 0.48f, 0.17f), k * 0.6f);

        // Rachis (mid-rib).
        std::vector<glm::vec3> rp, rc;
        std::vector<float> rr;
        for (int i = 0; i <= 8; ++i) {
            float s = i / 8.0f;
            rp.push_back(P(s));
            rr.push_back(0.045f * (1.0f - s) + 0.008f);
            rc.push_back(glm::vec3(0.55f, 0.55f, 0.28f));
        }
        m.tube(rp, rr, rc, 3, 1.0f, 1.0f);
        // Leaflets in pairs, longest in the middle, hanging down in a V.
        const int LEAFLETS = 15;
        for (int j = 1; j <= LEAFLETS; ++j) {
            float s = j / (LEAFLETS + 1.0f);
            glm::vec3 b = P(s);
            glm::vec3 t = glm::normalize(P(s + 0.02f) - b);
            glm::vec3 side = sideOf(t);
            float ll = 0.18f + 0.75f * std::sin(PI * std::min(1.0f, s * 1.05f));
            for (int sgn = -1; sgn <= 1; sgn += 2) {
                glm::vec3 ld = glm::normalize(side * static_cast<float>(sgn) + t * 0.45f -
                                              UP * (0.45f + 0.35f * k));
                kiteLeaf(m, b, b + ld * ll, t, 0.055f, c * (0.92f + 0.12f * d(j * 3 + sgn + f * 50)),
                         1.0f, s * 0.7f);
            }
        }
    }
    return m;
}

// --- Broad-leaved fruit trees ---------------------------------------------------
void branch(FoliageMesh &m, glm::vec3 a, glm::vec3 b, float r0, float r1, glm::vec3 col, float sway) {
    std::vector<glm::vec3> p, c;
    std::vector<float> r;
    for (int i = 0; i <= 4; ++i) {
        float t = i / 4.0f;
        glm::vec3 q = glm::mix(a, b, t);
        q.y += std::sin(t * PI) * 0.15f;
        p.push_back(q);
        r.push_back(lerpf(r0, r1, t));
        c.push_back(col);
    }
    m.tube(p, r, c, 5, sway * 0.4f, sway);
}

FoliageMesh mangoTree(int variant) {
    FoliageMesh m;
    Dice d{variant + 101};
    const glm::vec3 bark(0.32f, 0.24f, 0.17f);
    const glm::vec3 leaf = glm::vec3(0.12f, 0.31f, 0.10f) * (0.9f + 0.2f * d(1));
    if (variant >= 5) {
        // Distant tree: trunk and three leaf masses only.
        branch(m, glm::vec3(0.0f), glm::vec3(0.0f, 2.4f, 0.0f), 0.3f, 0.2f, bark, 0.2f);
        m.blob(UP * 4.4f, glm::vec3(2.8f, 2.1f, 2.8f), leaf, 3, 0.5f, 0.0f, 0.3f);
        m.blob(glm::vec3(1.2f, 5.6f, 0.4f), glm::vec3(1.7f, 1.4f, 1.7f), leaf * 1.1f, 4, 0.6f, 0.0f, 0.3f);
        m.blob(glm::vec3(-1.0f, 5.2f, -0.8f), glm::vec3(1.6f, 1.3f, 1.6f), leaf * 0.95f, 5, 0.6f, 0.0f, 0.3f);
        return m;
    }
    glm::vec3 fork(0.1f * d(2), 2.1f, 0.1f * d(3));
    branch(m, glm::vec3(0.0f), fork, 0.30f, 0.22f, bark, 0.15f);
    const int B = 4;
    std::vector<glm::vec3> ends;
    for (int i = 0; i < B; ++i) {
        float a = i * 2.0f * PI / B + d(i + 10) * 0.8f;
        glm::vec3 e = fork + horiz(a) * (1.6f + 0.6f * d(i + 20)) + UP * (1.3f + 0.6f * d(i + 30));
        branch(m, fork, e, 0.13f, 0.05f, bark, 0.4f);
        ends.push_back(e);
    }
    m.blob(fork + UP * 2.6f, glm::vec3(2.6f, 1.9f, 2.6f), leaf, 7 + variant, 0.45f, 0.35f, 0.28f);
    for (size_t i = 0; i < ends.size(); ++i)
        m.blob(ends[i] + UP * 0.5f, glm::vec3(1.6f + 0.4f * d(i + 40), 1.25f, 1.6f + 0.3f * d(i + 50)),
               leaf * (0.9f + 0.2f * d(i + 60)), 20 + static_cast<int>(i) + variant * 9, 0.5f, 0.4f, 0.3f);
    m.blob(fork + UP * 3.7f, glm::vec3(1.7f, 1.3f, 1.7f), leaf * 1.08f, 31 + variant, 0.55f, 0.4f, 0.3f);
    return m;
}

FoliageMesh jackfruitTree(int variant) {
    FoliageMesh m;
    Dice d{variant + 201};
    const glm::vec3 bark(0.36f, 0.29f, 0.20f);
    const glm::vec3 leaf = glm::vec3(0.15f, 0.36f, 0.11f) * (0.9f + 0.2f * d(1));
    glm::vec3 top(0.05f, 3.0f, -0.05f);
    branch(m, glm::vec3(0.0f), top, 0.28f, 0.2f, bark, 0.12f);
    branch(m, top, top + glm::vec3(0.0f, 2.6f, 0.0f), 0.2f, 0.08f, bark, 0.4f);
    for (int i = 0; i < 3; ++i) {
        float a = i * 2.1f + d(i + 5);
        branch(m, top, top + horiz(a) * 1.3f + UP * 1.2f, 0.1f, 0.04f, bark, 0.4f);
    }
    m.blob(top + UP * 1.3f, glm::vec3(2.1f, 1.6f, 2.1f), leaf, 9 + variant, 0.4f, 0.35f, 0.3f);
    m.blob(top + UP * 2.7f, glm::vec3(1.75f, 1.5f, 1.75f), leaf * 1.05f, 13 + variant, 0.55f, 0.4f, 0.3f);
    m.blob(top + UP * 3.9f, glm::vec3(1.15f, 1.1f, 1.15f), leaf * 1.12f, 17 + variant, 0.7f, 0.45f, 0.3f);
    for (int i = 0; i < 3; ++i) {
        float a = i * 2.1f + 1.0f + d(i + 70);
        m.blob(top + horiz(a) * 1.5f + UP * (1.6f + 0.8f * d(i + 80)), glm::vec3(1.1f, 0.95f, 1.1f),
               leaf * (0.92f + 0.15f * d(i + 90)), 40 + i + variant * 5, 0.55f, 0.4f, 0.3f);
    }
    // Jackfruits growing straight from the trunk.
    for (int i = 0; i < 6; ++i) {
        float a = i * 1.7f + d(i + 100);
        float y = 1.0f + 1.8f * d(i + 110);
        m.blob(horiz(a) * 0.36f + UP * y, glm::vec3(0.19f, 0.3f, 0.19f), glm::vec3(0.46f, 0.54f, 0.18f),
               60 + i, 0.1f, 0.0f, 0.12f);
    }
    return m;
}

// --- Banana clump -----------------------------------------------------------------
void bananaLeaf(FoliageMesh &m, glm::vec3 start, glm::vec3 dir, float L, float rise, float droop,
                float width, glm::vec3 col, float sway) {
    auto P = [&](float s) {
        return start + dir * (L * s * std::cos(rise)) + UP * (L * (s * std::sin(rise) - droop * s * s));
    };
    const int SEG = 9;
    uint32_t prevM = 0, prevL = 0, prevR = 0;
    for (int i = 0; i <= SEG; ++i) {
        float s = static_cast<float>(i) / SEG;
        glm::vec3 c = P(s);
        glm::vec3 t = glm::normalize(P(std::min(1.0f, s + 0.02f)) - P(std::max(0.0f, s - 0.02f)));
        glm::vec3 side = sideOf(t);
        glm::vec3 n = glm::normalize(glm::cross(side, t));
        if (n.y < 0.0f) n = -n;
        float w = (s < 0.08f) ? 0.0f : width * std::pow(std::sin(PI * std::min(1.0f, (s - 0.05f) * 1.08f)), 0.55f);
        glm::vec3 sag = -n * w * 0.22f;                       // edges hang a little
        float fl = 0.2f + 0.8f * s;
        uint32_t vm = m.vertex(c, n, glm::mix(col, glm::vec3(0.62f, 0.68f, 0.34f), 0.45f), sway, fl * 0.6f);
        uint32_t vl = m.vertex(c - side * w + sag, n, col, sway, fl);
        uint32_t vr = m.vertex(c + side * w + sag, n, col * 0.95f, sway, fl);
        if (i > 0) {
            m.quad(prevM, vm, vl, prevL);
            m.quad(prevR, vr, vm, prevM);
        }
        prevM = vm; prevL = vl; prevR = vr;
    }
}

FoliageMesh banana(int variant) {
    FoliageMesh m;
    Dice d{variant + 301};
    const int STEMS = 3 + variant % 3;
    int tallest = 0;
    float best = 0.0f;
    std::vector<glm::vec3> tops;
    for (int s = 0; s < STEMS; ++s) {
        float a = s * 2.4f + d(s);
        glm::vec3 base = horiz(a) * (s == 0 ? 0.0f : 0.35f + 0.3f * d(s + 10));
        float h = 1.9f + 0.9f * d(s + 20) - (s > 2 ? 0.6f : 0.0f);
        glm::vec3 lean = horiz(a) * 0.18f;
        std::vector<glm::vec3> p, c;
        std::vector<float> r;
        for (int i = 0; i <= 6; ++i) {
            float t = i / 6.0f;
            p.push_back(base + lean * t * t + UP * (h * t));
            r.push_back(0.14f - 0.05f * t);
            c.push_back(glm::mix(glm::vec3(0.36f, 0.36f, 0.20f), glm::vec3(0.34f, 0.48f, 0.20f), t));
        }
        m.tube(p, r, c, 6, 0.0f, 0.5f);
        tops.push_back(p.back());
        if (h > best) { best = h; tallest = s; }
        const int LEAVES = 6;
        for (int l = 0; l < LEAVES; ++l) {
            float k = static_cast<float>(l) / (LEAVES - 1);
            float az = a + l * 2.4f + d(s * 10 + l + 30) * 0.5f;
            bool dead = (l == LEAVES - 1);
            glm::vec3 col = dead ? glm::vec3(0.48f, 0.40f, 0.20f)
                                 : glm::vec3(0.28f, 0.54f, 0.15f) * (0.88f + 0.25f * d(s * 10 + l + 40));
            bananaLeaf(m, p.back(), horiz(az), 1.6f + 0.6f * d(s * 10 + l + 50),
                       dead ? -0.6f : lerpf(1.15f, 0.25f, k), dead ? 0.15f : 0.25f + 0.35f * k,
                       dead ? 0.22f : 0.36f, col, 0.6f + 0.4f * k);
        }
    }
    // A bunch of green bananas and the purple flower bud on the tallest stem.
    glm::vec3 t = tops[tallest];
    glm::vec3 out = horiz(tallest * 2.4f + d(tallest)) * 0.35f;
    m.blob(t + out + UP * -0.55f, glm::vec3(0.22f, 0.36f, 0.22f), glm::vec3(0.40f, 0.52f, 0.16f), 77, 0.6f, 0.0f, 0.2f);
    m.blob(t + out * 1.2f + UP * -1.05f, glm::vec3(0.09f, 0.16f, 0.09f), glm::vec3(0.42f, 0.12f, 0.20f), 78, 0.6f, 0.1f, 0.1f);
    return m;
}

// --- Bamboo cluster -------------------------------------------------------------
FoliageMesh bamboo(int variant) {
    FoliageMesh m;
    Dice d{variant + 401};
    const int CULMS = 20;
    for (int c = 0; c < CULMS; ++c) {
        float a = c * 2.39996f + d(c);
        float rr = 1.3f * std::sqrt(d(c + 50));
        glm::vec3 out = horiz(a);
        glm::vec3 base = out * rr;
        float H = 8.0f + 5.0f * d(c + 100);
        float lean = 1.2f + 3.0f * d(c + 150) * (0.4f + rr / 1.3f);
        const int RINGS = 14;
        std::vector<glm::vec3> p, col;
        std::vector<float> r;
        glm::vec3 green = glm::vec3(0.50f, 0.60f, 0.24f) * (0.85f + 0.25f * d(c + 200));
        for (int i = 0; i < RINGS; ++i) {
            float t = static_cast<float>(i) / (RINGS - 1);
            p.push_back(base + out * (0.3f * t + lean * std::pow(t, 2.2f)) + UP * (H * t * (1.0f - 0.07f * t)));
            r.push_back(0.06f - 0.035f * t);
            col.push_back(green * ((i % 2) ? 0.82f : 1.0f));       // nodes
        }
        m.tube(p, r, col, 5, 0.0f, 1.0f);
        // Sprays of narrow leaves at the upper nodes.
        for (int i = RINGS / 2; i < RINGS; ++i) {
            float t = static_cast<float>(i) / (RINGS - 1);
            glm::vec3 node = p[i];
            for (int l = 0; l < 6; ++l) {
                float la = a + l * 1.05f + d(c * 31 + i * 7 + l) * 0.9f;
                glm::vec3 ld = glm::normalize(horiz(la) + UP * (-0.35f + 0.5f * d(c * 17 + i + l * 3)));
                float len = 0.22f + 0.14f * d(c * 13 + i * 5 + l);
                glm::vec3 across = sideOf(ld);
                glm::vec3 lc = glm::vec3(0.27f, 0.47f, 0.14f) * (0.85f + 0.3f * d(c * 19 + i + l));
                kiteLeaf(m, node, node + ld * len, across, 0.028f, lc, t, 0.5f);
            }
        }
    }
    return m;
}

// --- Small plants -----------------------------------------------------------------
void blade(FoliageMesh &m, glm::vec3 base, glm::vec3 lean, float h, float w, glm::vec3 c0, glm::vec3 c1) {
    glm::vec3 side = sideOf(glm::normalize(lean + UP * h));
    glm::vec3 n = glm::normalize(glm::cross(side, glm::normalize(lean + UP * h)));
    if (n.y < 0.0f) n = -n;
    n = glm::normalize(n + UP * 0.6f);
    glm::vec3 mid = base + lean * 0.3f + UP * (h * 0.55f);
    glm::vec3 tip = base + lean + UP * h;
    uint32_t a = m.vertex(base - side * w, n, c0, 0.0f, 0.0f);
    uint32_t b = m.vertex(base + side * w, n, c0, 0.0f, 0.0f);
    uint32_t c = m.vertex(mid + side * w * 0.7f, n, glm::mix(c0, c1, 0.5f), 0.3f, 0.3f);
    uint32_t e = m.vertex(mid - side * w * 0.7f, n, glm::mix(c0, c1, 0.5f), 0.3f, 0.3f);
    uint32_t t = m.vertex(tip, n, c1, 1.0f, 1.0f);
    m.quad(a, b, c, e);
    m.tri(e, c, t);
}

FoliageMesh grass(int variant) {
    FoliageMesh m;
    Dice d{variant + 501};
    const int N = 11;
    for (int i = 0; i < N; ++i) {
        float a = i * 2.39996f + d(i);
        glm::vec3 base = horiz(a) * (0.10f * d(i + 10));
        float h = 0.22f + 0.33f * d(i + 20);
        glm::vec3 lean = horiz(a + 0.4f * d(i + 30)) * (0.08f + 0.18f * d(i + 40));
        float dry = d(i + 50) < 0.3f ? 0.5f : 0.0f;
        glm::vec3 c0(0.20f, 0.36f, 0.10f);
        glm::vec3 c1 = glm::mix(glm::vec3(0.50f, 0.66f, 0.24f), glm::vec3(0.74f, 0.68f, 0.36f), dry);
        blade(m, base, lean, h, 0.022f, c0, c1);
    }
    return m;
}

FoliageMesh reeds(int variant) {
    FoliageMesh m;
    Dice d{variant + 601};
    for (int i = 0; i < 11; ++i) {
        float a = i * 2.39996f + d(i);
        glm::vec3 base = horiz(a) * (0.18f * d(i + 10));
        float h = 1.1f + 0.8f * d(i + 20);
        glm::vec3 lean = horiz(a) * (0.1f + 0.35f * d(i + 30));
        blade(m, base, lean, h, 0.024f, glm::vec3(0.22f, 0.34f, 0.12f), glm::vec3(0.55f, 0.58f, 0.26f));
    }
    for (int i = 0; i < 3; ++i) {                            // flowering plumes
        float a = i * 2.1f + d(i + 60);
        glm::vec3 base = horiz(a) * 0.1f;
        float h = 1.6f + 0.5f * d(i + 70);
        glm::vec3 tip = base + horiz(a) * 0.2f + UP * h;
        std::vector<glm::vec3> p = {base, base + (tip - base) * 0.5f, tip};
        std::vector<float> r = {0.012f, 0.01f, 0.008f};
        std::vector<glm::vec3> c(3, glm::vec3(0.45f, 0.48f, 0.25f));
        m.tube(p, r, c, 3, 0.0f, 1.0f);
        m.blob(tip + UP * 0.12f, glm::vec3(0.05f, 0.18f, 0.05f), glm::vec3(0.58f, 0.46f, 0.34f), 80 + i, 1.0f, 0.4f, 0.2f);
    }
    return m;
}

FoliageMesh hyacinth(int variant) {
    FoliageMesh m;
    Dice d{variant + 701};
    m.blob(glm::vec3(0.0f, 0.02f, 0.0f), glm::vec3(0.07f, 0.05f, 0.07f), glm::vec3(0.30f, 0.45f, 0.18f), 5, 0.0f, 0.1f, 0.2f);
    const int LEAVES = 7;
    for (int l = 0; l < LEAVES; ++l) {
        float a = l * 2.39996f + d(l);
        glm::vec3 out = horiz(a);
        glm::vec3 c = out * (0.10f + 0.04f * d(l + 10)) + UP * (0.07f + 0.05f * d(l + 20));
        // Short swollen stalk.
        std::vector<glm::vec3> p = {glm::vec3(0.0f, 0.02f, 0.0f), c};
        std::vector<float> r = {0.018f, 0.012f};
        std::vector<glm::vec3> col(2, glm::vec3(0.32f, 0.50f, 0.20f));
        m.tube(p, r, col, 4, 0.0f, 0.1f);
        // Round glossy leaf tilted up and outwards.
        glm::vec3 n = glm::normalize(out * 0.6f + UP);
        glm::vec3 u = glm::normalize(glm::cross(n, sideOf(out)));
        glm::vec3 v = glm::normalize(glm::cross(u, n));
        glm::vec3 centre = c + (out * 0.04f) + UP * 0.03f;
        glm::vec3 lc = glm::vec3(0.18f, 0.44f, 0.14f) * (0.9f + 0.2f * d(l + 30));
        uint32_t ci = m.vertex(centre, n, lc * 1.1f, 0.1f, 0.2f);
        const int SEG = 7;
        uint32_t prev = 0;
        for (int k = 0; k <= SEG; ++k) {
            float t = k * 2.0f * PI / SEG;
            glm::vec3 q = centre + (u * std::cos(t) * 0.075f + v * std::sin(t) * 0.065f);
            uint32_t vi = m.vertex(q, n, lc, 0.1f, 0.3f);
            if (k > 0) m.tri(ci, prev, vi);
            prev = vi;
        }
    }
    if (variant % 2 == 1) {                                  // lilac flower spike
        std::vector<glm::vec3> p = {glm::vec3(0.0f, 0.03f, 0.0f), glm::vec3(0.01f, 0.2f, 0.0f), glm::vec3(0.02f, 0.34f, 0.01f)};
        std::vector<float> r = {0.012f, 0.01f, 0.008f};
        std::vector<glm::vec3> col(3, glm::vec3(0.30f, 0.48f, 0.18f));
        m.tube(p, r, col, 4, 0.0f, 0.3f);
        for (int k = 0; k < 6; ++k) {
            float a = k * 2.2f;
            m.blob(glm::vec3(0.02f, 0.24f + k * 0.025f, 0.01f) + horiz(a) * 0.035f, glm::vec3(0.028f),
                   glm::vec3(0.64f, 0.52f, 0.84f), 90 + k, 0.2f, 0.3f, 0.1f);
        }
    }
    return m;
}

} // namespace

uint32_t FoliageMesh::vertex(glm::vec3 p, glm::vec3 n, glm::vec3 c, float sway, float flutter) {
    vertices.insert(vertices.end(), {p.x, p.y, p.z, n.x, n.y, n.z, c.r, c.g, c.b, sway, flutter});
    return static_cast<uint32_t>(vertices.size() / STRIDE - 1);
}

void FoliageMesh::flatTri(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 col, glm::vec3 sway,
                          glm::vec3 flutter) {
    glm::vec3 n = glm::cross(b - a, c - a);
    float l = glm::length(n);
    n = l > 1e-8f ? n / l : UP;
    if (n.y < 0.0f) n = -n;                       // leaves face the sky; both sides are lit
    tri(vertex(a, n, col, sway.x, flutter.x), vertex(b, n, col, sway.y, flutter.y),
        vertex(c, n, col, sway.z, flutter.z));
}

void FoliageMesh::tube(const std::vector<glm::vec3> &path, const std::vector<float> &radius,
                       const std::vector<glm::vec3> &colour, int sides, float swayBase, float swayTop) {
    const int n = static_cast<int>(path.size());
    if (n < 2) return;
    uint32_t prevStart = 0;
    for (int i = 0; i < n; ++i) {
        glm::vec3 t = glm::normalize(path[std::min(n - 1, i + 1)] - path[std::max(0, i - 1)]);
        glm::vec3 a = sideOf(t);
        glm::vec3 b = glm::normalize(glm::cross(t, a));
        float sway = lerpf(swayBase, swayTop, static_cast<float>(i) / (n - 1));
        uint32_t start = static_cast<uint32_t>(vertexCount());
        for (int k = 0; k < sides; ++k) {
            float ang = k * 2.0f * PI / sides;
            glm::vec3 dir = a * std::cos(ang) + b * std::sin(ang);
            vertex(path[i] + dir * radius[i], dir, colour[i], sway, 0.0f);
        }
        if (i > 0) {
            for (int k = 0; k < sides; ++k) {
                uint32_t k1 = static_cast<uint32_t>((k + 1) % sides);
                quad(prevStart + k, prevStart + k1, start + k1, start + k);
            }
        }
        prevStart = start;
    }
}

void FoliageMesh::blob(glm::vec3 centre, glm::vec3 radius, glm::vec3 colour, uint32_t seed, float sway,
                       float flutter, float lumpiness) {
    // Octahedron subdivided twice: 128 faces, each with its own vertices (flat shading).
    std::vector<glm::vec3> tris = {
        {1, 0, 0}, {0, 1, 0}, {0, 0, 1},   {0, 0, 1}, {0, 1, 0}, {-1, 0, 0},
        {-1, 0, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, -1}, {0, 1, 0}, {1, 0, 0},
        {0, 0, 1}, {0, -1, 0}, {1, 0, 0},  {-1, 0, 0}, {0, -1, 0}, {0, 0, 1},
        {0, 0, -1}, {0, -1, 0}, {-1, 0, 0}, {1, 0, 0}, {0, -1, 0}, {0, 0, -1}};
    for (int level = 0; level < 2; ++level) {
        std::vector<glm::vec3> next;
        for (size_t i = 0; i < tris.size(); i += 3) {
            glm::vec3 a = tris[i], b = tris[i + 1], c = tris[i + 2];
            glm::vec3 ab = glm::normalize(a + b), bc = glm::normalize(b + c), ca = glm::normalize(c + a);
            next.insert(next.end(), {a, ab, ca, ab, b, bc, ca, bc, c, ab, bc, ca});
        }
        tris.swap(next);
    }
    float s = static_cast<float>(seed) * 1.37f;
    auto displace = [&](glm::vec3 u) {
        float n = std::sin(u.x * 4.1f + s) * std::sin(u.y * 3.3f + s * 1.7f) * std::sin(u.z * 4.7f + s * 0.6f);
        float k = 1.0f + lumpiness * n + lumpiness * 0.5f * std::sin(u.x * 9.0f + u.z * 7.0f + s);
        return centre + u * radius * k;
    };
    for (size_t i = 0; i < tris.size(); i += 3) {
        glm::vec3 a = displace(tris[i]), b = displace(tris[i + 1]), c = displace(tris[i + 2]);
        glm::vec3 n = glm::cross(b - a, c - a);
        float l = glm::length(n);
        n = l > 1e-8f ? n / l : UP;
        if (glm::dot(n, (a + b + c) / 3.0f - centre) < 0.0f) n = -n;
        float up = (tris[i].y + tris[i + 1].y + tris[i + 2].y) / 3.0f;
        float shade = (0.82f + 0.22f * hash01(static_cast<int>(seed * 131 + i))) * (0.88f + 0.16f * up);
        glm::vec3 col = colour * shade;
        uint32_t ia = vertex(a, n, col, sway, flutter * (0.6f + 0.4f * tris[i].y));
        uint32_t ib = vertex(b, n, col, sway, flutter * (0.6f + 0.4f * tris[i + 1].y));
        uint32_t ic = vertex(c, n, col, sway, flutter * (0.6f + 0.4f * tris[i + 2].y));
        tri(ia, ib, ic);
    }
}

FoliageMesh buildFoliage(FoliageKind kind, int variant) {
    switch (kind) {
        case FoliageKind::CoconutPalm:   return coconutPalm(variant);
        case FoliageKind::MangoTree:     return mangoTree(variant);
        case FoliageKind::JackfruitTree: return jackfruitTree(variant);
        case FoliageKind::Banana:        return banana(variant);
        case FoliageKind::Bamboo:        return bamboo(variant);
        case FoliageKind::Grass:         return grass(variant);
        case FoliageKind::Reeds:         return reeds(variant);
        case FoliageKind::Hyacinth:      return hyacinth(variant);
        default:                         return FoliageMesh{};
    }
}

} // namespace dk
