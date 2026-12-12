// Common interface of the two cameras: the first-person walking view and the
// overview orbit camera.
#pragma once

#include "world/World.h"

#include <glm/glm.hpp>

namespace dk {

class Camera {
public:
    virtual ~Camera() = default;
    virtual CameraView view() const = 0;
    virtual glm::mat4 viewMatrix() const = 0;
    virtual glm::mat4 projection(float aspect) const = 0;
};

} // namespace dk
