#include "app/Application.h"
#include "world/Animals.h"
#include "world/Villagers.h"

#include "core/MathUtil.h"
#include "renderer/Frustum.h"
#include "renderer/Screenshot.h"
#include "world/Effects.h"
#include "world/Environment.h"
#include "world/Farmer.h"
#include "world/FieldLayout.h"
#include "world/Fields.h"
#include "world/Homestead.h"
#include "world/Sky.h"
#include "world/Village.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace dk {
namespace {

const char *APP_TITLE = "Banglar Dhankhet - A Day in the Rice Fields of Bangladesh";

constexpr float MOVE_SPEED  = 28.0f;   // overview camera: metres per second for W A S D
constexpr float ORBIT_SPEED = 1.6f;    // radians per second for the arrow keys
constexpr float LOOK_PER_PIXEL = 0.0022f;   // radians at sensitivity 1
constexpr float PAD_LOOK_SPEED = 2.6f;      // radians per second at full stick
constexpr float PAD_DEADZONE   = 0.15f;

// Where a visit starts: on the raised walkway, looking east along it towards
// the homestead with paddies on both sides.
constexpr float START_X = 14.0f, START_YAW = -84.0f, START_PITCH = -4.0f;

Application *appFrom(GLFWwindow *w) {
    return static_cast<Application *>(glfwGetWindowUserPointer(w));
}

void charCallback(GLFWwindow *w, unsigned int c) { appFrom(w)->onChar(c); }
void keyCallback(GLFWwindow *w, int key, int, int action, int) { appFrom(w)->onKey(key, action); }
void mouseButtonCallback(GLFWwindow *w, int button, int action, int) {
    appFrom(w)->onMouseButton(button, action);
}
void cursorCallback(GLFWwindow *w, double x, double y) { appFrom(w)->onCursor(x, y); }
void scrollCallback(GLFWwindow *w, double, double dy) { appFrom(w)->onScroll(dy); }
void focusCallback(GLFWwindow *w, int focused) { appFrom(w)->onFocus(focused != 0); }

float deadzone(float v) {
    if (std::fabs(v) < PAD_DEADZONE) return 0.0f;
    return (v - std::copysign(PAD_DEADZONE, v)) / (1.0f - PAD_DEADZONE);
}

} // namespace

int Application::run(const Options &options) {
    const bool screenshotMode = !options.screenshot.empty();
    if (!m_window.create(options.width, options.height, APP_TITLE, !screenshotMode)) return 1;

    GLFWwindow *win = m_window.handle();
    glfwSetWindowUserPointer(win, this);
    // Our callbacks first; the HUD library chains onto them.
    glfwSetCharCallback(win, charCallback);
    glfwSetKeyCallback(win, keyCallback);
    glfwSetMouseButtonCallback(win, mouseButtonCallback);
    glfwSetCursorPosCallback(win, cursorCallback);
    glfwSetScrollCallback(win, scrollCallback);
    glfwSetWindowFocusCallback(win, focusCallback);
    m_interactive = !screenshotMode;

    if (!m_renderer.init() || !m_hud.init(win) || !m_terrain.init() || !m_water.init() ||
        !m_rice.init() || !m_vegetation.init()) {
        std::fprintf(stderr, "Start-up failed: could not load shaders or UI.\n");
        m_window.destroy();
        return 1;
    }

    m_collision.build();
    m_post.init();
    m_shadowMap.init(2048);
    if (m_interactive && !options.noAudio && m_audio.init()) { m_footsteps.init(m_audio); m_ambience.init(m_audio); }

    m_camera.reset();
    m_world.update(0.0f, true);          // place the farmer before the player
    {
        const FieldLayout &L = layout();
        m_player.place(START_X, L.walkwayZ(START_X), START_YAW, START_PITCH, m_world, m_collision);
    }
    applyOptions(options);
    m_world.update(0.0f, true);          // again, for the start time from the options
    applySettings();
    updateMouseCapture();

    if (screenshotMode) {
        m_pendingShot = options.screenshot;
        renderFrame();
    } else {
        m_hud.toast(m_walking ? "Welcome - use the mouse to look and W A S D to walk"
                              : "Welcome to Banglar Dhankhet");
        std::printf("Banglar Dhankhet - press H in the window for controls, Esc for the menu.\n");
        double last = m_window.time();
        while (!m_window.shouldClose()) {
            m_window.pollEvents();
            double now = m_window.time();
            float dt = std::min(static_cast<float>(now - last), 0.1f);   // clamp after a hitch
            last = now;
            update(dt);
            renderFrame();
        }
    }

    m_audio.shutdown();
    m_hud.shutdown();
    m_renderer.shutdown();
    m_window.destroy();
    return 0;
}

