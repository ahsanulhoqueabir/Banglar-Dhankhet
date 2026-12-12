#include "renderer/Mesh.h"

#include <utility>

namespace dk {

Mesh::~Mesh() { release(); }

Mesh::Mesh(Mesh &&o) noexcept { *this = std::move(o); }

Mesh &Mesh::operator=(Mesh &&o) noexcept {
    if (this != &o) {
        release();
        m_vao = o.m_vao; m_vbo = o.m_vbo; m_ibo = o.m_ibo; m_instanceVbo = o.m_instanceVbo;
        m_indexCount = o.m_indexCount; m_instanceCount = o.m_instanceCount;
        m_instanceLayout = std::move(o.m_instanceLayout);
        m_instanceFirstLocation = o.m_instanceFirstLocation;
        o.m_vao = o.m_vbo = o.m_ibo = o.m_instanceVbo = 0;
        o.m_indexCount = o.m_instanceCount = 0;
    }
    return *this;
}

void Mesh::release() {
    if (m_instanceVbo) glDeleteBuffers(1, &m_instanceVbo);
    if (m_ibo) glDeleteBuffers(1, &m_ibo);
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    m_vao = m_vbo = m_ibo = m_instanceVbo = 0;
    m_indexCount = m_instanceCount = 0;
}

void Mesh::create(const std::vector<float> &vertices, const std::vector<int> &layout,
                  const std::vector<uint32_t> &indices) {
    release();
    if (vertices.empty() || indices.empty()) return;
    int stride = 0;
    for (int n : layout) stride += n;

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glGenBuffers(1, &m_ibo);
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    int offset = 0;
    for (size_t i = 0; i < layout.size(); ++i) {
        glEnableVertexAttribArray(static_cast<GLuint>(i));
        glVertexAttribPointer(static_cast<GLuint>(i), layout[i], GL_FLOAT, GL_FALSE,
                              stride * sizeof(float),
                              reinterpret_cast<void *>(static_cast<size_t>(offset) * sizeof(float)));
        offset += layout[i];
    }
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint32_t), indices.data(),
                 GL_STATIC_DRAW);
    m_indexCount = static_cast<GLsizei>(indices.size());
    glBindVertexArray(0);
}

void Mesh::setInstances(const std::vector<float> &data, const std::vector<int> &layout,
                        int firstLocation) {
    if (!m_vao) return;
    int stride = 0;
    for (int n : layout) stride += n;
    glBindVertexArray(m_vao);
    if (!m_instanceVbo) glGenBuffers(1, &m_instanceVbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceVbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
    int offset = 0;
    for (size_t i = 0; i < layout.size(); ++i) {
        GLuint loc = static_cast<GLuint>(firstLocation + static_cast<int>(i));
        glEnableVertexAttribArray(loc);
        glVertexAttribPointer(loc, layout[i], GL_FLOAT, GL_FALSE, stride * sizeof(float),
                              reinterpret_cast<void *>(static_cast<size_t>(offset) * sizeof(float)));
        glVertexAttribDivisor(loc, 1);
        offset += layout[i];
    }
    m_instanceCount = stride > 0 ? static_cast<GLsizei>(data.size() / stride) : 0;
    m_instanceLayout = layout;
    m_instanceFirstLocation = firstLocation;
    glBindVertexArray(0);
}

void Mesh::drawInstancedRange(int first, int count) const {
    if (!valid() || count <= 0 || first < 0 || first + count > m_instanceCount) return;
    int stride = 0;
    for (int n : m_instanceLayout) stride += n;
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceVbo);
    size_t base = static_cast<size_t>(first) * stride;
    int offset = 0;
    for (size_t i = 0; i < m_instanceLayout.size(); ++i) {
        GLuint loc = static_cast<GLuint>(m_instanceFirstLocation + static_cast<int>(i));
        glVertexAttribPointer(loc, m_instanceLayout[i], GL_FLOAT, GL_FALSE, stride * sizeof(float),
                              reinterpret_cast<void *>((base + offset) * sizeof(float)));
        offset += m_instanceLayout[i];
    }
    glDrawElementsInstanced(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr, count);
    glBindVertexArray(0);
}

void Mesh::draw() const {
    if (!valid()) return;
    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void Mesh::drawInstanced() const {
    if (!valid() || m_instanceCount <= 0) return;
    drawInstancedRange(0, m_instanceCount);     // also resets the attribute offsets
}

} // namespace dk
