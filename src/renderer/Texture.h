// OpenGL textures: a 2D texture array (one layer per ground material) and
// a plain 2D texture.
#pragma once

#include <glad/gl.h>

#include <vector>

namespace dk {

class Texture {
public:
    Texture() = default;
    ~Texture();
    Texture(const Texture &) = delete;
    Texture &operator=(const Texture &) = delete;

    // RGBA8 layers, all width x height, tiling, with mipmaps.
    void createArray(int width, int height, const std::vector<std::vector<unsigned char>> &layers);
    // Single-channel 2D texture, tiling, with mipmaps.
    void createR8(int width, int height, const std::vector<unsigned char> &data);

    void bind(int unit) const;

private:
    GLuint m_id = 0;
    GLenum m_target = GL_TEXTURE_2D;
};

} // namespace dk
