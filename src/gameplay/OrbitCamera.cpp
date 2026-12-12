#include "gameplay/OrbitCamera.h"

#include "core/MathUtil.h"

#include <glm/gtc/matrix_transform.hpp>

namespace dk {

void OrbitCamera::reset() {
    m_yaw = 0.55f; m_pitch = 0.30f; m_dist = 62.0f;
    m_tx = 32.0f; m_ty = 1.0f;     m_tz = 8.0f;
    m_follow = false;
}

void OrbitCamera::set(float x, float z, float yawDeg, float pitchDeg, float dist) {
    m_tx = x; m_tz = z;
    m_yaw = yawDeg * DEG2RAD;
    m_pitch = clampf(pitchDeg * DEG2RAD, MIN_PITCH, MAX_PITCH);
    m_dist = clampf(dist, MIN_DIST, MAX_DIST);
    m_follow = false;
}

void OrbitCamera::orbit(float dYaw, float dPitch) {
    m_yaw += dYaw;
    m_pitch = clampf(m_pitch + dPitch, MIN_PITCH, MAX_PITCH);
}

void OrbitCamera::zoom(float delta) {
    m_dist = clampf(m_dist + delta, MIN_DIST, MAX_DIST);
}

bool OrbitCamera::move(float forward, float right) {
    float sy = std::sin(m_yaw), cy = std::cos(m_yaw);
    m_tx += -sy * forward + cy * right;
    m_tz += -cy * forward - sy * right;
    m_tx = clampf(m_tx, -200.0f, 200.0f);
    m_tz = clampf(m_tz, -200.0f, 200.0f);
    bool wasFollowing = m_follow;
    m_follow = false;
    return wasFollowing;
}

void OrbitCamera::update(const Farmer &farmer, float dt) {
    if (!m_follow) return;               // ease the camera onto the farmer
    m_tx = approach(m_tx, farmer.x, 3.0f, dt);
    m_tz = approach(m_tz, farmer.z, 3.0f, dt);
}

CameraView OrbitCamera::view() const {
    float cp = std::cos(m_pitch), sp = std::sin(m_pitch);
    float cy = std::cos(m_yaw),   sy = std::sin(m_yaw);
    CameraView v;
    v.eye[0] = m_tx + m_dist * cp * sy;
    v.eye[1] = m_ty + m_dist * sp;
    v.eye[2] = m_tz + m_dist * cp * cy;
    v.right[0] = cy;        v.right[1] = 0.0f; v.right[2] = -sy;
    v.up[0]    = -sp * sy;  v.up[1]    = cp;   v.up[2]    = -sp * cy;
    v.target[0] = m_tx; v.target[1] = m_ty; v.target[2] = m_tz;
    return v;
}

glm::mat4 OrbitCamera::viewMatrix() const {
    CameraView v = view();
    return glm::lookAt(glm::vec3(v.eye[0], v.eye[1], v.eye[2]),
                       glm::vec3(m_tx, m_ty, m_tz), glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 OrbitCamera::projection(float aspect) const {
    return glm::perspective(glm::radians(FOV_DEG), aspect, NEAR_PLANE, FAR_PLANE);
}

} // namespace dk
