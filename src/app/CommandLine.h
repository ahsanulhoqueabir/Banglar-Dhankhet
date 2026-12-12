// Command-line options (handy for capturing figures for a report).
#pragma once

#include <string>

namespace dk {

struct Options {
    bool  hasTime = false;
    float time = 6.0f;
    int   weather = -1;         // -1 = default (clear); else a WeatherState
    int   crop = -1;            // -1 = default
    bool  paused = false;
    bool  noHelp = false;
    std::string screenshot;     // render one frame to this file and exit
    int   width = 1280, height = 720;
    bool  hasView = false;      // --view: orbit camera target, angles and distance
    float viewX = 0, viewZ = 0, viewYaw = 0, viewPitch = 0.3f, viewDist = 60.0f;
    bool  hasWalk = false;      // --walk: first-person start position and view
    float walkX = 0, walkZ = 0, walkYaw = 0, walkPitch = 0;
    bool  overview = false;     // start in the orbit camera (also implied by --view)
    bool  noAudio = false;
};

// Returns false if the program should exit (bad option or --help).
bool parseCommandLine(int argc, char **argv, Options &out);
void printUsage();

} // namespace dk
