// Post-processing: the scene is drawn into an off-screen buffer, then a soft
// bloom is added and a gentle tone curve and vignette are applied on the way
// to the window. Switched off, the scene is drawn straight to the window.
#pragma once

#include "renderer/RenderTarget.h"
#include "renderer/Shader.h"

namespace dk {

class PostProcess {
public:
    ~PostProcess();
    bool init();
    bool valid() const { return m_ok; }
    // Start drawing the scene off-screen at this size.
    bool begin(int width, int height);
    // Finish: bloom and composite into the window framebuffer.
    void end(int width, int height, float bloomStrength);

private:
    void fullscreen() const;

    Shader       m_shader;
    RenderTarget m_scene, m_bloomA, m_bloomB;
    GLuint       m_vao = 0;
    bool         m_ok = false;
};

} // namespace dk
