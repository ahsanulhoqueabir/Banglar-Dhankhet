// Information points: short English notes about the things a visitor sees.
// They appear as a card when you walk close, and double as the stops of the
// quick tour (T jumps to the next stop).
#pragma once

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace dk {

struct InfoPoint {
    std::string title;
    std::string text;          // may depend on the crop stage
    glm::vec2   pos;           // what the note is about
    glm::vec2   stand;         // a good place to stand and look
    float       yawDeg = 0;    // looking at pos from stand
    float       radius = 7.0f; // card shows within this distance
};

// Built from the field layout; the text for the rice depends on the crop stage.
std::vector<InfoPoint> makeInfoPoints(int cropStage);

} // namespace dk
