// Procedural low-poly models for the plants of the village: coconut palm,
// mango and jackfruit trees, banana clump, bamboo cluster, grass tuft, reeds
// and water hyacinth. Each is built once at start-up and drawn instanced.
//
// Vertex layout (11 floats): position, normal, colour, and two wind weights:
//   sway    0 at the base .. 1 at the top (how far the plant bends)
//   flutter 0 for wood .. 1 for leaf tips (fast leaf movement)
#pragma once

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace dk {

struct FoliageMesh {
    std::vector<float>    vertices;
    std::vector<uint32_t> indices;

    static constexpr int STRIDE = 11;
    uint32_t vertex(glm::vec3 p, glm::vec3 n, glm::vec3 c, float sway, float flutter);
    void tri(uint32_t a, uint32_t b, uint32_t c) { indices.insert(indices.end(), {a, b, c}); }
    void quad(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { tri(a, b, c); tri(a, c, d); }
    // A flat-shaded triangle with its own vertices.
    void flatTri(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 col, glm::vec3 sway,
                 glm::vec3 flutter);
    // A tapered tube along a polyline, with a colour per ring.
    void tube(const std::vector<glm::vec3> &path, const std::vector<float> &radius,
              const std::vector<glm::vec3> &colour, int sides, float swayBase, float swayTop);
    // A lumpy ball of leaves (subdivided octahedron with displacement).
    void blob(glm::vec3 centre, glm::vec3 radius, glm::vec3 colour, uint32_t seed, float sway,
              float flutter, float lumpiness);
    int vertexCount() const { return static_cast<int>(vertices.size() / STRIDE); }
};

enum class FoliageKind {
    CoconutPalm, MangoTree, JackfruitTree, Banana, Bamboo, Grass, Reeds, Hyacinth, Count
};

// Build one variation of a plant. Every model stands on y = 0 at the origin.
FoliageMesh buildFoliage(FoliageKind kind, int variant);

} // namespace dk
