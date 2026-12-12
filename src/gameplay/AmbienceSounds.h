// Synthesised ambient sounds: seamless loops (wind, rain, running water,
// pond, crickets, frogs) and short bird calls. No audio files are used.
#pragma once

#include <vector>

namespace dk {

enum class AmbientLoop { Wind, Rain, Canal, Pond, Crickets, Frogs, Count };
enum class BirdCall { Bulbul, MagpieRobin, Crow, Dove, Koel, Count };

// Mono samples at 44.1 kHz in -1..1. Loops end where they begin.
std::vector<float> makeAmbientLoop(AmbientLoop kind);
std::vector<float> makeBirdCall(BirdCall kind, int variant);

} // namespace dk
