// What the walking visitor collides with and stands on.
//
// Solid objects are simple 2D shapes on the ground plane: circles for tree
// trunks, posts and people, and rotated boxes for buildings, walls, rails and
// haystacks. They are stored in a uniform grid so that a query only looks at
// the few shapes near the player. Deep water (the canal and the middle of the
// pond) cannot be entered; shallow water (paddies, the ditch) can be waded
// through slowly. Walkable structures (the bamboo footbridge, the ditch
// planks, the pond steps) add their own surface heights.
#pragma once

#include <glm/glm.hpp>

#include <vector>

namespace dk {

struct World;

enum class Surface { Grass, Soil, Mud, ShallowWater, Wood, Brick };
const char *surfaceName(Surface s);

struct GroundInfo {
    float   height = 0.0f;     // where the feet rest
    Surface surface = Surface::Grass;
    float   speed = 1.0f;      // walking speed multiplier on this surface
};

class Collision {
public:
    // Build the static colliders from the world layout (call once).
    void build();

    // Push a circle of the given radius at p out of every solid shape.
    // Haystacks only exist after the harvest, and the farmer moves, so both
    // come from the current world state.
    void resolve(glm::vec2 &p, float radius, const World &world) const;
    // True if p is in water too deep to walk in, or outside the walkable area.
    bool blocked(glm::vec2 p) const;
    // Height and surface type under p.
    GroundInfo ground(glm::vec2 p, const World &world) const;

    static constexpr float WORLD_LIMIT = 150.0f;   // the edge of the walkable land

private:
    struct Circle { glm::vec2 c; float r; };
    struct Box { glm::vec2 c, half; float cosA, sinA; };

    void addCircle(glm::vec2 c, float r);
    void addBox(glm::vec2 c, glm::vec2 half, float angleDeg);
    void insert(int shape, glm::vec2 lo, glm::vec2 hi);
    static void pushOutCircle(glm::vec2 &p, float radius, const Circle &c);
    static void pushOutBox(glm::vec2 &p, float radius, const Box &b);

    // Shape index: >= 0 is a circle, < 0 is box (-1 - index).
    static constexpr float CELL = 8.0f;
    static constexpr int   GRID = 40;           // 40 x 8 m = 320 m
    std::vector<int> m_cells[GRID * GRID];
    std::vector<Circle> m_circles;
    std::vector<Box> m_boxes;

    glm::vec2 m_bridge{0.0f};                    // footbridge centre
};

} // namespace dk
