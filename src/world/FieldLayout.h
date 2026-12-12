// The shape of the land: paddy plots, earthen ridges, the raised walkway,
// irrigation canal, drainage ditch, village road, raised homestead and pond.
//
// The layout is built once from a seeded, hand-tuned grid: the grid lines are
// shifted and tilted slightly so that every plot is a different irregular
// four-sided shape, and some neighbouring plots are merged into larger ones.
// All terrain heights and surface types are answered from here, so the
// terrain mesh, the farmer and (later) the walking player agree on the ground.
#pragma once

#include <glm/glm.hpp>

#include <vector>

namespace dk {

enum class PlotType { Rice, Seedbed, Fallow };

struct Plot {
    glm::vec2 corners[4];       // in order around the plot
    glm::vec2 center;
    glm::vec2 axisU, axisV;     // planting row directions (unit vectors)
    float     halfU = 0, halfV = 0;   // half extents along the axes
    float     floorY = -0.18f;  // height of the muddy floor
    float     growthOffset = 0; // crop is this much ahead or behind the season
    PlotType  type = PlotType::Rice;
};

struct Ridge {
    glm::vec2 a, b;             // centre line
    float topWidth  = 0.36f;
    float baseWidth = 1.0f;
    float height    = 0.30f;    // above the surrounding ground (y = 0)
    bool  walkway   = false;
};

class FieldLayout {
public:
    FieldLayout();

    const std::vector<Plot>  &plots() const { return m_plots; }
    const std::vector<Ridge> &ridges() const { return m_ridges; }

    // Field zone bounds (x0, z0, x1, z1).
    glm::vec4 fieldBounds() const { return m_bounds; }

    // Index of the plot containing (x, z), or -1.
    int plotAt(float x, float z) const;
    // Distance from (x, z) to the nearest edge of a plot (positive inside).
    float insideDistance(const Plot &p, float x, float z) const;

    // Height of the bare terrain (no ridges).
    float terrainHeight(float x, float z) const;
    // Height of a ridge top at (x, z), or a very low value if not on a ridge.
    float ridgeHeight(float x, float z) const;
    // Height a person stands on: terrain or ridge, whichever is higher.
    float groundHeight(float x, float z) const;
    // Surface mix at (x, z): grass, dry soil, wet mud, wet bank (sum = 1).
    glm::vec4 surface(float x, float z) const;

    // Centre lines of linear features.
    float canalX(float z) const;
    float roadX(float z) const;
    float walkwayZ(float x) const;
    float ditchZ(float x) const;

    // Homestead and pond.
    glm::vec2 homesteadCenter() const { return {76.0f, 4.0f}; }
    float     homesteadHeight() const { return 0.7f; }
    glm::vec2 pondCenter() const { return {84.0f, 31.0f}; }
    glm::vec2 pondRadii() const { return {9.0f, 6.0f}; }
    float     pondWaterY() const { return -0.30f; }
    float     canalWaterY() const { return -0.45f; }

    // Raised earth mounds that the homesteads stand on. The first is the
    // farmer's homestead (homesteadCenter); the others are his neighbours'.
    struct Mound { glm::vec2 center; glm::vec2 radii; };
    const std::vector<Mound> &mounds() const { return m_mounds; }
    // 0 at the centre of the nearest mound, 1 at its edge.
    float homesteadDistance(float x, float z) const;
    float pondDistance(float x, float z) const;

private:
    void buildGrid();

    std::vector<Plot>  m_plots;
    std::vector<Ridge> m_ridges;
    std::vector<Mound> m_mounds;
    glm::vec4 m_bounds{0.0f};
    // Grid line parameters: x = x0 + slope * z, z = z0 + slope * x.
    std::vector<glm::vec2> m_xLines, m_zLines;
    int m_walkwayLine = 4;
};

// The single layout used by the whole program.
const FieldLayout &layout();

} // namespace dk
