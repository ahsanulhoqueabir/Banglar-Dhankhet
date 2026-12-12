// Small maths helpers shared by every module.
#pragma once

#include <algorithm>
#include <cmath>

namespace dk {

constexpr float PI      = 3.14159265358979f;
constexpr float DEG2RAD = PI / 180.0f;
constexpr float RAD2DEG = 180.0f / PI;

inline float clampf(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

// Smoothstep from 0 to 1.
inline float smooth01(float t) {
    t = clampf(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Frame-rate independent exponential approach towards a target.
inline float approach(float cur, float target, float rate, float dt) {
    return cur + (target - cur) * (1.0f - std::exp(-rate * dt));
}

// Deterministic pseudo-random number in [0,1) from an integer index, so every
// plant, star and raindrop is identical on every run.
inline float hash01(int i) {
    float v = std::sin(i * 12.9898f) * 43758.5453f;
    return v - std::floor(v);
}

inline void lerp3(const float a[3], const float b[3], float t, float out[3]) {
    for (int i = 0; i < 3; ++i) out[i] = lerpf(a[i], b[i], t);
}

inline void normalize3(float v[3]) {
    float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (len > 1e-6f) { v[0] /= len; v[1] /= len; v[2] /= len; }
}

inline float wrapHour(float h) {
    while (h >= 24.0f) h -= 24.0f;
    while (h < 0.0f)   h += 24.0f;
    return h;
}

} // namespace dk
