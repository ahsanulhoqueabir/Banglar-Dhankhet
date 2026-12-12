#include "renderer/Frustum.h"

namespace dk {

void Frustum::update(const glm::mat4 &m) {
    // Gribb-Hartmann plane extraction (GLM matrices are column-major).
    glm::vec4 r0(m[0][0], m[1][0], m[2][0], m[3][0]);
    glm::vec4 r1(m[0][1], m[1][1], m[2][1], m[3][1]);
    glm::vec4 r2(m[0][2], m[1][2], m[2][2], m[3][2]);
    glm::vec4 r3(m[0][3], m[1][3], m[2][3], m[3][3]);
    m_planes[0] = r3 + r0; m_planes[1] = r3 - r0;
    m_planes[2] = r3 + r1; m_planes[3] = r3 - r1;
    m_planes[4] = r3 + r2; m_planes[5] = r3 - r2;
    for (glm::vec4 &p : m_planes) p /= glm::length(glm::vec3(p));
}

bool Frustum::boxVisible(const glm::vec3 &mn, const glm::vec3 &mx) const {
    for (const glm::vec4 &p : m_planes) {
        glm::vec3 v(p.x > 0 ? mx.x : mn.x, p.y > 0 ? mx.y : mn.y, p.z > 0 ? mx.z : mn.z);
        if (glm::dot(glm::vec3(p), v) + p.w < 0.0f) return false;
    }
    return true;
}

} // namespace dk
