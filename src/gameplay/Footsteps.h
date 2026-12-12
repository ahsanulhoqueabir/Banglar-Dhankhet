// Footstep sounds. Every surface has a few variations that are synthesised
// at start-up from filtered noise and decaying tones (no audio files), and
// each step is played with a slightly different pitch and volume so that
// walking never sounds like a loop.
#pragma once

#include "gameplay/Collision.h"

namespace dk {

class Audio;

class Footsteps {
public:
    void init(Audio &audio);
    // One footstep. strength: 0..1 (walking ~0.6, running 1, landing 1.2).
    // side: -1 left foot, +1 right foot (a small stereo offset).
    void step(Surface surface, float strength, float side);

    float volume = 0.8f;

private:
    static constexpr int VARIANTS = 4;
    static constexpr int SURFACES = 6;
    Audio *m_audio = nullptr;
    int    m_sounds[SURFACES][VARIANTS] = {};
    int    m_last[SURFACES] = {};
    int    m_counter = 0;
};

} // namespace dk
