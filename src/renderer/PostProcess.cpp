#include "renderer/PostProcess.h"

#include <algorithm>

namespace dk {

PostProcess::~PostProcess() {
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
}

bool PostProcess::init() {
    if (!m_shader.load("post")) return false;
    glGenVertexArrays(1, &m_vao);
    m_ok = true;
    return true;
}

bool PostProcess::begin(int w, int h) {
    if (!m_ok) return false;
    int bw = std::max(1, w / 4), bh = std::max(1, h / 4);
    if (!m_scene.resize(w, h) || !m_bloomA.resize(bw, bh) || !m_bloomB.resize(bw, bh)) {
        m_ok = false;                       // fall back to drawing straight to the window
        RenderTarget::bindDefault();
        return false;
    }
    m_scene.bind();
    return true;
}

void PostProcess::fullscreen() const {
    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
}

void PostProcess::end(int w, int h, float strength) {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    int bw = std::max(1, w / 4), bh = std::max(1, h / 4);
    m_shader.use();
    m_shader.set("uTex", 0);
    m_shader.set("uBloom", 1);

    glActiveTexture(GL_TEXTURE0);
    // Bright-pass into A (quarter size), blur A->B->A twice.
    m_bloomA.bind();
    glViewport(0, 0, bw, bh);
    glBindTexture(GL_TEXTURE_2D, m_scene.colorTexture());
    m_shader.set("uMode", 0);
    fullscreen();
    for (int i = 0; i < 2; ++i) {
        m_bloomB.bind();
        glBindTexture(GL_TEXTURE_2D, m_bloomA.colorTexture());
        m_shader.set("uMode", 1);
        m_shader.set("uTexel", glm::vec2(1.0f / bw, 1.0f / bh));
        m_shader.set("uDir", glm::vec2(1.0f, 0.0f));
        fullscreen();
        m_bloomA.bind();
        glBindTexture(GL_TEXTURE_2D, m_bloomB.colorTexture());
        m_shader.set("uDir", glm::vec2(0.0f, 1.0f));
        fullscreen();
    }
    // Composite to the window.
    RenderTarget::bindDefault();
    glViewport(0, 0, w, h);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_bloomA.colorTexture());
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_scene.colorTexture());
    m_shader.set("uMode", 2);
    m_shader.set("uBloomStrength", strength);
    fullscreen();

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

} // namespace dk
