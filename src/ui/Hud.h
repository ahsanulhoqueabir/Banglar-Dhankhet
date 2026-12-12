// On-screen panels drawn with Dear ImGui: information panel, 24-hour
// timeline, controls panel, short notifications ("toasts"), the crosshair
// while walking and the pause menu.
#pragma once

#include "app/Settings.h"
#include "world/World.h"

#include <string>

struct GLFWwindow;
struct ImFont;
struct ImVec2;

namespace dk {

// What the HUD shows about the visitor this frame.
struct HudStatus {
    bool walking   = true;
    bool following = false;           // overview camera follows the farmer
    const char *ground = nullptr;     // surface underfoot while walking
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

private:
    MenuAction drawMenu(Settings &settings, ImVec2 screen);

    ImFont *m_fontLarge = nullptr;
    ImFont *m_fontSmall = nullptr;
    std::string m_toast;
    float m_toastTimer = 0.0f;
};

} // namespace dk
