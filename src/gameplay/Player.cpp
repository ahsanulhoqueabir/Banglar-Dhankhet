#include "gameplay/Player.h"

#include "core/MathUtil.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace dk {
namespace {
constexpr float MAX_PITCH  = 1.48f;    // just short of straight up or down
constexpr float NEAR_PLANE = 0.1f;
constexpr float FAR_PLANE  = 1500.0f;
} // namespace

void Player::place(float x, float z, float yawDeg, float pitchDeg, const World &world,
                   const Collision &collision) {
    glm::vec2 p(x, z);
    collision.resolve(p, RADIUS, world);
    m_ground = collision.ground(p, world);
    m_pos = glm::vec3(p.x, m_ground.height, p.y);
    m_yaw = yawDeg * DEG2RAD;
    m_pitch = clampf(pitchDeg * DEG2RAD, -MAX_PITCH, MAX_PITCH);
    m_vel = glm::vec2(0.0f);
    m_vy = 0.0f;
    m_airborne = false;
    m_crouch = 0.0f;
    m_eyeY = m_pos.y + EYE_HEIGHT;
}

glm::vec3 Player::forwardDir() const {
    float cp = std::cos(m_pitch);
    return glm::vec3(-std::sin(m_yaw) * cp, std::sin(m_pitch), -std::cos(m_yaw) * cp);
}

void Player::update(const PlayerInput &in, float dt, const World &world,
                    const Collision &collision) {
    if (dt <= 0.0f) return;

    // Mouse look: right turns right, down looks down.
    m_yaw -= in.lookX;
    m_pitch = clampf(m_pitch - in.lookY, -MAX_PITCH, MAX_PITCH);
    m_crouch = approach(m_crouch, in.crouch ? 1.0f : 0.0f, 10.0f, dt);

    // Wanted velocity on the ground plane.
    const glm::vec2 fwd(-std::sin(m_yaw), -std::cos(m_yaw));
    const glm::vec2 right(std::cos(m_yaw), -std::sin(m_yaw));
    glm::vec2 wish = fwd * in.forward + right * in.right;
    float wl = glm::length(wish);
    if (wl > 1.0f) wish /= wl;
    m_running = in.run && !in.crouch && in.forward > 0.0f;
    float top = in.crouch ? CROUCH_SPEED : (m_running ? RUN_SPEED : WALK_SPEED);
    top *= m_ground.speed;
    glm::vec2 target = wish * top;
    // Quick to start and stop on the ground, little control in the air.
    float accel = m_airborne ? 1.5f : (glm::length(target) > glm::length(m_vel) ? 8.0f : 11.0f);
    m_vel += (target - m_vel) * (1.0f - std::exp(-accel * dt));

    // Move, then slide along anything solid or too high to step onto.
    const glm::vec2 from(m_pos.x, m_pos.z);
    auto walkable = [&](glm::vec2 q) {
        if (collision.blocked(q)) return false;
        float h = collision.ground(q, world).height;
        return h - m_pos.y <= (m_airborne ? 0.05f : STEP_UP);
    };
    glm::vec2 to = from + m_vel * dt;
    collision.resolve(to, RADIUS, world);
    if (!walkable(to)) {
        glm::vec2 alongX(to.x, from.y), alongZ(from.x, to.y);
        if (walkable(alongX))      to = alongX;
        else if (walkable(alongZ)) to = alongZ;
        else                       to = from;
        collision.resolve(to, RADIUS, world);
        if (!walkable(to)) to = from;
    }
    glm::vec2 moved = to - from;
    m_vel = moved / dt;                       // no speed is kept when pushing a wall
    m_pos.x = to.x;
    m_pos.z = to.y;
    m_ground = collision.ground(to, world);

    // Jumping, falling and landing.
    if (in.jump && !m_airborne) {
        m_vy = JUMP_SPEED;
        m_airborne = true;
    }
    if (m_airborne) {
        m_vy -= GRAVITY * dt;
        m_pos.y += m_vy * dt;
        if (m_pos.y <= m_ground.height) {
            m_steps.push_back({m_ground.surface, clampf(-m_vy / 3.5f, 0.4f, 1.3f), 0.0f});
            m_pos.y = m_ground.height;
            m_vy = 0.0f;
            m_airborne = false;
        }
    } else if (m_pos.y - m_ground.height > 0.6f) {
        m_airborne = true;                    // stepped off something high
        m_vy = 0.0f;
    } else {
        m_pos.y = m_ground.height;
    }

    // Eyes glide up and down steps instead of jumping with the feet.
    float targetEye = m_pos.y + lerpf(EYE_HEIGHT, CROUCH_EYE, m_crouch);
    if (m_airborne) m_eyeY = targetEye;
    else m_eyeY = approach(m_eyeY, targetEye, targetEye > m_eyeY ? 9.0f : 14.0f, dt);

    // Gait: one footfall every half cycle of the bob.
    float sp = glm::length(m_vel);
    if (!m_airborne && sp > 0.15f) {
        float stepLen = lerpf(0.68f, 1.1f, clampf((sp - WALK_SPEED) / (RUN_SPEED - WALK_SPEED), 0.0f, 1.0f));
        float before = std::floor(m_bobPhase / PI);
        m_bobPhase += sp * dt / stepLen * PI;
        float after = std::floor(m_bobPhase / PI);
        if (after != before) {
            float side = (static_cast<int>(after) & 1) ? 1.0f : -1.0f;
            float strength = clampf(0.35f + 0.22f * sp, 0.35f, 1.1f) * (in.crouch ? 0.5f : 1.0f);
            m_steps.push_back({m_ground.surface, strength, side});
        }
    }
    float bobTarget = m_airborne ? 0.0f : clampf(sp / RUN_SPEED * 1.3f, 0.0f, 1.0f);
    m_bobAmount = approach(m_bobAmount, bobTarget, 6.0f, dt);
    if (m_bobPhase > 1000.0f * PI) m_bobPhase -= 1000.0f * PI;
}

std::vector<FootstepEvent> Player::takeFootsteps() {
    std::vector<FootstepEvent> out;
    out.swap(m_steps);
    return out;
}

glm::vec3 Player::eye() const {
    glm::vec3 e(m_pos.x, m_eyeY, m_pos.z);
    if (settings.headBob) {
        // Lowest at each footfall, with a slow side-to-side sway.
        float b = m_bobAmount;
        e.y += 0.035f * b * (0.5f - 0.5f * std::cos(2.0f * m_bobPhase)) - 0.02f * b;
        float sway = 0.022f * b * std::sin(m_bobPhase);
        e.x += std::cos(m_yaw) * sway;
        e.z += -std::sin(m_yaw) * sway;
    }
    return e;
}

CameraView Player::view() const {
    glm::vec3 e = eye(), f = forwardDir();
    glm::vec3 r(std::cos(m_yaw), 0.0f, -std::sin(m_yaw));
    glm::vec3 u = glm::cross(r, f);
    glm::vec3 t = e + f * 10.0f;
    CameraView v;
    for (int i = 0; i < 3; ++i) {
        v.eye[i] = e[i];
        v.right[i] = r[i];
        v.up[i] = u[i];
        v.target[i] = t[i];
    }
    return v;
}

glm::mat4 Player::viewMatrix() const {
    glm::vec3 e = eye();
    return glm::lookAt(e, e + forwardDir(), glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Player::projection(float aspect) const {
    return glm::perspective(glm::radians(settings.fovDeg), aspect, NEAR_PLANE, FAR_PLANE);
}

} // namespace dk
