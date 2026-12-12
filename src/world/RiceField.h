// Tens of thousands of rice clumps planted in rows in every paddy plot,
// drawn with GPU instancing. Growth stage, colour, ripening grain and the
// wind are animated in the vertex shader.
#pragma once

#include "renderer/Mesh.h"
#include "renderer/Shader.h"
#include "world/World.h"

namespace dk {

class Renderer;

class RiceField {
public:
    bool init();
    void draw(Renderer &renderer, const World &world);
    int clumpCount() const { return m_mesh.instanceCount(); }
    int trianglesDrawn() const { return m_mesh.triangleCount() * m_mesh.instanceCount(); }

private:
    void buildClumpMesh(std::vector<float> &v, std::vector<uint32_t> &idx);

    Shader m_shader;
    Mesh m_mesh;
};

} // namespace dk
