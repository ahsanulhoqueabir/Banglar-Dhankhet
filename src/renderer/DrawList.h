// Collects coloured triangles, lines and points for one render pass.
//
// Geometry is described in local coordinates with a matrix stack (push,
// translate, rotate, scale, pop), exactly like the original fixed-pipeline
// code, and is transformed to world space on the CPU as it is added. The
// Renderer then uploads the whole list to the GPU in one buffer and draws it
// with shaders. This keeps the original scene-building code readable while
// running on a modern OpenGL 3.3 core context.
//
// Later phases replace most of this with static meshes and GPU instancing;
// the DrawList stays useful for small dynamic things (particles, debug).
#pragma once

#include <glm/glm.hpp>

#include <vector>

namespace dk {

struct Vertex {
    glm::vec3 pos;
    glm::vec3 normal;
    glm::vec4 color;
    glm::vec3 emission;
};

class DrawList {
public:
    DrawList();

    // --- Transform stack ----------------------------------------------------
    void push();
    void pop();
    void translate(float x, float y, float z);
    void rotate(float degrees, float ax, float ay, float az);
    void scale(float x, float y, float z);
    void scale(float s) { scale(s, s, s); }

    // --- Material -----------------------------------------------------------
    void color(float r, float g, float b, float a = 1.0f) { m_color = {r, g, b, a}; }
    void color(const float c[3]) { m_color = {c[0], c[1], c[2], 1.0f}; }
    void emission(float r, float g, float b) { m_emission = {r, g, b}; }
    void clearEmission() { m_emission = glm::vec3(0.0f); }

    // --- Geometry (local coordinates) ---------------------------------------
    // Triangle with a face normal from its winding (counter-clockwise = front).
    void tri(float ax, float ay, float az, float bx, float by, float bz,
             float cx, float cy, float cz);
    void tri(const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c);
    // Triangle with one colour per corner (used for gradients and soft edges).
    void triColored(const glm::vec3 &a, const glm::vec4 &ca,
                    const glm::vec3 &b, const glm::vec4 &cb,
                    const glm::vec3 &c, const glm::vec4 &cc);
    void line(const glm::vec3 &a, const glm::vec4 &ca,
              const glm::vec3 &b, const glm::vec4 &cb);
    void point(const glm::vec3 &p, const glm::vec4 &c);

    // --- Access for the renderer ---------------------------------------------
    const std::vector<Vertex> &triangles() const { return m_tris; }
    const std::vector<Vertex> &lines() const { return m_lines; }
    const std::vector<Vertex> &points() const { return m_points; }
    bool empty() const { return m_tris.empty() && m_lines.empty() && m_points.empty(); }
    void clearGeometry();

private:
    glm::vec3 toWorld(const glm::vec3 &p) const;
    glm::vec3 normalToWorld(const glm::vec3 &n);

    std::vector<glm::mat4> m_stack;
    glm::mat3 m_normalMat{1.0f};
    bool m_normalDirty = false;
    glm::vec4 m_color{1.0f};
    glm::vec3 m_emission{0.0f};
    std::vector<Vertex> m_tris, m_lines, m_points;
};

} // namespace dk
