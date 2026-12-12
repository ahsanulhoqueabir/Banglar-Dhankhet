#include "renderer/ShadowMap.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <cstdio>

namespace dk {

ShadowMap::~ShadowMap() { release(); }

void ShadowMap::release() {
    if (m_depth) glDeleteTextures(1, &m_depth);
    if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
    m_depth = m_fbo = 0;
    m_size = 0;
}

bool ShadowMap::init(int size) {
    release();
    m_size = size;
    glGenTextures(1, &m_depth);
    glBindTexture(GL_TEXTURE_2D, m_depth);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0, GL_DEPTH_COMPONENT,
                 GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // Outside the map there is no shadow (the border is the far plane).
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const float border[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depth, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!ok) {
        std::fprintf(stderr, "Shadow maps are not supported by this driver; using blob shadows.\n");
        release();
    }
    return ok;
}

glm::mat4 ShadowMap::fit(const glm::vec3 &focus, const glm::vec3 &dirToLight, float radius) const {
    glm::vec3 d = glm::normalize(dirToLight);
    glm::vec3 up = std::fabs(d.y) > 0.99f ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
    const float D = 200.0f;                      // distance of the light "eye" from the focus
    glm::mat4 view = glm::lookAt(focus + d * D, focus, up);
    // Move in whole texels so the shadows stay put as the view moves.
    const float texel = 2.0f * radius / static_cast<float>(m_size > 0 ? m_size : 1);
    glm::vec3 f = glm::vec3(view * glm::vec4(focus, 1.0f));
    glm::vec2 snap = glm::round(glm::vec2(f) / texel) * texel - glm::vec2(f);
    view = glm::translate(glm::mat4(1.0f), glm::vec3(snap, 0.0f)) * view;
    // Casters up to 60 m above the ground, receivers within the radius.
    glm::mat4 proj = glm::ortho(-radius, radius, -radius, radius, D - radius - 60.0f, D + radius + 20.0f);
    return proj * view;
}

void ShadowMap::begin() {
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, m_size, m_size);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_TRUE);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.0f, 4.0f);
}

void ShadowMap::end(int windowWidth, int windowHeight) {
    glDisable(GL_POLYGON_OFFSET_FILL);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, windowWidth, windowHeight);
}

} // namespace dk