void Application::applyOptions(const Options &o) {
    if (o.hasTime) m_world.clock.hour = wrapHour(o.time);
    if (o.weather >= 0) m_world.weather.snapTo(o.weather);
    if (o.crop >= 0) {
        m_world.crop.stage = o.crop;
        m_world.crop.growth = static_cast<float>(o.crop);
    }
    if (o.paused) m_world.clock.paused = true;
    if (o.noHelp) m_hud.showHelp = false;
    if (o.hasView) m_camera.set(o.viewX, o.viewZ, o.viewYaw, o.viewPitch, o.viewDist);
    if (o.hasWalk) m_player.place(o.walkX, o.walkZ, o.walkYaw, o.walkPitch, m_world, m_collision);
    if (o.noAudio) m_settings.masterVolume = 0.0f;
    m_walking = !(o.overview || o.hasView);
    m_overviewStart = m_camera.target();
}

void Application::applySettings() {
    m_player.settings.fovDeg = m_settings.fovDeg;
    m_player.settings.headBob = m_settings.headBob;
    m_audio.setMasterVolume(m_settings.masterVolume);
    m_footsteps.volume = m_settings.footstepVolume;
    m_ambience.volume = m_settings.ambienceVolume;
}

const Camera &Application::activeCamera() const {
    if (m_walking) return m_player;
    return m_camera;
}

