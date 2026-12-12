// A static mesh in GPU memory: one interleaved vertex buffer, an index
// buffer and, optionally, a per-instance buffer for instanced drawing.
#pragma once

#include <glad/gl.h>

#include <cstdint>
#include <vector>

namespace dk {

class Mesh {
public:
    Mesh() = default;
    ~Mesh();
    Mesh(const Mesh &) = delete;
    Mesh &operator=(const Mesh &) = delete;
    Mesh(Mesh &&other) noexcept;
    Mesh &operator=(Mesh &&other) noexcept;

    // 'layout' lists the float count of each vertex attribute, e.g. {3, 3, 4}.
    void create(const std::vector<float> &vertices, const std::vector<int> &layout,
                const std::vector<uint32_t> &indices);
    // Per-instance attributes start at attribute index 'firstLocation'.
    void setInstances(const std::vector<float> &data, const std::vector<int> &layout,
                      int firstLocation);

    void draw() const;
    void drawInstanced() const;
    // Draw instances [first, first + count) only (OpenGL 3.3 has no base
    // instance, so the instance attributes are re-pointed at an offset).
    void drawInstancedRange(int first, int count) const;
    bool valid() const { return m_vao != 0 && m_indexCount > 0; }
    int  instanceCount() const { return m_instanceCount; }
    int  triangleCount() const { return m_indexCount / 3; }

private:
    void release();

    GLuint m_vao = 0, m_vbo = 0, m_ibo = 0, m_instanceVbo = 0;
    GLsizei m_indexCount = 0;
    GLsizei m_instanceCount = 0;
    std::vector<int> m_instanceLayout;
    int m_instanceFirstLocation = 0;
};

} // namespace dk
