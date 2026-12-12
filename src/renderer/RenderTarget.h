// An off-screen colour + depth buffer, used for the mirrored view that the
// water reflects.
#pragma once

#include <glad/gl.h>

namespace dk {

class RenderTarget {
public:
    RenderTarget() = default;
    ~RenderTarget();
    RenderTarget(const RenderTarget &) = delete;
    RenderTarget &operator=(const RenderTarget &) = delete;

    // (Re)create the buffers if the size changed. Returns false if the
    // driver cannot make a complete framebuffer.
    bool resize(int width, int height);
    void bind() const;                 // draw into this target
    static void bindDefault();         // back to the window
    GLuint colorTexture() const { return m_color; }
    bool valid() const { return m_ok; }

private:
    void release();
    GLuint m_fbo = 0, m_color = 0, m_depth = 0;
    int m_w = 0, m_h = 0;
    bool m_ok = false;
};

} // namespace dk