// Hide the pointer and read raw mouse movement while walking; free it for
// the menu and the overview camera.
void Application::updateMouseCapture() {
    if (!m_interactive) return;
    GLFWwindow *w = m_window.handle();
    bool want = m_walking && !m_menuOpen && glfwGetWindowAttrib(w, GLFW_FOCUSED);
    if (want == m_captured) return;
    m_captured = want;
    glfwSetInputMode(w, GLFW_CURSOR, want ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    if (glfwRawMouseMotionSupported())
        glfwSetInputMode(w, GLFW_RAW_MOUSE_MOTION, want ? GLFW_TRUE : GLFW_FALSE);
    glfwGetCursorPos(w, &m_lastX, &m_lastY);
    m_lookDx = m_lookDy = m_smoothDx = m_smoothDy = 0.0f;
    m_hud.setMouseEnabled(!want);
}

void Application::setWalking(bool walking) {
    if (walking == m_walking) return;
    if (walking) {
        // Walk from where the overview camera is looking, if it was moved and
        // the spot is walkable; otherwise carry on from where the walk ended.
        glm::vec2 t = m_camera.target();
        float yawDeg = m_camera.yaw() * RAD2DEG;
        if (glm::length(t - m_overviewStart) > 2.0f && !m_collision.blocked(t)) {
            m_player.place(t.x, t.y, yawDeg, -4.0f, m_world, m_collision);
            m_hud.toast("Walking from here");
        } else {
            m_hud.toast("Walking");
        }
    } else {
        glm::vec3 f = m_player.feet();
        m_camera.set(f.x, f.z, m_player.yaw() * RAD2DEG, 32.0f, 26.0f);
        m_overviewStart = m_camera.target();
        m_hud.toast("Overview camera - press V to walk again");
    }
    m_walking = walking;
    m_orbiting = m_panning = false;
    updateMouseCapture();
}

void Application::setMenuOpen(bool open) {
    m_menuOpen = open;
    if (!open) applySettings();
    updateMouseCapture();
}

void Application::update(float dt) {
    m_hud.update(dt);
    if (m_menuOpen) {
        applySettings();                 // settings change live behind the menu
        return;                          // the menu pauses the simulation
    }
    pollHeldKeys(dt);
    if (m_tourAuto) {
        GLFWwindow *gw = m_window.handle();
        bool moving = false;
        for (int k : {GLFW_KEY_W, GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D, GLFW_KEY_UP, GLFW_KEY_DOWN,
                      GLFW_KEY_LEFT, GLFW_KEY_RIGHT})
            moving = moving || glfwGetKey(gw, k) == GLFW_PRESS;
        if (moving) {
            m_tourAuto = false;
            m_hud.toast("Guided tour stopped");
        } else if ((m_tourTimer -= dt) <= 0.0f) {
            nextTourStop();
            m_tourTimer = 16.0f;
        }
    }
    m_world.update(dt, false);
    m_camera.update(m_world.farmer, dt);
    if (m_walking) {
        m_player.update(readPlayerInput(dt), dt, m_world, m_collision);
        for (const FootstepEvent &e : m_player.takeFootsteps())
            m_footsteps.step(e.surface, e.strength, e.side);
    }
    {
        // Listen from the walker's feet, or from the spot the overview camera looks at.
        CameraView cv = activeCamera().view();
        glm::vec2 r(cv.right[0], cv.right[2]);
        if (glm::length(r) > 1e-4f) r = glm::normalize(r);
        glm::vec3 pos = m_walking ? m_player.feet()
                                  : glm::vec3(m_camera.target().x, 0.0f, m_camera.target().y);
        m_ambience.update(dt, m_world, pos, r);
    }
}

// Keyboard, mouse and (if one is connected) gamepad input for walking.
PlayerInput Application::readPlayerInput(float dt) {
    GLFWwindow *w = m_window.handle();
    auto down = [w](int key) { return glfwGetKey(w, key) == GLFW_PRESS; };
    PlayerInput in;
    if (down(GLFW_KEY_W) || down(GLFW_KEY_UP))    in.forward += 1.0f;
    if (down(GLFW_KEY_S) || down(GLFW_KEY_DOWN))  in.forward -= 1.0f;
    if (down(GLFW_KEY_D) || down(GLFW_KEY_RIGHT)) in.right += 1.0f;
    if (down(GLFW_KEY_A) || down(GLFW_KEY_LEFT))  in.right -= 1.0f;
    in.run = down(GLFW_KEY_LEFT_SHIFT) || down(GLFW_KEY_RIGHT_SHIFT);
    in.crouch = down(GLFW_KEY_LEFT_CONTROL) || down(GLFW_KEY_RIGHT_CONTROL);
    in.jump = m_jumpQueued;
    m_jumpQueued = false;

    // Light smoothing takes the edge off uneven mouse reports.
    m_smoothDx = lerpf(m_lookDx, m_smoothDx, 0.35f);
    m_smoothDy = lerpf(m_lookDy, m_smoothDy, 0.35f);
    m_lookDx = m_lookDy = 0.0f;
    float k = LOOK_PER_PIXEL * m_settings.mouseSensitivity;
    in.lookX = m_smoothDx * k;
    in.lookY = m_smoothDy * k * (m_settings.invertY ? -1.0f : 1.0f);

    GLFWgamepadstate pad;
    if (glfwJoystickIsGamepad(GLFW_JOYSTICK_1) && glfwGetGamepadState(GLFW_JOYSTICK_1, &pad)) {
        in.forward -= deadzone(pad.axes[GLFW_GAMEPAD_AXIS_LEFT_Y]);
        in.right   += deadzone(pad.axes[GLFW_GAMEPAD_AXIS_LEFT_X]);
        float pk = PAD_LOOK_SPEED * m_settings.mouseSensitivity * dt;
        in.lookX += deadzone(pad.axes[GLFW_GAMEPAD_AXIS_RIGHT_X]) * pk;
        in.lookY += deadzone(pad.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y]) * pk *
                    (m_settings.invertY ? -1.0f : 1.0f);
        in.run    = in.run || pad.buttons[GLFW_GAMEPAD_BUTTON_LEFT_THUMB] ||
                    pad.buttons[GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER];
        in.crouch = in.crouch || pad.buttons[GLFW_GAMEPAD_BUTTON_B];
        in.jump   = in.jump || pad.buttons[GLFW_GAMEPAD_BUTTON_A];
    }
    in.forward = clampf(in.forward, -1.0f, 1.0f);
    in.right = clampf(in.right, -1.0f, 1.0f);
    return in;
}

