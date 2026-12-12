#include "renderer/Primitives.h"

#include "core/MathUtil.h"

namespace dk {

void drawBox(DrawList &dl, float cx, float cy, float cz, float w, float h, float d,
             float r, float g, float b) {
    dl.push();
    dl.translate(cx, cy, cz);
    dl.scale(w, h, d);
    dl.color(r, g, b);
    const float s = 0.5f;
    const glm::vec3 p[8] = {
        {-s, -s, -s}, {s, -s, -s}, {s, s, -s}, {-s, s, -s},
        {-s, -s, s},  {s, -s, s},  {s, s, s},  {-s, s, s},
    };
    // Each face as two counter-clockwise triangles seen from outside.
    static const int F[6][4] = {
        {4, 5, 6, 7},   // +z
        {1, 0, 3, 2},   // -z
        {5, 1, 2, 6},   // +x
        {0, 4, 7, 3},   // -x
        {7, 6, 2, 3},   // +y
        {0, 1, 5, 4},   // -y
    };
    for (const auto &f : F) {
        dl.tri(p[f[0]], p[f[1]], p[f[2]]);
        dl.tri(p[f[0]], p[f[2]], p[f[3]]);
    }
    dl.pop();
}

void drawBoxC(DrawList &dl, float cx, float cy, float cz, float w, float h, float d,
              const float c[3]) {
    drawBox(dl, cx, cy, cz, w, h, d, c[0], c[1], c[2]);
}

void drawPyramid(DrawList &dl, float cx, float cy, float cz, float w, float h, float d,
                 float r, float g, float b) {
    const float hw = w * 0.5f, hd = d * 0.5f, ay = cy + h;
    dl.color(r, g, b);
    dl.tri(cx - hw, cy, cz + hd, cx + hw, cy, cz + hd, cx, ay, cz);   // front
    dl.tri(cx + hw, cy, cz - hd, cx - hw, cy, cz - hd, cx, ay, cz);   // back
    dl.tri(cx - hw, cy, cz - hd, cx - hw, cy, cz + hd, cx, ay, cz);   // left
    dl.tri(cx + hw, cy, cz + hd, cx + hw, cy, cz - hd, cx, ay, cz);   // right
}

void drawTriPrism(DrawList &dl, float cx, float cy, float cz, float w, float h,
                  float depth, float r, float g, float b) {
    const float hw = w * 0.5f, hd = depth * 0.5f, ty = cy + h;
    dl.color(r, g, b);
    dl.tri(cx - hw, cy, cz + hd, cx + hw, cy, cz + hd, cx, ty, cz + hd);
    dl.tri(cx + hw, cy, cz - hd, cx - hw, cy, cz - hd, cx, ty, cz - hd);
    dl.tri(cx - hw, cy, cz - hd, cx - hw, cy, cz + hd, cx, ty, cz + hd);
    dl.tri(cx - hw, cy, cz - hd, cx, ty, cz + hd, cx, ty, cz - hd);
    dl.tri(cx + hw, cy, cz + hd, cx + hw, cy, cz - hd, cx, ty, cz - hd);
    dl.tri(cx + hw, cy, cz + hd, cx, ty, cz - hd, cx, ty, cz + hd);
}

void drawBillboardDisc(DrawList &dl, const float c[3], float radius,
                       const float right[3], const float up[3],
                       float r, float g, float b, float a) {
    const int SEG = 32;
    const glm::vec4 col(r, g, b, a);
    const glm::vec3 center(c[0], c[1], c[2]);
    const glm::vec3 R(right[0], right[1], right[2]), U(up[0], up[1], up[2]);
    glm::vec3 prev = center + R * radius;
    for (int i = 1; i <= SEG; ++i) {
        float t = i * 2.0f * PI / SEG;
        glm::vec3 cur = center + R * (std::cos(t) * radius) + U * (std::sin(t) * radius);
        dl.triColored(center, col, prev, col, cur, col);
        prev = cur;
    }
}

void beginPlace(DrawList &dl, float x, float y, float z, float rotY, float s) {
    dl.push();
    dl.translate(x, y, z);
    dl.rotate(rotY, 0.0f, 1.0f, 0.0f);
    dl.scale(s);
}

void endPlace(DrawList &dl) { dl.pop(); }

} // namespace dk
