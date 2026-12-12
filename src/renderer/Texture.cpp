#include "renderer/Texture.h"
#include <string>

namespace dk {
namespace {
// Anisotropic filtering is a near-universal extension; use it if present.
constexpr GLenum TEXTURE_MAX_ANISOTROPY = 0x84FE;
constexpr GLenum MAX_TEXTURE_MAX_ANISOTROPY = 0x84FF;

void applyAnisotropy(GLenum target) {
    GLint n = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &n);
    for (GLint i = 0; i < n; ++i) {
        const char *ext = reinterpret_cast<const char *>(glGetStringi(GL_EXTENSIONS, i));
        if (ext && (std::string(ext) == "GL_EXT_texture_filter_anisotropic" ||
                    std::string(ext) == "GL_ARB_texture_filter_anisotropic")) {
            float maxA = 1.0f;
            glGetFloatv(MAX_TEXTURE_MAX_ANISOTROPY, &maxA);
            glTexParameterf(target, TEXTURE_MAX_ANISOTROPY, maxA < 8.0f ? maxA : 8.0f);
            return;
        }
    }
}
} // namespace

Texture::~Texture() {
    if (m_id) glDeleteTextures(1, &m_id);
}

void Texture::createArray(int w, int h, const std::vector<std::vector<unsigned char>> &layers) {
    m_target = GL_TEXTURE_2D_ARRAY;
    glGenTextures(1, &m_id);
    glBindTexture(m_target, m_id);
    glTexImage3D(m_target, 0, GL_RGBA8, w, h, static_cast<GLsizei>(layers.size()), 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, nullptr);
    for (size_t i = 0; i < layers.size(); ++i)
        glTexSubImage3D(m_target, 0, 0, 0, static_cast<GLint>(i), w, h, 1, GL_RGBA,
                        GL_UNSIGNED_BYTE, layers[i].data());
    glTexParameteri(m_target, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(m_target, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(m_target, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(m_target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    applyAnisotropy(m_target);
    glGenerateMipmap(m_target);
}

void Texture::createR8(int w, int h, const std::vector<unsigned char> &data) {
    m_target = GL_TEXTURE_2D;
    glGenTextures(1, &m_id);
    glBindTexture(m_target, m_id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(m_target, 0, GL_R8, w, h, 0, GL_RED, GL_UNSIGNED_BYTE, data.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexParameteri(m_target, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(m_target, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(m_target, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(m_target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(m_target);
}

void Texture::bind(int unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(m_target, m_id);
}

} // namespace dk