// Overview camera: smooth movement while W A S D or the arrow keys are held.
void Application::pollHeldKeys(float dt) {
    if (m_walking) return;
    GLFWwindow *w = m_window.handle();
    auto down = [w](int key) { return glfwGetKey(w, key) == GLFW_PRESS; };
    float fwd = 0.0f, right = 0.0f;
    if (down(GLFW_KEY_W)) fwd += 1.0f;
    if (down(GLFW_KEY_S)) fwd -= 1.0f;
    if (down(GLFW_KEY_D)) right += 1.0f;
    if (down(GLFW_KEY_A)) right -= 1.0f;
    if (fwd != 0.0f || right != 0.0f) {
        if (m_camera.move(fwd * MOVE_SPEED * dt, right * MOVE_SPEED * dt))
            m_hud.toast("Camera: free");
    }
    float yaw = 0.0f, pitch = 0.0f;
    if (down(GLFW_KEY_LEFT))  yaw -= 1.0f;
    if (down(GLFW_KEY_RIGHT)) yaw += 1.0f;
    if (down(GLFW_KEY_UP))    pitch += 1.0f;
    if (down(GLFW_KEY_DOWN))  pitch -= 1.0f;
    if (yaw != 0.0f || pitch != 0.0f)
        m_camera.orbit(yaw * ORBIT_SPEED * dt, pitch * ORBIT_SPEED * dt);
}

FrameUniforms Application::frameUniforms(const CameraView &view, float aspect) const {
    const Environment &e = m_world.env;
    FrameUniforms f;
    const Camera &cam = activeCamera();
    f.viewProj = cam.projection(aspect) * cam.viewMatrix();
    f.eye = glm::vec3(view.eye[0], view.eye[1], view.eye[2]);

    float base = 0.30f + 0.20f * e.strength;          // never pitch black
    for (int i = 0; i < 3; ++i) {
        f.ambient[i] = base * (0.6f + 0.4f * e.light[i]);
        f.diffuse[i] = 0.75f * e.light[i] * e.strength
                       + 0.12f * e.night * (i == 2 ? 1.2f : 0.9f);   // moonlight
    }
    f.lightDir = glm::vec3(e.lightDir[0], e.lightDir[1], e.lightDir[2]);

    // Lantern point light at the hut, only at night.
    f.lanternOn = e.night > 0.01f;
    float lp[3];
    lanternPosition(lp);
    f.lanternPos = glm::vec3(lp[0], lp[1], lp[2]);
    f.lanternColor = glm::vec3(1.6f, 1.1f, 0.55f) * e.night;

    // Distance fog in the horizon colour (thicker in the rain).
    f.fogColor = glm::vec3(e.horizon[0], e.horizon[1], e.horizon[2]);
    f.fogStart = e.fogStart;
    f.fogEnd   = e.fogEnd;
    return f;
}

