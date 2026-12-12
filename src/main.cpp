// Banglar Dhankhet - A Day in the Rice Fields of Bangladesh
//
// Entry point: read the command line, find the data folders and run the app.
// See README.md for controls and build instructions.

#include "app/Application.h"
#include "app/CommandLine.h"
#include "core/Paths.h"

int main(int argc, char **argv) {
    dk::Options options;
    if (!dk::parseCommandLine(argc, argv, options)) return 0;
    dk::initPaths(argc > 0 ? argv[0] : nullptr);
    dk::Application app;
    return app.run(options);
}
