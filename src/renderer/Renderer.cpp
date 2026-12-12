#include "renderer/Renderer.h"

#include <cstddef>

namespace dk {

bool Renderer::init() {
    if (!m_shader.load("scene")) return false;

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    const GLsizei stride = sizeof(Vertex);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void *>(offsetof(Vertex, pos)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void *>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void *>(offsetof(Vertex, color)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<void *>(offsetof(Vertex, emission)));
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glDisable(GL_CULL_FACE);
    return true;
}

void Renderer::shutdown() {
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    m_vbo = m_vao = 0;
}

void Renderer::beginFrame(int width, int height, const glm::vec3 &clearColor,
                          const FrameUniforms &frame) {
    m_frame = frame;
    m_triCount = 0;
    glViewport(0, 0, width, height);
    glDepthMask(GL_TRUE);
    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    m_list.clearGeometry();

    m_shader.use();
    m_shader.set("uViewProj", m_frame.viewProj);
    m_shader.set("uEye", m_frame.eye);
    m_shader.set("uAmbient", m_frame.ambient);
    m_shader.set("uDiffuse", m_frame.diffuse);
    m_shader.set("uLightDir", m_frame.lightDir);
    m_shader.set("uSceneAmbient", m_frame.sceneAmbient);
    m_shader.set("uLanternOn", m_frame.lanternOn ? 1 : 0);
    m_shader.set("uLanternPos", m_frame.lanternPos);
    m_shader.set("uLanternColor", m_frame.lanternColor);
    m_shader.set("uLanternAtten", m_frame.lanternAtten);
    m_shader.set("uFogColor", m_frame.fogColor);
    m_shader.set("uFogStart", m_frame.fogStart);
    m_shader.set("uFogEnd", m_frame.fogEnd);
}

void Renderer::drawArray(GLenum mode, const std::vector<Vertex> &verts) {
    if (verts.empty()) return;
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), nullptr, GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, verts.size() * sizeof(Vertex), verts.data());
    glDrawArrays(mode, 0, static_cast<GLsizei>(verts.size()));
}

void Renderer::flush(const PassState &state) {
    if (m_list.empty()) { m_list.clearGeometry(); return; }

    m_shader.use();
    m_shader.set("uLit", state.lit ? 1 : 0);
    m_shader.set("uFog", state.fog ? 1 : 0);
    m_shader.set("uPointSize", state.pointSize);

    glDepthMask(state.depthWrite ? GL_TRUE : GL_FALSE);
    if (state.blend == Blend::None) {
        glDisable(GL_BLEND);
    } else {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,
                    state.blend == Blend::Additive ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);
    }
    if (state.polygonOffset) {
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(-1.0f, -1.0f);
    }

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

    m_shader.set("uRoundPoints", 0);
    drawArray(GL_TRIANGLES, m_list.triangles());
    drawArray(GL_LINES, m_list.lines());
    if (!m_list.points().empty()) {
        m_shader.set("uRoundPoints", 1);
        drawArray(GL_POINTS, m_list.points());
    }
    m_triCount += static_cast<int>(m_list.triangles().size() / 3);

    glBindVertexArray(0);
    if (state.polygonOffset) glDisable(GL_POLYGON_OFFSET_FILL);
    glDepthMask(GL_TRUE);
    m_list.clearGeometry();
}

} // namespace dk
