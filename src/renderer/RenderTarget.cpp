#include "renderer/RenderTarget.h"

#include <cstdio>

namespace dk {

RenderTarget::~RenderTarget() { release(); }

void RenderTarget::release() {
    if (m_depth) glDeleteRenderbuffers(1, &m_depth);
    if (m_color) glDeleteTextures(1, &m_color);
    if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
    m_fbo = m_color = m_depth = 0;
    m_w = m_h = 0;
    m_ok = false;
}

bool RenderTarget::resize(int width, int height) {
    if (width == m_w && height == m_h && m_fbo) return m_ok;
    release();
    m_w = width;
    m_h = height;
    glGenTextures(1, &m_color);
    glBindTexture(GL_TEXTURE_2D, m_color);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenRenderbuffers(1, &m_depth);
    glBindRenderbuffer(GL_RENDERBUFFER, m_depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);

    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_color, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_depth);
    m_ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!m_ok) std::fprintf(stderr, "Reflection buffer not supported; water reflects the sky only.\n");
    return m_ok;
}

void RenderTarget::bind() const { glBindFramebuffer(GL_FRAMEBUFFER, m_fbo); }
void RenderTarget::bindDefault() { glBindFramebuffer(GL_FRAMEBUFFER, 0); }

} // namespace dk
