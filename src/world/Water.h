// Water surfaces: flooded paddy plots, the irrigation canal, the drainage
// ditch and the village pond, drawn as one blended mesh.
#pragma once

#include "renderer/Mesh.h"
#include "renderer/Shader.h"
#include "world/World.h"

namespace dk {

class Renderer;

class Water {
public:
    bool init();
    void draw(Renderer &renderer, const World &world);

private:
    Shader m_shader;
    Mesh m_mesh;
};

} // namespace dk
