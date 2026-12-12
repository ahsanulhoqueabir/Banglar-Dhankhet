// Ties everything together: window, renderer, world, camera, HUD and input.
#pragma once

#include "app/CommandLine.h"
#include "gameplay/OrbitCamera.h"
#include "platform/Window.h"
#include "renderer/Renderer.h"
#include "ui/Hud.h"
#include "world/RiceField.h"
#include "world/Terrain.h"
#include "world/Water.h"
#include "world/World.h"

namespace dk {

class Application {
public:
    int run(const Options &options);

    // Input handlers (called from the GLFW callbacks).
    void onChar(unsigned int codepoint);
    void onKey(int key, int action);
    void onMouseButton(int button, int action);
    void onCursor(double x, double y);
    void onScroll(double dy);

private:
    void applyOptions(const Options &options);
    void update(float dt);
    void pollHeldKeys(float dt);
    void renderFrame();
    FrameUniforms frameUniforms(const CameraView &view, float aspect) const;
    void renderScene(const CameraView &view, const glm::mat4 &viewProj);
    void takeScreenshot(const std::string &path, bool quiet);

    Window      m_window;
    Renderer    m_renderer;
    Hud         m_hud;
    World       m_world;
    OrbitCamera m_camera;
    Terrain     m_terrain;
    Water       m_water;
    RiceField   m_rice;

    bool   m_orbiting = false, m_panning = false;
    double m_lastX = 0.0, m_lastY = 0.0;
    std::string m_pendingShot;
};

} // namespace dk
