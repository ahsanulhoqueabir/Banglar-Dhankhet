// A depth texture rendered from the sun or moon. Lit shaders compare each
// surface point against it to find out whether the light reaches it.
//
// The map covers a square around a focus point (the player, or what the
// overview camera looks at) and is moved in whole-texel steps so that shadow
// edges do not shimmer when the view moves.
#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>

namespace dk {

class ShadowMap {
public:
    ShadowMap() = default;
    ~ShadowMap();
    ShadowMap(const ShadowMap &) = delete;
    ShadowMap &operator=(const ShadowMap &) = delete;

    bool init(int size);
    void release();
    bool valid() const { return m_fbo != 0; }
    int  size() const { return m_size; }
    GLuint texture() const { return m_depth; }

    // Light-space matrix for a square of half-size 'radius' metres around
    // 'focus', looking along -dirToLight.
    glm::mat4 fit(const glm::vec3 &focus, const glm::vec3 &dirToLight, float radius) const;

    // Draw into the map (clears depth, no colour output). Call end() after.
    void begin();
    void end(int windowWidth, int windowHeight);

private:
    GLuint m_fbo = 0, m_depth = 0;
    int m_size = 0;
};

} // namespace dk
