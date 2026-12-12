// Finds the shaders/ and assets/ folders whether the program is started from
// the build folder, the project root or anywhere else.
#pragma once

#include <string>

namespace dk {

// Call once at start-up with argv[0].
void initPaths(const char *argv0);

// Full path of a file under the data root, e.g. dataPath("shaders/scene.vert").
std::string dataPath(const std::string &relative);

// Read a whole text file. Returns false if it cannot be opened.
bool readTextFile(const std::string &path, std::string &out);

} // namespace dk
