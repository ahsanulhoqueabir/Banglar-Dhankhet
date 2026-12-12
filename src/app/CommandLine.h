// Command-line options (handy for capturing figures for a report).
#pragma once

#include <string>

namespace dk {

struct Options {
    bool  hasTime = false;
    float time = 6.0f;
    bool  rain = false;
    int   crop = -1;            // -1 = default
    bool  paused = false;
    bool  noHelp = false;
    std::string screenshot;     // render one frame to this file and exit
    int   width = 1280, height = 720;
    bool  hasView = false;      // --view: orbit camera target, angles and distance
    float viewX = 0, viewZ = 0, viewYaw = 0, viewPitch = 0.3f, viewDist = 60.0f;
};

// Returns false if the program should exit (bad option or --help).
bool parseCommandLine(int argc, char **argv, Options &out);
void printUsage();

} // namespace dk
