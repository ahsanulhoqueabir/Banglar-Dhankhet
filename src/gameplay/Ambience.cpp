#include "gameplay/Ambience.h"

#include <algorithm>
#include <cmath>

#include "gameplay/AmbienceSounds.h"
#include "platform/Audio.h"
#include "world/FieldLayout.h"

namespace dk {

namespace {
float clamp01(float v) { return std::min(1.0f, std::max(0.0f, v)); }
float fade(float d, float near, float far) { return clamp01((far - d) / (far - near)); }
}

float Ambience::rand01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return static_cast<float>(m_rng >> 8) / 16777216.0f;
}

void Ambience::init(Audio &audio) {
    m_audio = &audio;
    if (!audio.available()) return;
    for (int i = 0; i < static_cast<int>(AmbientLoop::Count); ++i)
        m_loop[i] = audio.addLoop(audio.addSound(makeAmbientLoop(static_cast<AmbientLoop>(i))));
    for (int k = 0; k < static_cast<int>(BirdCall::Count); ++k)
        for (int v = 0; v < 3; ++v)
            m_birds[k].push_back(audio.addSound(makeBirdCall(static_cast<BirdCall>(k), v)));
}

void Ambience::update(float dt, const World &w, glm::vec3 p, glm::vec2 right) {
    if (!m_audio || !m_audio->available()) return;
    const FieldLayout &L = layout();
    const float night = w.env.night;
    const float day = 1.0f - night;
    const float rain = w.weather.rain;
    const float v = volume;

    auto set = [&](AmbientLoop k, float vol, float pan = 0.0f, float pitch = 1.0f) {
        m_audio->setLoop(m_loop[static_cast<int>(k)], vol * v, pitch, pan);
    };

    // Wind rises with the weather and a little with the height of the listener.
    set(AmbientLoop::Wind, 0.10f + 0.9f * clamp01((w.weather.wind() - 0.1f) / 0.9f) * 0.8f);
    set(AmbientLoop::Rain, rain * 0.85f);

    // Canal: loudest right beside it, panned toward the nearer bank.
    float cx = L.canalX(p.z);
    float dc = std::fabs(p.x - cx);
    float side = (cx - p.x);
    float canalPan = std::max(-1.0f, std::min(1.0f, side * right.x * 0.15f));
    set(AmbientLoop::Canal, 0.75f * fade(dc, 1.5f, 40.0f), canalPan);

    // Pond: a quieter trickle and lapping.
    glm::vec2 pc = L.pondCenter();
    float dp = std::hypot(p.x - pc.x, p.z - pc.y);
    glm::vec2 toPond = glm::vec2(pc.x - p.x, pc.y - p.z);
    float pan = dp > 0.1f ? glm::dot(glm::normalize(toPond), right) : 0.0f;
    set(AmbientLoop::Pond, 0.5f * fade(dp, 6.0f, 45.0f), pan * 0.8f);

    // Night life. Rain quietens crickets and brings the frogs out.
    float nearWater = std::max(fade(dc, 2.0f, 70.0f), fade(dp, 6.0f, 90.0f));
    set(AmbientLoop::Crickets, 0.55f * night * (1.0f - 0.7f * rain));
    set(AmbientLoop::Frogs, 0.65f * std::min(1.0f, night + 0.7f * rain) * (0.35f + 0.65f * nearWater));

    // Birds: random calls by day, most often around dawn.
    float hour = w.clock.hour;
    float dawn = std::exp(-std::pow((hour - 5.9f) / 1.3f, 2.0f));
    float activity = day * (1.0f - 0.8f * rain) * (1.0f - 0.5f * w.weather.fog) * (0.6f + 0.8f * dawn);
    m_birdTimer -= dt;
    if (m_birdTimer <= 0.0f) {
        float gap = 2.5f + 4.5f * rand01();
        m_birdTimer = gap / std::max(0.25f, activity);
        if (activity > 0.15f) {
            int kind = static_cast<int>(rand01() * 5.0f) % 5;
            if (kind == static_cast<int>(BirdCall::Koel) && dawn < 0.2f && rand01() < 0.5f) kind = 0;
            int var = static_cast<int>(rand01() * 3.0f) % 3;
            float pn = rand01() * 2.0f - 1.0f;
            float vol = (0.25f + 0.35f * rand01()) * v * std::min(1.0f, activity);
            m_audio->play(m_birds[kind][var], vol, 0.95f + 0.1f * rand01(), pn * 0.9f);
        }
    }
}

} // namespace dk
