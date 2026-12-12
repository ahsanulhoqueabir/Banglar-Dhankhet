// Tens of thousands of rice clumps planted in rows in every paddy plot,
// drawn with GPU instancing, with a simpler clump model in the distance. Growth stage, colour, ripening grain and the
// wind are animated in the vertex shader.
#pragma once

#include "renderer/Frustum.h"
#include "renderer/Mesh.h"
#include "renderer/Shader.h"
#include "world/World.h"

namespace dk {

class Renderer;

class RiceField {
public:
    bool init();
    void draw(Renderer &renderer, const Frustum &frustum, const World &world);
    int clumpCount() const { return m_mesh.instanceCount(); }
    int trianglesDrawn() const { return m_drawn; }

private:
    struct Cell { int first, count; glm::vec3 mn, mx; };
    void buildClumpMesh(std::vector<float> &v, std::vector<uint32_t> &idx, bool lod);

    Shader m_shader;
    Mesh m_mesh, m_lod;           // full clump, and the simpler one for distant cells
    std::vector<Cell> m_cells;
    int m_drawn = 0;
};

} // namespace dk
