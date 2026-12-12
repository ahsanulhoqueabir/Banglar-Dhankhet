// The ground: a detailed terrain mesh around the fields and village, a
// coarse ring out to the horizon, and the earthen ridges between plots.
#pragma once

#include "renderer/Frustum.h"
#include "renderer/Mesh.h"
#include "renderer/Shader.h"
#include "renderer/Texture.h"

#include <glm/glm.hpp>

#include <vector>

namespace dk {

class Renderer;

class Terrain {
public:
    bool init();
    void draw(Renderer &renderer, const Frustum &frustum, float wetness);
    int trianglesDrawn() const { return m_trisDrawn; }

private:
    struct Chunk {
        Mesh mesh;
        glm::vec3 mn, mx;
    };
    void buildChunk(float x0, float z0, float size, int cells, Chunk &out);
    void buildFarRing();
    void buildRidges();

    Shader m_shader;
    Texture m_ground, m_macro;
    std::vector<Chunk> m_chunks;
    Mesh m_far;
    Mesh m_ridges;
    int m_trisDrawn = 0;
};

} // namespace dk