void Application::renderScene(const CameraView &view, const glm::mat4 &viewProj, bool reflection,
                              int width, int height) {
    DrawList &dl = m_renderer.list();
    const World &w = m_world;

    // Sky: unlit, no fog, no depth writes (everything else draws over it).
    PassState sky;
    sky.lit = false; sky.fog = false; sky.depthWrite = false;
    drawSkyDome(dl, w, view);
    m_renderer.flush(sky);
    drawStars(dl, w, view);
    PassState stars = sky; stars.pointSize = 2.0f;
    m_renderer.flush(stars);
    drawSunAndMoon(dl, w, view);
    m_renderer.flush(sky);

    // In the mirrored pass only what is above the water may be drawn.
    if (reflection) glEnable(GL_CLIP_DISTANCE0);

    // Ground, ridges and the rice crop (the rice hides its own reflection).
    Frustum frustum;
    frustum.update(viewProj);
    m_terrain.draw(m_renderer, frustum, w.weather.wet);
    if (!reflection) m_rice.draw(m_renderer, frustum, w);

    // Buildings, the farmer and other modelled objects, then the plants.
    drawSolids(false);
    m_renderer.flush(PassState{});
    m_vegetation.draw(m_renderer, frustum, w,
                      reflection ? Vegetation::Pass::Reflection : Vegetation::Pass::Main);

    PassState unlit;
    unlit.lit = false; unlit.fog = false;
    if (reflection) {
        drawClouds(dl, w);
        drawBirds(dl, w);
        m_renderer.flush(unlit);
        glDisable(GL_CLIP_DISTANCE0);
        return;
    }

    // Soft blob shadows laid on the ground.
    PassState shadows;
    shadows.lit = false; shadows.fog = false; shadows.depthWrite = false;
    shadows.polygonOffset = true;
    if (!m_shadowsOk) {                       // blob shadows when there is no shadow map
        drawShadows(dl, w);
        m_renderer.flush(shadows);
    }

    // Water surfaces (blended over the ground), reflecting the mirrored pass.
    m_water.draw(m_renderer, w, m_reflectionOk ? m_reflection.colorTexture() : 0, width, height);

    // Unlit effects.
    drawClouds(dl, w);
    drawBirds(dl, w);
    m_renderer.flush(unlit);

    PassState glow = unlit;
    glow.blend = Blend::Additive; glow.pointSize = 4.0f;
    drawFireflies(dl, w);
    m_renderer.flush(glow);

    glow.depthWrite = false;
    drawLampGlow(dl, w, view);
    m_renderer.flush(glow);

    PassState rain = unlit;
    rain.depthWrite = false;
    drawRain(dl, w, view);
    m_renderer.flush(rain);
}

// Everything modelled with boxes and triangles that stands in the village.
void Application::drawSolids(bool shadowPass) {
    DrawList &dl = m_renderer.list();
    const World &w = m_world;
    if (!shadowPass) drawHorizon(dl);
    drawCrossings(dl);
    drawPondSteps(dl);
    drawHouse(dl, w);
    drawHomesteads(dl, w);
    drawHaystacks(dl, w);
    drawFarmer(dl, w);
    drawAnimals(dl, w);
    drawVillagers(dl, w);
}

// Render depth from the sun or moon around the area the visitor is looking at.
void Application::renderShadowMap(const FrameUniforms &fu, int width, int height) {
    m_shadowsOk = false;
    if (!m_settings.shadows || !m_shadowMap.valid()) return;

    glm::vec3 focus;
    float radius;
    if (m_walking) {
        focus = m_player.feet() + glm::vec3(0.0f, 1.0f, 0.0f);
        radius = 45.0f;
    } else {
        glm::vec2 t = m_camera.target();
        focus = glm::vec3(t.x, 1.0f, t.y);
        radius = clampf(0.9f * m_camera.distance() + 15.0f, 30.0f, 120.0f);
    }
    glm::mat4 lightVP = m_shadowMap.fit(focus, fu.lightDir, radius);

    // The shadow map must not be bound for sampling while it is drawn into.
    glActiveTexture(GL_TEXTURE0 + SHADOW_UNIT);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);

    FrameUniforms sf = fu;
    sf.viewProj = lightVP;
    sf.clipPlane = glm::vec4(0.0f);
    sf.shadowOn = false;
    m_shadowMap.begin();
    m_renderer.beginFrame(m_shadowMap.size(), m_shadowMap.size(), glm::vec3(0.0f), sf);
    glViewport(0, 0, m_shadowMap.size(), m_shadowMap.size());
    drawSolids(true);
    m_renderer.flush(PassState{});
    Frustum lf;
    lf.update(lightVP);
    m_vegetation.draw(m_renderer, lf, m_world, Vegetation::Pass::Shadow);
    m_shadowMap.end(width, height);

    glActiveTexture(GL_TEXTURE0 + SHADOW_UNIT);
    glBindTexture(GL_TEXTURE_2D, m_shadowMap.texture());
    glActiveTexture(GL_TEXTURE0);
    m_shadowMatrix = lightVP;
    m_shadowsOk = true;
}

