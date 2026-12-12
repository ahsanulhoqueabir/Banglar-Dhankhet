// Owns the GPU side of drawing: the scene shader, one streaming vertex
// buffer and the per-frame camera and lighting values. Scene code fills the
// DrawList, then calls flush() with the render state for that pass.
#pragma once

#include "renderer/DrawList.h"
#include "renderer/Shader.h"

#include <glad/gl.h>
#include <glm/glm.hpp>

namespace dk {

enum class Blend { None, Alpha, Additive };

// Render state for one batch of geometry.
struct PassState {
    bool  lit           = true;
    bool  fog           = true;
    bool  depthWrite    = true;
    bool  polygonOffset = false;   // pull decals (shadows) towards the camera
    Blend blend         = Blend::Alpha;
    float pointSize     = 1.0f;
};

// Camera and lighting values that stay the same for the whole frame.
struct FrameUniforms {
    glm::mat4 viewProj{1.0f};
    glm::vec3 eye{0.0f};
    glm::vec3 ambient{0.3f};
    glm::vec3 diffuse{0.7f};
    glm::vec3 lightDir{0.0f, 1.0f, 0.0f};
    glm::vec3 sceneAmbient{0.2f};
    bool      lanternOn = false;
    glm::vec3 lanternPos{0.0f};
    glm::vec3 lanternColor{0.0f};
    glm::vec3 lanternAtten{1.0f, 0.25f, 0.10f};
    glm::vec3 fogColor{0.8f};
    float     fogStart = 40.0f;
    float     fogEnd   = 135.0f;
    glm::vec4 clipPlane{0.0f};      // used while GL_CLIP_DISTANCE0 is enabled
    // Shadow map (texture unit 7). The map is looked up from light space.
    bool      shadowOn = false;
    glm::mat4 shadowMatrix{1.0f};
    float     shadowStrength = 1.0f;   // 0 no shadows .. 1 full (less in overcast weather)
    float     shadowTexel = 1.0f / 2048.0f;
};

// Texture unit that holds the shadow map.
constexpr int SHADOW_UNIT = 7;

class Renderer {
public:
    bool init();
    void shutdown();

    void beginFrame(int width, int height, const glm::vec3 &clearColor,
                    const FrameUniforms &frame);
    DrawList &list() { return m_list; }

    // Upload everything in the DrawList, draw it with this state, then empty it.
    void flush(const PassState &state);

    // Set the shared camera, lighting and fog uniforms on another shader.
    void applyFrameUniforms(Shader &shader) const;
    const FrameUniforms &frame() const { return m_frame; }

    // Number of triangles drawn this frame (for the frame-time readout).
    int trianglesThisFrame() const { return m_triCount; }

private:
    void drawArray(GLenum mode, const std::vector<Vertex> &verts);

    Shader m_shader;
    GLuint m_vao = 0, m_vbo = 0;
    FrameUniforms m_frame;
    DrawList m_list;
    int m_triCount = 0;
};

} // namespace dk
