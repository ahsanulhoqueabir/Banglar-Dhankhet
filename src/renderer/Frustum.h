// View frustum for skipping objects that are off screen.
#pragma once

#include <glm/glm.hpp>

namespace dk {

class Frustum {
public:
    void update(const glm::mat4 &viewProj);
    // True if the axis-aligned box may be visible.
    bool boxVisible(const glm::vec3 &mn, const glm::vec3 &mx) const;

private:
    glm::vec4 m_planes[6];
};

} // namespace dk