// Render the scene mirrored in the water plane, at half resolution, into
// the reflection buffer that the water shader samples.
void Application::renderReflection(const CameraView &view, const FrameUniforms &fu, float aspect,
                                   int width, int height) {
    m_reflectionOk = false;
    if (!m_settings.waterReflections) return;
    int rw = std::max(1, width / 2), rh = std::max(1, height / 2);
    if (!m_reflection.resize(rw, rh)) return;

    const float h = Water::REFLECT_Y;
    glm::mat4 mirror(1.0f);
    mirror[1][1] = -1.0f;
    mirror[3][1] = 2.0f * h;
    const Camera &cam = activeCamera();
    FrameUniforms rf = fu;
    rf.viewProj = cam.projection(aspect) * cam.viewMatrix() * mirror;
    rf.eye.y = 2.0f * h - rf.eye.y;
    // Clip a little above the mirror: flat ground just above the water would
    // otherwise be seen from below at grazing angles instead of the sky.
    rf.clipPlane = glm::vec4(0.0f, 1.0f, 0.0f, -(h + 0.2f));
    CameraView rv = view;
    rv.eye[1] = 2.0f * h - view.eye[1];
    rv.target[1] = 2.0f * h - view.target[1];
    rv.up[1] = -view.up[1];

    const Environment &e = m_world.env;
    m_reflection.bind();
    m_renderer.beginFrame(rw, rh, glm::vec3(e.zenith[0], e.zenith[1], e.zenith[2]), rf);
    renderScene(rv, rf.viewProj, true, rw, rh);
    RenderTarget::bindDefault();
    m_reflectionOk = true;
}

void Application::renderFrame() {
    int fbw = 0, fbh = 0;
    m_window.framebufferSize(fbw, fbh);
    if (fbw <= 0 || fbh <= 0) return;      // minimised
    const float aspect = static_cast<float>(fbw) / static_cast<float>(fbh);
    const CameraView view = activeCamera().view();
    const Environment &e = m_world.env;

    FrameUniforms fu = frameUniforms(view, aspect);
    renderShadowMap(fu, fbw, fbh);
    if (m_shadowsOk) {
        fu.shadowOn = true;
        fu.shadowMatrix = m_shadowMatrix;
        fu.shadowTexel = 1.0f / static_cast<float>(m_shadowMap.size());
        fu.shadowStrength = 1.0f - 0.8f * m_world.env.overcast;
    }
    renderReflection(view, fu, aspect, fbw, fbh);
    bool post = m_settings.postProcessing && m_post.valid() && m_post.begin(fbw, fbh);
    m_renderer.beginFrame(fbw, fbh, glm::vec3(e.zenith[0], e.zenith[1], e.zenith[2]), fu);
    renderScene(view, fu.viewProj, false, fbw, fbh);
    if (post) m_post.end(fbw, fbh, 0.30f + 0.35f * e.night);
    HudStatus status;
    if (m_infoStage != m_world.crop.stage || m_info.empty()) {
        m_infoStage = m_world.crop.stage;
        m_info = makeInfoPoints(m_infoStage);
        if (m_hud.mapShapes.empty()) buildMap();
    }
    {
        glm::vec3 vp = m_walking ? m_player.feet() : glm::vec3(m_camera.target().x, 0, m_camera.target().y);
        status.viewX = vp.x; status.viewZ = vp.z;
        status.viewYawDeg = (m_walking ? m_player.yaw() : m_camera.yaw()) * RAD2DEG;
        for (const InfoPoint &p : m_info) {
            status.stops.push_back(p.pos.x); status.stops.push_back(p.pos.y);
            if (m_walking && glm::length(glm::vec2(vp.x, vp.z) - p.pos) < p.radius && !status.infoTitle) {
                status.infoTitle = p.title.c_str(); status.infoText = p.text.c_str();
            }
        }
    }
    status.walking = m_walking;
    status.following = m_camera.following();
    status.ground = m_walking ? surfaceName(m_player.ground().surface) : nullptr;
    MenuAction action = m_hud.render(m_world, status, m_menuOpen ? &m_settings : nullptr);
    if (action == MenuAction::Resume) setMenuOpen(false);
    if (action == MenuAction::Quit) m_window.requestClose();

    if (!m_pendingShot.empty()) {
        std::string path = m_pendingShot;
        m_pendingShot.clear();
        bool ok = saveScreenshot(path, fbw, fbh);
        std::string msg = ok ? "Screenshot saved: " + path : "Could not save " + path;
        std::printf("%s\n", msg.c_str());
        m_hud.toast(msg);
    }
    m_window.swapBuffers();
}

