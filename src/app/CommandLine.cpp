#include "app/CommandLine.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace dk {

void printUsage() {
    std::printf(
        "Usage: dhankhet [options]\n"
        "  --time H          start at hour H (0-24), e.g. --time 18.5\n"
        "  --rain            start with monsoon rain\n"
        "  --weather W       start with clear, cloudy, rain or fog\n"
        "  --crop N          crop stage: 0 seedlings, 1 growing, 2 ripe\n"
        "  --paused          start with time paused\n"
        "  --no-help         start with the controls panel hidden\n"
        "  --size WxH        window size, e.g. --size 1920x1080\n"
        "  --overview        start in the overview (orbit) camera instead of walking\n"
        "  --view X,Z,YAW,PITCH,DIST   start the overview camera looking at (X, Z)\n"
        "                    from YAW/PITCH (degrees) at DIST metres\n"
        "  --walk X,Z,YAW,PITCH        start walking at (X, Z), looking towards\n"
        "                    YAW/PITCH (degrees; yaw 0 = north, 90 = west)\n"
        "  --no-audio        start with sound off\n"
        "  --screenshot F    render one frame to F (.png or .bmp) and exit\n"
        "  --help            show this list\n");
}

bool parseCommandLine(int argc, char **argv, Options &o) {
    for (int i = 1; i < argc; ++i) {
        const char *a = argv[i];
        bool hasNext = (i + 1 < argc);
        if (!std::strcmp(a, "--time") && hasNext) {
            o.hasTime = true;
            o.time = static_cast<float>(std::atof(argv[++i]));
        } else if (!std::strcmp(a, "--rain")) {
            o.weather = 2;
        } else if (!std::strcmp(a, "--weather") && hasNext) {
            const char *v = argv[++i];
            if      (!std::strcmp(v, "clear"))  o.weather = 0;
            else if (!std::strcmp(v, "cloudy")) o.weather = 1;
            else if (!std::strcmp(v, "rain"))   o.weather = 2;
            else if (!std::strcmp(v, "fog"))    o.weather = 3;
            else {
                std::printf("Bad --weather value, expected clear, cloudy, rain or fog\n");
                return false;
            }
        } else if (!std::strcmp(a, "--crop") && hasNext) {
            o.crop = std::max(0, std::min(2, std::atoi(argv[++i])));
        } else if (!std::strcmp(a, "--paused")) {
            o.paused = true;
        } else if (!std::strcmp(a, "--no-help")) {
            o.noHelp = true;
        } else if (!std::strcmp(a, "--size") && hasNext) {
            int w = 0, h = 0;
            if (std::sscanf(argv[++i], "%dx%d", &w, &h) == 2 && w >= 320 && h >= 240) {
                o.width = w; o.height = h;
            } else {
                std::printf("Bad --size value, expected WxH such as 1280x720\n");
                return false;
            }
        } else if (!std::strcmp(a, "--view") && hasNext) {
            if (std::sscanf(argv[++i], "%f,%f,%f,%f,%f", &o.viewX, &o.viewZ, &o.viewYaw,
                            &o.viewPitch, &o.viewDist) != 5) {
                std::printf("Bad --view value, expected X,Z,YAW,PITCH,DIST\n");
                return false;
            }
            o.hasView = true;
        } else if (!std::strcmp(a, "--walk") && hasNext) {
            if (std::sscanf(argv[++i], "%f,%f,%f,%f", &o.walkX, &o.walkZ, &o.walkYaw,
                            &o.walkPitch) != 4) {
                std::printf("Bad --walk value, expected X,Z,YAW,PITCH\n");
                return false;
            }
            o.hasWalk = true;
        } else if (!std::strcmp(a, "--overview")) {
            o.overview = true;
        } else if (!std::strcmp(a, "--no-audio")) {
            o.noAudio = true;
        } else if (!std::strcmp(a, "--screenshot") && hasNext) {
            o.screenshot = argv[++i];
        } else if (!std::strcmp(a, "--help") || !std::strcmp(a, "-h")) {
            printUsage();
            return false;
        } else {
            std::printf("Unknown option: %s\n", a);
            printUsage();
            return false;
        }
    }
    return true;
}

} // namespace dk
