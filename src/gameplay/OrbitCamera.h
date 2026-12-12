// Overview camera that orbits, pans and zooms around a target on the ground.
// (The first-person walking camera arrives in Phase 3.)
#pragma once

#include "world/World.h"

#include <glm/glm.hpp>

namespace dk {

class OrbitCamera {
public:
    static constexpr float MIN_DIST   = 8.0f;
    static constexpr float MAX_DIST   = 60.0f;
    static constexpr float MIN_PITCH  = 0.06f;    // never below the ground
    static constexpr float MAX_PITCH  = 1.25f;
    static constexpr float ZOOM_STEP  = 2.0f;
    static constexpr float ORBIT_STEP = 0.06f;
    static constexpr float FOV_DEG    = 60.0f;
    static constexpr float NEAR_PLANE = 0.3f;
    static constexpr float FAR_PLANE  = 220.0f;

    void reset();
    void orbit(float dYaw, float dPitch);
    void zoom(float delta);
    // Move the target on the ground, relative to the view direction.
    // Returns true if this switched off follow mode.
    bool move(float forward, float right);
    void update(const Farmer &farmer, float dt);

    bool following() const { return m_follow; }
    void setFollow(bool on) { m_follow = on; }
    float distance() const { return m_dist; }

    // Fill the view basis and return view and projection matrices.
    CameraView view() const;
    glm::mat4 viewMatrix() const;
    glm::mat4 projection(float aspect) const;

private:
    float m_yaw = 0.0f, m_pitch = 0.32f, m_dist = 28.0f;
    float m_tx = 0.0f, m_ty = 1.0f, m_tz = -2.0f;
    bool  m_follow = false;
};

} // namespace dk
