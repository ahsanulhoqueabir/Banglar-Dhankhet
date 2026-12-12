// Small building blocks for synthesising sounds in code (no audio files):
// a repeatable noise source, one-pole filters and envelopes. Sample rate is
// fixed at 44.1 kHz, matching platform/Audio.
#pragma once

#include "core/MathUtil.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace dk {
namespace synth {

constexpr float SR = 44100.0f;

// Deterministic noise, so every run sounds the same.
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed * 747796405u + 2891336453u) {}
    float next() {                                  // -1..1
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return (s & 0xFFFFFF) / 8388607.5f - 1.0f;
    }
    float uni() { return next() * 0.5f + 0.5f; }   // 0..1
};

// One-pole low-pass filter; high-pass is the input minus the low-pass.
struct OnePole {
    float a = 0.0f, z = 0.0f;
    explicit OnePole(float cutoff) : a(1.0f - std::exp(-2.0f * PI * cutoff / SR)) {}
    float lp(float x) { z += a * (x - z); return z; }
    float hp(float x) { return x - lp(x); }
};

inline std::vector<float> buffer(float seconds) {
    return std::vector<float>(static_cast<size_t>(seconds * SR), 0.0f);
}

// Fast attack, exponential decay.
inline float env(float t, float attack, float decay) {
    if (t < 0.0f) return 0.0f;
    return (t < attack ? t / attack : 1.0f) * std::exp(-(t - std::min(t, attack)) / decay);
}

// Scale so the loudest sample is 'peak', and fade the very end to avoid a click.
inline void normalise(std::vector<float> &b, float peak) {
    float m = 1e-6f;
    for (float v : b) m = std::max(m, std::fabs(v));
    for (float &v : b) v *= peak / m;
    size_t fade = std::min<size_t>(b.size(), 256);
    for (size_t i = 0; i < fade; ++i) b[b.size() - 1 - i] *= static_cast<float>(i) / static_cast<float>(fade);
}

// Turn a buffer into a seamless loop: the last 'overlap' seconds fade into the
// first ones, and are then removed.
inline void makeLoop(std::vector<float> &b, float overlap) {
    size_t n = static_cast<size_t>(overlap * SR);
    if (b.size() <= 2 * n) return;
    size_t len = b.size() - n;
    for (size_t i = 0; i < n; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(n);
        b[i] = b[i] * t + b[len + i] * (1.0f - t);
    }
    b.resize(len);
}

} // namespace synth
} // namespace dk
