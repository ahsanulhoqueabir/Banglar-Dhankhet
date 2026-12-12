#include "renderer/Screenshot.h"

#include <glad/gl.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include <cctype>
#include <cstdio>
#include <vector>

namespace dk {
namespace {
bool endsWithBmp(const std::string &path) {
    if (path.size() < 4) return false;
    std::string ext = path.substr(path.size() - 4);
    for (char &c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return ext == ".bmp";
}
} // namespace

bool saveScreenshot(const std::string &path, int width, int height) {
    if (width <= 0 || height <= 0) return false;
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    stbi_flip_vertically_on_write(1);   // OpenGL rows start at the bottom
    if (endsWithBmp(path))
        return stbi_write_bmp(path.c_str(), width, height, 3, pixels.data()) != 0;
    return stbi_write_png(path.c_str(), width, height, 3, pixels.data(), width * 3) != 0;
}

std::string nextScreenshotName() {
    char buf[64];
    for (int i = 1; i < 1000; ++i) {
        std::snprintf(buf, sizeof(buf), "dhankhet_%03d.png", i);
        FILE *f = std::fopen(buf, "rb");
        if (!f) return buf;
        std::fclose(f);
    }
    return "dhankhet_999.png";
}

} // namespace dk
