// Water surfaces: flooded paddy plots, the irrigation canal, the drainage
// ditch and the village pond, drawn as one blended mesh. They reflect a
// mirrored rendering of the scene (see Application::renderReflection).
#pragma once

#include "renderer/Mesh.h"
#include "renderer/Shader.h"
#include "world/World.h"

namespace dk {

class Renderer;

class Water {
public:
    bool init();
    // The height of the mirror plane used for every water surface.
    static constexpr float REFLECT_Y = -0.15f;
    // reflection: colour texture of the mirrored scene (0 = sky colours only),
    // drawn at the window size width x height.
    void draw(Renderer &renderer, const World &world, unsigned int reflection, int width, int height);

private:
    Shader m_shader;
    Mesh m_mesh;
};

} // namespace dk
