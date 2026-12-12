// On-screen panels drawn with Dear ImGui: information panel, 24-hour
// timeline, controls panel and short notifications ("toasts").
#pragma once

#include "world/World.h"

#include <string>

struct GLFWwindow;
struct ImFont;

namespace dk {

class OrbitCamera;

class Hud {
public:
    bool init(GLFWwindow *window);
    void shutdown();

    void toast(const std::string &message);
    void update(float dt);

    // Build and draw the panels for this frame.
    void render(const World &world, const OrbitCamera &camera);

    bool showHelp = true;

private:
    ImFont *m_fontLarge = nullptr;
    ImFont *m_fontSmall = nullptr;
    std::string m_toast;
    float m_toastTimer = 0.0f;
};

} // namespace dk
