// Every plant outside the paddies: coconut palms, mango and jackfruit trees,
// banana clumps, bamboo groves, grass tufts, reeds along the water and
// floating water hyacinth. Each model is drawn instanced; instances are
// sorted into 16 m cells so that only cells in view (and, for the small
// plants, near the camera) are drawn.
#pragma once

#include "renderer/Frustum.h"
#include "renderer/Mesh.h"
#include "renderer/Shader.h"
#include "world/FoliageMeshes.h"

#include <glm/glm.hpp>

#include <vector>

namespace dk {

class Renderer;
struct World;

class Vegetation {
public:
    bool init();
    // reflection = true for the mirrored water pass (small plants are skipped).
    void draw(Renderer &renderer, const Frustum &frustum, const World &world, bool reflection);

    int instanceCount() const { return m_instances; }
    int instancesDrawn() const { return m_drawn; }

    struct Instance {
        glm::vec3 pos;
        float rot, scale, tint, phase, bend;
    };

private:
    struct Cell { int first, count; glm::vec3 mn, mx; };
    struct Batch {
        Mesh mesh;
        std::vector<Cell> cells;
        float fadeStart = 1e6f, fadeEnd = 2e6f;
        float height = 1.0f;
        bool reflect = true;
    };
    void addBatch(FoliageKind kind, int variant, std::vector<Instance> &list, float fadeStart,
                  float fadeEnd, bool reflect);

    Shader m_shader;
    std::vector<Batch> m_batches;
    int m_instances = 0, m_drawn = 0;
};

} // namespace dk
