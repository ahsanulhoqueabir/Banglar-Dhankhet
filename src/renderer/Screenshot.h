// Saves the current back buffer to a PNG (default) or BMP file.
#pragma once

#include <string>

namespace dk {

// The file type comes from the extension: ".bmp" writes a BMP, anything else PNG.
bool saveScreenshot(const std::string &path, int width, int height);

// First free name of the form dhankhet_001.png in the current folder.
std::string nextScreenshotName();

} // namespace dk
