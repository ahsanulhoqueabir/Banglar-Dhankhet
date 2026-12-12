#include "gameplay/AmbienceSounds.h"

#include "core/MathUtil.h"
#include "core/Synth.h"

#include <cmath>

namespace dk {
namespace {

using namespace synth;

// A smooth slow random curve in 0..1 made from a few sines (cheap gusts).
float wander(float t, float seed, float rate) {
    return 0.5f + 0.5f * (0.6f * std::sin(t * rate + seed) + 0.4f * std::sin(t * rate * 2.3f + seed * 1.7f));
}

// Wind: low rumble and a airy hiss, both swelling and fading in gusts.
std::vector<float> wind() {
    const float LEN = 10.0f, OV = 1.5f;
    auto b = buffer(LEN + OV);
    Rng r(11);
    OnePole low(260.0f), mid(900.0f), air(3500.0f), airHi(900.0f);
    for (size_t i = 0; i < b.size(); ++i) {
        float t = static_cast<float>(i) / SR;
        float n = r.next();
        float gust = wander(t, 1.0f, 0.9f);
        float swell = wander(t, 4.0f, 0.37f);
        float rumble = low.lp(n) * 3.2f;
        float body = (mid.lp(n) - low.z) * 1.6f * (0.4f + 0.6f * gust);
        float hiss = airHi.hp(air.lp(n)) * 1.2f * gust * gust;
        b[i] = (rumble * (0.5f + 0.5f * swell) + body + hiss);
    }
    makeLoop(b, OV);
    normalise(b, 0.9f);
    return b;
}

// Rain: dense soft noise with scattered sharper drops hitting leaves and water.
std::vector<float> rain() {
    const float LEN = 6.0f, OV = 1.0f;
    auto b = buffer(LEN + OV);
    Rng r(23);
    OnePole lo(9000.0f), hi(1200.0f), drop(5200.0f);
    float click = 0.0f;
    for (size_t i = 0; i < b.size(); ++i) {
        float n = hi.hp(lo.lp(r.next()));
        if (r.uni() < 0.0014f) click = 0.6f + 0.6f * r.uni();         // a drop hits something
        click *= 0.965f;
        float tick = drop.hp(r.next()) * click;
        b[i] = n * 0.55f + tick * 0.9f;
    }
    makeLoop(b, OV);
    normalise(b, 0.85f);
    return b;
}

// Running water in the canal: bubbling noise with a changing band of
// frequencies, gurgles that chirp upwards, and a steady low flow.
std::vector<float> canal() {
    const float LEN = 8.0f, OV = 1.2f;
    auto b = buffer(LEN + OV);
    Rng r(31);
    OnePole flow(700.0f), shape(2400.0f), shapeHi(350.0f);
    struct Gurgle { float t, f, a; };
    std::vector<Gurgle> g;
    for (int k = 0; k < 40; ++k)
        g.push_back({r.uni() * (LEN + OV), 500.0f + 1500.0f * r.uni(), 0.15f + 0.4f * r.uni()});
    for (size_t i = 0; i < b.size(); ++i) {
        float t = static_cast<float>(i) / SR;
        float n = r.next();
        float band = shapeHi.hp(shape.lp(n)) * (0.6f + 0.4f * wander(t, 2.0f, 2.1f));
        float s = flow.lp(n) * 1.6f + band * 1.1f;
        for (const Gurgle &q : g) {
            float dt = t - q.t;
            if (dt < 0.0f || dt > 0.12f) continue;
            float f = q.f * (1.0f + 3.5f * dt);
            s += q.a * std::sin(2.0f * PI * f * dt) * env(dt, 0.004f, 0.025f);
        }
        b[i] = s;
    }
    makeLoop(b, OV);
    normalise(b, 0.8f);
    return b;
}

// The pond: quiet and still, with the odd soft lap and a drop.
std::vector<float> pond() {
    const float LEN = 9.0f, OV = 1.2f;
    auto b = buffer(LEN + OV);
    Rng r(41);
    OnePole lo(600.0f), mid(1600.0f);
    struct Lap { float t, f, a; };
    std::vector<Lap> laps;
    for (int k = 0; k < 14; ++k) laps.push_back({r.uni() * (LEN + OV), 260.0f + 700.0f * r.uni(), 0.3f + 0.7f * r.uni()});
    for (size_t i = 0; i < b.size(); ++i) {
        float t = static_cast<float>(i) / SR;
        float n = r.next();
        float s = lo.lp(n) * 0.5f + (mid.lp(n) - lo.z) * 0.15f * wander(t, 3.0f, 1.3f);
        for (const Lap &q : laps) {
            float dt = t - q.t;
            if (dt < 0.0f || dt > 0.5f) continue;
            float f = q.f * (1.0f + 1.4f * dt);
            s += q.a * 0.5f * std::sin(2.0f * PI * f * dt) * env(dt, 0.006f, 0.09f);
        }
        b[i] = s;
    }
    makeLoop(b, OV);
    normalise(b, 0.6f);
    return b;
}

// Crickets: a chorus of voices, each repeating a short burst of fast pulses
// at around 4.5 kHz, all at slightly different pitches and speeds.
std::vector<float> crickets() {
    const float LEN = 8.0f, OV = 1.0f;
    auto b = buffer(LEN + OV);
    Rng r(53);
    struct Voice { float f, rate, phase, pulseRate, a; };
    std::vector<Voice> v;
    for (int k = 0; k < 9; ++k)
        v.push_back({3900.0f + 1300.0f * r.uni(), 2.2f + 2.2f * r.uni(), r.uni(), 28.0f + 12.0f * r.uni(), 0.5f + 0.5f * r.uni()});
    float ph[9] = {};
    for (size_t i = 0; i < b.size(); ++i) {
        float t = static_cast<float>(i) / SR;
        float s = 0.0f;
        for (size_t k = 0; k < v.size(); ++k) {
            const Voice &c = v[k];
            float cyc = std::fmod(t * c.rate + c.phase, 1.0f);              // the chirp repeats
            float burst = (cyc < 0.32f) ? std::sin(PI * cyc / 0.32f) : 0.0f;   // chirp envelope
            float pulse = std::max(0.0f, std::sin(2.0f * PI * c.pulseRate * t));
            ph[k] += 2.0f * PI * c.f / SR;
            s += c.a * burst * pulse * std::sin(ph[k]) * 0.35f;
        }
        b[i] = s;
    }
    makeLoop(b, OV);
    normalise(b, 0.6f);
    return b;
}

// A frog chorus: overlapping croaks, each a low buzzing "rrrib" with a
// rising second pulse, with different frogs at different pitches.
std::vector<float> frogs() {
    const float LEN = 9.0f, OV = 1.2f;
    auto b = buffer(LEN + OV);
    Rng r(67);
    OnePole smooth(2200.0f);
    struct Croak { float t, f, dur, a; int pulses; };
    std::vector<Croak> c;
    for (int k = 0; k < 22; ++k)
        c.push_back({r.uni() * (LEN + OV), 230.0f + 330.0f * r.uni(), 0.18f + 0.22f * r.uni(), 0.3f + 0.7f * r.uni(), 1 + static_cast<int>(r.uni() * 2.99f)});
    for (size_t i = 0; i < b.size(); ++i) {
        float t = static_cast<float>(i) / SR;
        float s = 0.0f;
        for (const Croak &q : c) {
            for (int p = 0; p < q.pulses; ++p) {
                float dt = t - (q.t + p * (q.dur + 0.05f));
                if (dt < 0.0f || dt > q.dur) continue;
                float u = dt / q.dur;
                float f = q.f * (1.0f + 0.35f * u);
                float buzz = (std::sin(2.0f * PI * f * dt) + 0.6f * std::sin(4.0f * PI * f * dt) + 0.3f * std::sin(6.0f * PI * f * dt))
                             * (0.6f + 0.4f * std::sin(2.0f * PI * 90.0f * dt));      // the throat flutters
                s += q.a * buzz * std::sin(PI * u) * 0.35f;
            }
        }
        b[i] = smooth.lp(s);
    }
    makeLoop(b, OV);
    normalise(b, 0.6f);
    return b;
}

// --- Bird calls ---------------------------------------------------------------

// A whistled note that glides from f0 to f1 with a soft envelope.
void note(std::vector<float> &b, float start, float dur, float f0, float f1, float amp,
          float vibrato = 0.0f) {
    size_t i0 = static_cast<size_t>(start * SR), n = static_cast<size_t>(dur * SR);
    float ph = 0.0f;
    for (size_t i = 0; i < n && i0 + i < b.size(); ++i) {
        float u = static_cast<float>(i) / static_cast<float>(n);
        float f = lerpf(f0, f1, u) * (1.0f + vibrato * std::sin(2.0f * PI * 28.0f * u * dur));
        ph += 2.0f * PI * f / SR;
        float e = std::sin(PI * u);
        e *= e;
        b[i0 + i] += amp * e * (std::sin(ph) + 0.18f * std::sin(2.0f * ph));
    }
}

// Bulbul: a bright, bubbly phrase of short rising and falling notes.
std::vector<float> bulbul(int variant) {
    auto b = buffer(1.1f);
    Rng r(100 + static_cast<uint32_t>(variant));
    float t = 0.0f;
    const float base = 2300.0f + 250.0f * variant;
    for (int k = 0; k < 5; ++k) {
        float f0 = base + 500.0f * r.uni(), f1 = base + 900.0f * r.uni() - 100.0f;
        float d = 0.09f + 0.07f * r.uni();
        note(b, t, d, f0, f1, 0.7f);
        t += d + 0.03f;
    }
    note(b, t, 0.2f, base + 900.0f, base + 200.0f, 0.8f);               // the trailing flourish
    normalise(b, 0.7f);
    return b;
}

// Magpie-robin: a slow, clear, melodic whistle in a few notes.
std::vector<float> magpieRobin(int variant) {
    auto b = buffer(1.8f);
    Rng r(200 + static_cast<uint32_t>(variant));
    float t = 0.0f;
    float f = 1800.0f + 150.0f * variant;
    for (int k = 0; k < 5; ++k) {
        float f1 = f * (0.75f + 0.65f * r.uni());
        float d = 0.18f + 0.15f * r.uni();
        note(b, t, d, f, f1, 0.8f, 0.01f);
        t += d + 0.08f + 0.1f * r.uni();
        f = f1;
    }
    normalise(b, 0.7f);
    return b;
}

// Crow: a rough "caw" - a buzzing tone with harmonics that sags in pitch.
std::vector<float> crow(int variant) {
    auto b = buffer(0.9f);
    Rng r(300 + static_cast<uint32_t>(variant));
    OnePole formant(1700.0f);
    int calls = 2 + variant % 2;
    for (int c = 0; c < calls; ++c) {
        float start = c * 0.38f, dur = 0.26f + 0.04f * r.uni();
        size_t i0 = static_cast<size_t>(start * SR), n = static_cast<size_t>(dur * SR);
        float ph = 0.0f;
        for (size_t i = 0; i < n && i0 + i < b.size(); ++i) {
            float u = static_cast<float>(i) / static_cast<float>(n);
            float f = 520.0f * (1.15f - 0.4f * u);
            ph += 2.0f * PI * f / SR;
            float saw = 0.0f;
            for (int h = 1; h <= 9; ++h) saw += std::sin(h * ph) / h;      // buzzy harmonic series
            float grit = 0.6f + 0.4f * std::sin(2.0f * PI * 70.0f * u * dur);
            float e = std::min(1.0f, u * 14.0f) * std::exp(-2.2f * u);
            b[i0 + i] += formant.lp(saw * grit + 0.2f * r.next()) * e * 1.8f;
        }
    }
    normalise(b, 0.7f);
    return b;
}

// Spotted dove: a soft, low, cooing "coo-coo-coo" with a gentle tremble.
std::vector<float> dove(int variant) {
    auto b = buffer(1.6f);
    float f = 560.0f + 40.0f * variant;
    for (int k = 0; k < 4; ++k) {
        float start = 0.05f + k * 0.34f, dur = k == 3 ? 0.4f : 0.26f;
        note(b, start, dur, f * 0.95f, f * (k == 3 ? 0.85f : 1.05f), k == 0 ? 0.6f : 0.85f, 0.008f);
    }
    normalise(b, 0.55f);
    return b;
}

// Koel: a rising series of loud whistles, "ku-OO, ku-OO, ku-OO".
std::vector<float> koel(int variant) {
    auto b = buffer(2.2f);
    float t = 0.0f;
    float f = 1050.0f + 80.0f * variant;
    for (int k = 0; k < 6; ++k) {
        note(b, t, 0.11f, f, f * 1.12f, 0.55f);
        note(b, t + 0.13f, 0.17f, f * 1.2f, f * 1.45f, 0.9f);
        t += 0.4f;
        f *= 1.07f;
    }
    normalise(b, 0.7f);
    return b;
}

} // namespace

std::vector<float> makeAmbientLoop(AmbientLoop kind) {
    switch (kind) {
        case AmbientLoop::Wind:     return wind();
        case AmbientLoop::Rain:     return rain();
        case AmbientLoop::Canal:    return canal();
        case AmbientLoop::Pond:     return pond();
        case AmbientLoop::Crickets: return crickets();
        case AmbientLoop::Frogs:    return frogs();
        default:                    return {};
    }
}

std::vector<float> makeBirdCall(BirdCall kind, int variant) {
    switch (kind) {
        case BirdCall::Bulbul:      return bulbul(variant);
        case BirdCall::MagpieRobin: return magpieRobin(variant);
        case BirdCall::Crow:        return crow(variant);
        case BirdCall::Dove:        return dove(variant);
        case BirdCall::Koel:        return koel(variant);
        default:                    return {};
    }
}

} // namespace dk
