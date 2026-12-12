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
};

// Returns false if the program should exit (bad option or --help).
bool parseCommandLine(int argc, char **argv, Options &out);
void printUsage();

} // namespace dk
