// Ties everything together: window, renderer, world, camera, HUD and input.
#pragma once

#include "app/CommandLine.h"
#include "app/Settings.h"
#include "gameplay/Collision.h"
#include "gameplay/Footsteps.h"
#include "gameplay/OrbitCamera.h"
#include "gameplay/Player.h"
#include "platform/Audio.h"
#include "gameplay/Ambience.h"
#include "platform/Window.h"
#include "renderer/RenderTarget.h"
#include "renderer/Renderer.h"
#include "renderer/ShadowMap.h"
#include "renderer/PostProcess.h"
#include "ui/Hud.h"
#include "world/InfoPoints.h"
#include "world/RiceField.h"
#include "world/Terrain.h"
#include "world/Vegetation.h"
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
    void onFocus(bool focused);

private:
    void applyOptions(const Options &options);
    void update(float dt);
    void pollHeldKeys(float dt);
    PlayerInput readPlayerInput(float dt);
    void setWalking(bool walking);
    void setMenuOpen(bool open);
    void updateMouseCapture();
    void applySettings();
    const Camera &activeCamera() const;
    void renderFrame();
    FrameUniforms frameUniforms(const CameraView &view, float aspect) const;
    void renderScene(const CameraView &view, const glm::mat4 &viewProj, bool reflection, int width,
                     int height);
    void renderShadowMap(const FrameUniforms &fu, int width, int height);
    void drawSolids(bool shadowPass);
    void renderReflection(const CameraView &view, const FrameUniforms &fu, float aspect, int width,
                          int height);
    void takeScreenshot(const std::string &path, bool quiet);

    Window      m_window;
    Renderer    m_renderer;
    Hud         m_hud;
    World       m_world;
    OrbitCamera m_camera;
    Player      m_player;
    Collision   m_collision;
    Audio       m_audio;
    Footsteps   m_footsteps;
    Ambience    m_ambience;
    Settings    m_settings;
    Terrain     m_terrain;
    Water       m_water;
    RiceField   m_rice;
    Vegetation  m_vegetation;
    RenderTarget m_reflection;          // the scene mirrored in the water
    bool        m_reflectionOk = false;
    PostProcess m_post;                 // bloom and tone curve
    ShadowMap   m_shadowMap;            // depth from the sun or moon
    glm::mat4   m_shadowMatrix{1.0f};
    bool        m_shadowsOk = false;

    bool   m_walking = true;            // first person, or the overview camera
    bool   m_menuOpen = false;
    bool   m_captured = false;          // mouse pointer hidden for looking around
    bool   m_interactive = true;        // false when only rendering a screenshot
    bool   m_jumpQueued = false;
    glm::vec2 m_overviewStart{0.0f};    // orbit target when the overview opened
    bool   m_orbiting = false, m_panning = false;
    double m_lastX = 0.0, m_lastY = 0.0;
    float  m_lookDx = 0.0f, m_lookDy = 0.0f;      // mouse movement since last frame
    float  m_smoothDx = 0.0f, m_smoothDy = 0.0f;
    std::vector<InfoPoint> m_info;      // information points / tour stops
    int    m_infoStage = -1;            // crop stage the texts were made for
    int    m_tourStop = -1;
    bool   m_tourAuto = false;          // automatic tour (U)
    float  m_tourTimer = 0.0f;
    void   nextTourStop();
    void   buildMap();
    std::string m_pendingShot;
};

} // namespace dk