// --- Input -------------------------------------------------------------------

void Application::onChar(unsigned int c) {
    if (m_menuOpen) return;
    char msg[96];
    Clock &clock = m_world.clock;
    switch (c) {
        case ' ':
            if (m_walking) m_jumpQueued = true;
            break;
        case 'p': case 'P':
            clock.paused = !clock.paused;
            m_hud.toast(clock.paused ? "Time paused" : "Time running");
            break;
        case '[': case ']':
            clock.speedIdx = std::max(0, std::min(SPEED_COUNT - 1,
                                                  clock.speedIdx + (c == ']' ? 1 : -1)));
            std::snprintf(msg, sizeof(msg), "Speed %gx", clock.speed());
            m_hud.toast(msg);
            break;
        case ',': case '<': m_world.jumpToHour(clock.hour - SCRUB_HOURS); break;
        case '.': case '>': m_world.jumpToHour(clock.hour + SCRUB_HOURS); break;
        case 'n': case 'N':
            clock.paused = false;
            m_world.jumpToHour(5.0f);
            m_hud.toast("New day - 05:00 AM");
            break;
        case 'f': case 'F':
            clock.animate = !clock.animate;
            m_hud.toast(clock.animate ? "Motion resumed" : "Motion frozen");
            break;
        case 'r': case 'R':
            m_world.weather.state = (m_world.weather.state + 1) % WEATHER_COUNT;
            std::snprintf(msg, sizeof(msg), "Weather: %s", weatherName(m_world.weather.state));
            m_hud.toast(msg);
            break;
        case 'y': case 'Y': {
            // Season presets: crop stage and typical weather together.
            static const char *NAMES[3] = {"Transplanting season (monsoon): seedlings, rain",
                                           "Growing season (autumn): green rice, clouds",
                                           "Harvest season (winter): ripe rice, clear and misty mornings"};
            static const int WEATHER[3] = {WEATHER_RAIN, WEATHER_CLOUDY, WEATHER_CLEAR};
            int s = (m_world.crop.stage + 1) % 3;
            m_world.crop.stage = s;
            m_world.weather.state = WEATHER[s];
            m_hud.toast(NAMES[s]);
            break;
        }
        case 'g': case 'G':
            m_world.crop.stage = (m_world.crop.stage + 1) % 3;
            std::snprintf(msg, sizeof(msg), "Crop: %s", cropName(m_world.crop.stage));
            m_hud.toast(msg);
            break;
        case 'v': case 'V': setWalking(!m_walking); break;
        case 'm': case 'M': m_hud.showMap = !m_hud.showMap; break;
        case 't': case 'T': m_tourAuto = false; nextTourStop(); break;
        case 'u': case 'U':
            m_tourAuto = !m_tourAuto;
            m_tourTimer = 0.0f;
            m_hud.toast(m_tourAuto ? "Guided tour started - move to take over" : "Guided tour stopped");
            break;
        case 'c': case 'C':
            if (m_walking) break;
            m_camera.setFollow(!m_camera.following());
            m_hud.toast(m_camera.following() ? "Camera: following the farmer" : "Camera: free");
            break;
        case 'h': case 'H': m_hud.showHelp = !m_hud.showHelp; break;
        case '+': case '=': if (!m_walking) m_camera.zoom(-OrbitCamera::ZOOM_STEP); break;
        case '-': case '_': if (!m_walking) m_camera.zoom(OrbitCamera::ZOOM_STEP);  break;
        case '1': case '2': case '3': case '4': case '5': case '6': {
            static const float HOURS[6] = {6.0f, 9.0f, 12.0f, 16.0f, 18.5f, 22.0f};
            static const char *NAMES[6] = {"Dawn - 06:00 AM", "Morning - 09:00 AM",
                                           "Noon - 12:00 PM", "Afternoon - 04:00 PM",
                                           "Dusk - 06:30 PM", "Night - 10:00 PM"};
            int i = static_cast<int>(c - '1');
            clock.paused = true;             // presets freeze time for demos
            m_world.jumpToHour(HOURS[i]);
            m_hud.toast(NAMES[i]);
            break;
        }
        default: break;
    }
}

