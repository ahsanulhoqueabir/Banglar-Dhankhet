// The visitor, walking through the village in first person.
//
// The body is an upright capsule (0.3 m radius, eyes at 1.65 m) that follows
// the ground. Steps up onto ridges and the bridge are smoothed so the view
// glides instead of jumping, and the walking speed depends on the surface:
// slow in paddy water and mud, normal on grass and the ridges. A gentle head
// bob and sway scale with speed, and every footfall reports the surface so
// the right footstep sound can be played.
#pragma once

#include "gameplay/Camera.h"
#include "gameplay/Collision.h"

#include <glm/glm.hpp>

#include <vector>

namespace dk {

struct PlayerInput {
    float forward = 0.0f, right = 0.0f;   // -1..1
    bool  run = false, crouch = false, jump = false;
    float lookX = 0.0f, lookY = 0.0f;     // radians this frame (already scaled)
};

struct PlayerSettings {
    float fovDeg  = 75.0f;
    bool  headBob = true;
};

struct FootstepEvent {
    Surface surface;
    float   strength;
    float   side;
};

class Player : public Camera {
public:
    static constexpr float RADIUS     = 0.30f;
    static constexpr float EYE_HEIGHT = 1.65f;
    static constexpr float CROUCH_EYE = 1.05f;
    static constexpr float WALK_SPEED = 1.4f;    // m/s
    static constexpr float RUN_SPEED  = 3.5f;
    static constexpr float CROUCH_SPEED = 0.8f;
    static constexpr float STEP_UP    = 0.55f;   // highest step taken without jumping
    static constexpr float JUMP_SPEED = 3.3f;    // about 0.55 m high
    static constexpr float GRAVITY    = 9.81f;

    // Stand at (x, z) facing yaw/pitch (degrees). Yaw follows the orbit
    // camera: 0 looks north (-z), 90 looks west (-x).
    void place(float x, float z, float yawDeg, float pitchDeg, const World &world,
               const Collision &collision);
    void update(const PlayerInput &in, float dt, const World &world, const Collision &collision);

    // Footsteps since the last call.
    std::vector<FootstepEvent> takeFootsteps();

    glm::vec3 feet() const { return m_pos; }
    float yaw() const { return m_yaw; }
    float pitch() const { return m_pitch; }
    float speed() const { return glm::length(m_vel); }
    const GroundInfo &ground() const { return m_ground; }
    bool running() const { return m_running; }

    CameraView view() const override;
    glm::mat4 viewMatrix() const override;
    glm::mat4 projection(float aspect) const override;

    PlayerSettings settings;

private:
    glm::vec3 eye() const;
    glm::vec3 forwardDir() const;

    glm::vec3 m_pos{0.0f};       // feet
    glm::vec2 m_vel{0.0f};       // horizontal velocity
    float m_vy = 0.0f;           // vertical velocity while in the air
    bool  m_airborne = false;
    float m_yaw = 0.0f, m_pitch = 0.0f;
    float m_eyeY = 0.0f;         // smoothed eye height (world)
    float m_crouch = 0.0f;       // 0 standing .. 1 crouched
    float m_bobPhase = 0.0f, m_bobAmount = 0.0f;
    bool  m_running = false;
    GroundInfo m_ground;
    std::vector<FootstepEvent> m_steps;
};

} // namespace dk
