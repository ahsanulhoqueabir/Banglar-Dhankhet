#include "gameplay/Footsteps.h"

#include "core/MathUtil.h"
#include "platform/Audio.h"

#include <cmath>
#include <cstdint>
#include <vector>

namespace dk {
namespace {

constexpr float SR = static_cast<float>(Audio::SAMPLE_RATE);

// Small deterministic noise source so the sounds are the same on every run.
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

std::vector<float> buffer(float seconds) {
    return std::vector<float>(static_cast<size_t>(seconds * SR), 0.0f);
}

// Fast attack, exponential decay.
float env(float t, float attack, float decay) {
    if (t < 0.0f) return 0.0f;
    return (t < attack ? t / attack : 1.0f) * std::exp(-(t - std::min(t, attack)) / decay);
}

void normalise(std::vector<float> &b, float peak) {
    float m = 1e-6f;
    for (float v : b) m = std::max(m, std::fabs(v));
    for (float &v : b) v *= peak / m;
    // Short fade-out so the end never clicks.
    size_t fade = std::min<size_t>(b.size(), 256);
    for (size_t i = 0; i < fade; ++i) b[b.size() - 1 - i] *= static_cast<float>(i) / static_cast<float>(fade);
}

// Grass: a soft rustle of thin blades, a few overlapping high crackles.
std::vector<float> grass(Rng &r) {
    auto b = buffer(0.28f);
    OnePole lo(5200.0f), hi(1400.0f);
    float t1 = 0.0f, t2 = 0.025f + 0.03f * r.uni(), t3 = 0.06f + 0.03f * r.uni();
    for (size_t i = 0; i < b.size(); ++i) {
        float t = static_cast<float>(i) / SR;
        float e = env(t - t1, 0.006f, 0.035f) + 0.8f * env(t - t2, 0.008f, 0.05f) +
                  0.5f * env(t - t3, 0.01f, 0.06f);
        float n = hi.hp(lo.lp(r.next()));
        b[i] = n * e * (0.7f + 0.3f * r.uni());
    }
    normalise(b, 0.55f);
    return b;
}

// Dry, packed earth on the ridges: a low heel thud and a gritty scrape.
std::vector<float> soil(Rng &r) {
    auto b = buffer(0.22f);
    OnePole lo(2600.0f), hi(500.0f);
    float f = 70.0f + 25.0f * r.uni(), ph = 0.0f;
    float grit = 0.02f + 0.015f * r.uni();
    for (size_t i = 0; i < b.size(); ++i) {
        float t = static_cast<float>(i) / SR;
        ph += 2.0f * PI * f * (1.0f + 0.6f * std::exp(-t / 0.01f)) / SR;
        float thud = std::sin(ph) * env(t, 0.003f, 0.035f);
        float n = hi.hp(lo.lp(r.next()));
        float crunch = n * (env(t, 0.002f, 0.025f) + 0.7f * env(t - grit, 0.004f, 0.045f));
        if (r.uni() < 0.004f) crunch += r.next() * 1.5f * env(t, 0.0f, 0.08f);   // small grains
        b[i] = 0.9f * thud + 0.6f * crunch;
    }
    normalise(b, 0.6f);
    return b;
}

// Wet mud: a dull, low squelch with a sucking release as the foot lifts.
std::vector<float> mud(Rng &r) {
    auto b = buffer(0.42f);
    OnePole lo(700.0f), lo2(1800.0f);
    float ph = 0.0f, release = 0.17f + 0.06f * r.uni();
    for (size_t i = 0; i < b.size(); ++i) {
        float t = static_cast<float>(i) / SR;
        float sweep = 320.0f - 200.0f * std::min(1.0f, t / 0.12f);
        ph += 2.0f * PI * sweep / SR;
        float body = lo.lp(r.next()) * 3.0f * env(t, 0.008f, 0.07f);
        float squelch = std::sin(ph + 2.5f * lo2.lp(r.next())) * env(t, 0.01f, 0.06f);
        float suck = std::sin(2.0f * PI * (500.0f + 900.0f * (t - release)) * (t - release)) *
                     env(t - release, 0.004f, 0.03f);
        b[i] = body + 0.6f * squelch + 0.45f * suck;
    }
    normalise(b, 0.6f);
    return b;
}

// Shallow water: a splash of bright noise and a scatter of small droplets.
std::vector<float> water(Rng &r) {
    auto b = buffer(0.55f);
    OnePole lo(4200.0f), hi(700.0f);
    struct Drop { float t, f, a; };
    std::vector<Drop> drops;
    for (int k = 0; k < 9; ++k)
        drops.push_back({0.04f + 0.3f * r.uni(), 900.0f + 2400.0f * r.uni(), 0.2f + 0.5f * r.uni()});
    for (size_t i = 0; i < b.size(); ++i) {
        float t = static_cast<float>(i) / SR;
        float n = hi.hp(lo.lp(r.next()));
        float s = n * (env(t, 0.012f, 0.09f) + 0.4f * env(t - 0.05f, 0.02f, 0.12f));
        for (const Drop &d : drops) {
            float dt = t - d.t;
            if (dt < 0.0f || dt > 0.05f) continue;
            float f = d.f * (1.0f + 2.5f * dt);           // droplets chirp upwards
            s += d.a * std::sin(2.0f * PI * f * dt) * env(dt, 0.001f, 0.012f);
        }
        b[i] = s;
    }
    normalise(b, 0.6f);
    return b;
}

// Bamboo deck: a hollow knock (a few resonant partials) and a light creak.
std::vector<float> wood(Rng &r) {
    auto b = buffer(0.3f);
    OnePole hi(1500.0f);
    float base = 190.0f + 50.0f * r.uni();
    const float partial[4] = {1.0f, 2.32f, 4.1f, 6.3f};
    const float amp[4] = {1.0f, 0.55f, 0.3f, 0.15f};
    for (size_t i = 0; i < b.size(); ++i) {
        float t = static_cast<float>(i) / SR;
        float s = 0.0f;
        for (int k = 0; k < 4; ++k)
            s += amp[k] * std::sin(2.0f * PI * base * partial[k] * t) * env(t, 0.001f, 0.07f / (1 + k));
        s += 0.5f * hi.hp(r.next()) * env(t, 0.0005f, 0.006f);   // contact click
        s += 0.12f * std::sin(2.0f * PI * (95.0f + 20.0f * std::sin(t * 40.0f)) * t) *
             env(t - 0.05f, 0.03f, 0.08f);                           // creak
        b[i] = s;
    }
    normalise(b, 0.6f);
    return b;
}

// Brick: a short, hard tap with a little grit.
std::vector<float> brick(Rng &r) {
    auto b = buffer(0.16f);
    OnePole hi(1200.0f), lo(6000.0f);
    float f = 110.0f + 30.0f * r.uni();
    for (size_t i = 0; i < b.size(); ++i) {
        float t = static_cast<float>(i) / SR;
        float tap = hi.hp(lo.lp(r.next())) * env(t, 0.0008f, 0.012f);
        float body = std::sin(2.0f * PI * f * t) * env(t, 0.002f, 0.025f);
        float grit = 0.3f * hi.hp(r.next()) * env(t - 0.012f, 0.003f, 0.03f);
        b[i] = tap + 0.7f * body + grit;
    }
    normalise(b, 0.55f);
    return b;
}

} // namespace

void Footsteps::init(Audio &audio) {
    m_audio = &audio;
    using Maker = std::vector<float> (*)(Rng &);
    const Maker makers[SURFACES] = {grass, soil, mud, water, wood, brick};
    for (int s = 0; s < SURFACES; ++s) {
        for (int v = 0; v < VARIANTS; ++v) {
            Rng r(static_cast<uint32_t>(s * 97 + v * 13 + 1));
            m_sounds[s][v] = audio.addSound(makers[s](r));
        }
    }
}

void Footsteps::step(Surface surface, float strength, float side) {
    if (!m_audio || !m_audio->available()) return;
    int s = static_cast<int>(surface);
    ++m_counter;
    // Never the same variation twice in a row.
    int v = (m_last[s] + 1 + static_cast<int>(hash01(m_counter) * (VARIANTS - 1))) % VARIANTS;
    m_last[s] = v;
    float pitch = 0.92f + 0.16f * hash01(m_counter * 3 + 1);
    float gain = volume * clampf(strength, 0.0f, 1.5f) * (0.85f + 0.3f * hash01(m_counter * 5 + 2));
    m_audio->play(m_sounds[s][v], gain, pitch, 0.12f * side);
}

} // namespace dk