void Application::buildMap() {
    const FieldLayout &L = layout();
    m_hud.mapShapes.clear();
    for (float z = -150.0f; z < 150.0f; z += 30.0f) {
        m_hud.mapShapes.push_back({0, L.canalX(z), z, L.canalX(z + 30.0f), z + 30.0f});
        m_hud.mapShapes.push_back({1, L.roadX(z), z, L.roadX(z + 30.0f), z + 30.0f});
    }
    glm::vec2 pc = L.pondCenter();
    m_hud.mapShapes.push_back({2, pc.x, pc.y, 4.0f, 0});
    for (const auto &m : L.mounds()) m_hud.mapShapes.push_back({3, m.center.x, m.center.y, 4.0f, 0});
}

// Jump to the next information point and face it (T).
void Application::nextTourStop() {
    if (m_info.empty() || m_menuOpen) return;
    if (!m_walking) setWalking(true);
    for (size_t tries = 0; tries < m_info.size(); ++tries) {
        m_tourStop = (m_tourStop + 1) % static_cast<int>(m_info.size());
        const InfoPoint &p = m_info[m_tourStop];
        if (m_collision.blocked(p.stand)) continue;
        m_player.place(p.stand.x, p.stand.y, p.yawDeg, -3.0f, m_world, m_collision);
        m_hud.toast("Stop " + std::to_string(m_tourStop + 1) + " of " + std::to_string(m_info.size()) + ": " + p.title);
        return;
    }
}

void Application::onKey(int key, int action) {
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_ESCAPE) setMenuOpen(!m_menuOpen);
    if (key == GLFW_KEY_F11) m_window.toggleFullscreen();
    if (key == GLFW_KEY_F12 || key == GLFW_KEY_PRINT_SCREEN) m_pendingShot = nextScreenshotName();
    if (m_menuOpen) return;
    if (key == GLFW_KEY_BACKSPACE && !m_walking) {
        m_camera.reset();
        m_overviewStart = m_camera.target();
        m_hud.toast("Camera reset");
    }
}

void Application::onFocus(bool) {
    updateMouseCapture();
}

void Application::onMouseButton(int button, int action) {
    bool down = (action == GLFW_PRESS);
    if (m_menuOpen) return;
    if (m_walking) {
        if (down && !m_captured) updateMouseCapture();   // click to look around again
        return;
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT)  m_orbiting = down;
    if (button == GLFW_MOUSE_BUTTON_RIGHT) m_panning = down;
    glfwGetCursorPos(m_window.handle(), &m_lastX, &m_lastY);
}

void Application::onCursor(double x, double y) {
    float dx = static_cast<float>(x - m_lastX), dy = static_cast<float>(y - m_lastY);
    m_lastX = x; m_lastY = y;
    if (m_captured) {
        m_lookDx += dx;
        m_lookDy += dy;
        return;
    }
    if (m_menuOpen || m_walking) return;
    if (m_orbiting) {
        m_camera.orbit(dx * 0.005f, dy * 0.005f);
    } else if (m_panning) {
        float k = m_camera.distance() * 0.0025f;
        if (m_camera.move(dy * k, -dx * k)) m_hud.toast("Camera: free");
    }
}

void Application::onScroll(double dy) {
    if (m_menuOpen || m_walking) return;
    if (dy > 0.0) m_camera.zoom(-OrbitCamera::ZOOM_STEP);
    if (dy < 0.0) m_camera.zoom(OrbitCamera::ZOOM_STEP);
}

} // namespace dk
