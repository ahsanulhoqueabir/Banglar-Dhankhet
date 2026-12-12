#include "renderer/DrawList.h"

#include <glm/gtc/matrix_transform.hpp>

namespace dk {

DrawList::DrawList() {
    m_stack.reserve(16);
    m_stack.push_back(glm::mat4(1.0f));
    m_tris.reserve(1 << 16);
}

void DrawList::push() { m_stack.push_back(m_stack.back()); }

void DrawList::pop() {
    if (m_stack.size() > 1) m_stack.pop_back();
    m_normalDirty = true;
}

void DrawList::translate(float x, float y, float z) {
    m_stack.back() = glm::translate(m_stack.back(), glm::vec3(x, y, z));
}

void DrawList::rotate(float degrees, float ax, float ay, float az) {
    m_stack.back() = glm::rotate(m_stack.back(), glm::radians(degrees), glm::vec3(ax, ay, az));
    m_normalDirty = true;
}

void DrawList::scale(float x, float y, float z) {
    m_stack.back() = glm::scale(m_stack.back(), glm::vec3(x, y, z));
    m_normalDirty = true;
}

void DrawList::clearGeometry() {
    m_tris.clear();
    m_lines.clear();
    m_points.clear();
    m_stack.resize(1);
    m_stack[0] = glm::mat4(1.0f);
    m_normalDirty = true;
    m_emission = glm::vec3(0.0f);
}

glm::vec3 DrawList::toWorld(const glm::vec3 &p) const {
    return glm::vec3(m_stack.back() * glm::vec4(p, 1.0f));
}

glm::vec3 DrawList::normalToWorld(const glm::vec3 &n) {
    if (m_normalDirty) {
        m_normalMat = glm::transpose(glm::inverse(glm::mat3(m_stack.back())));
        m_normalDirty = false;
    }
    glm::vec3 w = m_normalMat * n;
    float len = glm::length(w);
    return (len > 1e-8f) ? w / len : glm::vec3(0.0f, 1.0f, 0.0f);
}

void DrawList::tri(float ax, float ay, float az, float bx, float by, float bz,
                   float cx, float cy, float cz) {
    tri(glm::vec3(ax, ay, az), glm::vec3(bx, by, bz), glm::vec3(cx, cy, cz));
}

void DrawList::tri(const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c) {
    glm::vec3 n = normalToWorld(glm::cross(b - a, c - a));
    m_tris.push_back({toWorld(a), n, m_color, m_emission});
    m_tris.push_back({toWorld(b), n, m_color, m_emission});
    m_tris.push_back({toWorld(c), n, m_color, m_emission});
}

void DrawList::triColored(const glm::vec3 &a, const glm::vec4 &ca,
                          const glm::vec3 &b, const glm::vec4 &cb,
                          const glm::vec3 &c, const glm::vec4 &cc) {
    glm::vec3 n = normalToWorld(glm::cross(b - a, c - a));
    m_tris.push_back({toWorld(a), n, ca, m_emission});
    m_tris.push_back({toWorld(b), n, cb, m_emission});
    m_tris.push_back({toWorld(c), n, cc, m_emission});
}

void DrawList::line(const glm::vec3 &a, const glm::vec4 &ca,
                    const glm::vec3 &b, const glm::vec4 &cb) {
    const glm::vec3 up(0.0f, 1.0f, 0.0f);
    m_lines.push_back({toWorld(a), up, ca, glm::vec3(0.0f)});
    m_lines.push_back({toWorld(b), up, cb, glm::vec3(0.0f)});
}

void DrawList::point(const glm::vec3 &p, const glm::vec4 &c) {
    m_points.push_back({toWorld(p), glm::vec3(0.0f, 1.0f, 0.0f), c, glm::vec3(0.0f)});
}

} // namespace dk
