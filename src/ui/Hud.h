// On-screen panels drawn with Dear ImGui: information panel, 24-hour
// timeline, controls panel, short notifications ("toasts"), the crosshair
// while walking and the pause menu.
#pragma once

#include "app/Settings.h"
#include "world/World.h"

#include <string>
#include <vector>

struct GLFWwindow;
struct ImFont;
struct ImVec2;

namespace dk {

// What the HUD shows about the visitor this frame.
struct HudStatus {
    bool walking   = true;
    bool following = false;           // overview camera follows the farmer
    const char *ground = nullptr;     // surface underfoot while walking
    // Information card for a nearby point (null when there is none).
    const char *infoTitle = nullptr;
    const char *infoText = nullptr;
    // Minimap: the viewer's ground position, heading and the stops.
    float viewX = 0, viewZ = 0, viewYawDeg = 0;
    std::vector<float> stops;         // x, z pairs
};

enum class MenuAction { None, Resume, Quit };

class Hud {
public:
    bool init(GLFWwindow *window);
    void shutdown();

    void toast(const std::string &message);
    void update(float dt);

    // Build and draw the panels for this frame. With a settings pointer the
    // pause menu is shown and can change them.
    MenuAction render(const World &world, const HudStatus &status, Settings *menu);
    // Let ImGui use the mouse (only while the pointer is free).
    void setMouseEnabled(bool on);

    bool showHelp = true;
    bool showMap = true;
    struct MapShape { int kind; float x0, z0, x1, z1; };   // 0 canal, 1 road, 2 water, 3 mound
    std::vector<MapShape> mapShapes;

private:
    MenuAction drawMenu(Settings &settings, ImVec2 screen);

    ImFont *m_fontLarge = nullptr;
    ImFont *m_fontSmall = nullptr;
    std::string m_toast;
    float m_toastTimer = 0.0f;
};

} // namespace dk
