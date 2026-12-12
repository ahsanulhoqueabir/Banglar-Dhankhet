// Ambient soundscape: wind, rain, the canal, the pond, crickets, frogs and
// birds. The loops are synthesised at start-up (see AmbienceSounds) and their
// loudness follows the weather, the time of day and where the listener is.
#pragma once

#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

#include "world/World.h"

namespace dk {

class Audio;

class Ambience {
public:
    void init(Audio &audio);
    // listener: ground position; right: unit vector pointing to the listener's right (x, z).
    void update(float dt, const World &world, glm::vec3 listener, glm::vec2 right);

    float volume = 0.8f;

private:
    Audio *m_audio = nullptr;
    int m_loop[6] = {};
    std::vector<int> m_birds[5];
    float m_birdTimer = 3.0f;
    std::uint32_t m_rng = 0x1234abcd;
    float rand01();
};

} // namespace dk
