#include "app/Application.h"

#include "core/MathUtil.h"
#include "renderer/Frustum.h"
#include "renderer/Screenshot.h"
#include "world/Effects.h"
#include "world/Environment.h"
#include "world/Farmer.h"
#include "world/Fields.h"
#include "world/Sky.h"
#include "world/Village.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdio>

namespace dk {
namespace {

const char *APP_TITLE = "Banglar Dhankhet - A Day in the Rice Fields of Bangladesh";

constexpr float MOVE_SPEED  = 28.0f;   // metres per second for W A S D
constexpr float ORBIT_SPEED = 1.6f;    // radians per second for the arrow keys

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

    if (!m_renderer.init() || !m_hud.init(win) || !m_terrain.init() || !m_water.init() ||
        !m_rice.init()) {
        std::fprintf(stderr, "Start-up failed: could not load shaders or UI.\n");
        m_window.destroy();
        return 1;
    }

    m_camera.reset();
    applyOptions(options);
    m_world.update(0.0f, true);          // place the farmer before frame 1

    if (screenshotMode) {
        m_pendingShot = options.screenshot;
        renderFrame();
    } else {
        m_hud.toast("Welcome to Banglar Dhankhet");
        std::printf("Banglar Dhankhet - press H in the window for controls, Esc to quit.\n");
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

    m_hud.shutdown();
    m_renderer.shutdown();
    m_window.destroy();
    return 0;
}

void Application::applyOptions(const Options &o) {
    if (o.hasTime) m_world.clock.hour = wrapHour(o.time);
    if (o.rain) { m_world.weather.raining = true; m_world.weather.rain = 1.0f; }
    if (o.crop >= 0) {
        m_world.crop.stage = o.crop;
        m_world.crop.growth = static_cast<float>(o.crop);
    }
    if (o.paused) m_world.clock.paused = true;
    if (o.noHelp) m_hud.showHelp = false;
    if (o.hasView) m_camera.set(o.viewX, o.viewZ, o.viewYaw, o.viewPitch, o.viewDist);
}

void Application::update(float dt) {
    pollHeldKeys(dt);
    m_world.update(dt, false);
    m_camera.update(m_world.farmer, dt);
    m_hud.update(dt);
}

// Smooth movement while W A S D or the arrow keys are held down.
void Application::pollHeldKeys(float dt) {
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
    f.viewProj = m_camera.projection(aspect) * m_camera.viewMatrix();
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
    f.fogStart = lerpf(110.0f, 30.0f, m_world.weather.rain);
    f.fogEnd   = lerpf(560.0f, 230.0f, m_world.weather.rain);
    return f;
}

void Application::renderScene(const CameraView &view, const glm::mat4 &viewProj) {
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

    // Ground, ridges and the rice crop.
    Frustum frustum;
    frustum.update(viewProj);
    m_terrain.draw(m_renderer, frustum, w.weather.rain);
    m_rice.draw(m_renderer, w);

    // Buildings, trees, the farmer and other modelled objects.
    drawHorizon(dl);
    drawCrossings(dl);
    drawPondSteps(dl);
    drawHouse(dl, w);
    drawHaystacks(dl, w);
    drawTrees(dl, w);
    drawFarmer(dl, w);
    m_renderer.flush(PassState{});

    // Soft blob shadows laid on the ground.
    PassState shadows;
    shadows.lit = false; shadows.fog = false; shadows.depthWrite = false;
    shadows.polygonOffset = true;
    drawShadows(dl, w);
    m_renderer.flush(shadows);

    // Water surfaces (blended over the ground).
    m_water.draw(m_renderer, w);

    // Unlit effects.
    PassState unlit;
    unlit.lit = false; unlit.fog = false;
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

void Application::renderFrame() {
    int fbw = 0, fbh = 0;
    m_window.framebufferSize(fbw, fbh);
    if (fbw <= 0 || fbh <= 0) return;      // minimised
    const float aspect = static_cast<float>(fbw) / static_cast<float>(fbh);
    const CameraView view = m_camera.view();
    const Environment &e = m_world.env;

    FrameUniforms fu = frameUniforms(view, aspect);
    m_renderer.beginFrame(fbw, fbh, glm::vec3(e.zenith[0], e.zenith[1], e.zenith[2]), fu);
    renderScene(view, fu.viewProj);
    m_hud.render(m_world, m_camera);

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
    char msg[96];
    Clock &clock = m_world.clock;
    switch (c) {
        case ' ':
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
        case 't': case 'T':
            clock.paused = false;
            m_world.jumpToHour(5.0f);
            m_hud.toast("New day - 05:00 AM");
            break;
        case 'f': case 'F':
            clock.animate = !clock.animate;
            m_hud.toast(clock.animate ? "Motion resumed" : "Motion frozen");
            break;
        case 'm': case 'M':
            m_world.weather.raining = !m_world.weather.raining;
            m_hud.toast(m_world.weather.raining ? "Monsoon rain begins" : "The rain clears");
            break;
        case 'g': case 'G':
            m_world.crop.stage = (m_world.crop.stage + 1) % 3;
            std::snprintf(msg, sizeof(msg), "Crop: %s", cropName(m_world.crop.stage));
            m_hud.toast(msg);
            break;
        case 'c': case 'C':
            m_camera.setFollow(!m_camera.following());
            m_hud.toast(m_camera.following() ? "Camera: following the farmer" : "Camera: free");
            break;
        case 'r': case 'R':
            m_camera.reset();
            m_hud.toast("Camera reset");
            break;
        case 'h': case 'H': m_hud.showHelp = !m_hud.showHelp; break;
        case 'p': case 'P': m_pendingShot = nextScreenshotName(); break;
        case '+': case '=': m_camera.zoom(-OrbitCamera::ZOOM_STEP); break;
        case '-': case '_': m_camera.zoom(OrbitCamera::ZOOM_STEP);  break;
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

void Application::onKey(int key, int action) {
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_ESCAPE) m_window.requestClose();
    if (key == GLFW_KEY_F11) m_window.toggleFullscreen();
}

void Application::onMouseButton(int button, int action) {
    bool down = (action == GLFW_PRESS);
    if (button == GLFW_MOUSE_BUTTON_LEFT)  m_orbiting = down;
    if (button == GLFW_MOUSE_BUTTON_RIGHT) m_panning = down;
    glfwGetCursorPos(m_window.handle(), &m_lastX, &m_lastY);
}

void Application::onCursor(double x, double y) {
    float dx = static_cast<float>(x - m_lastX), dy = static_cast<float>(y - m_lastY);
    m_lastX = x; m_lastY = y;
    if (m_orbiting) {
        m_camera.orbit(dx * 0.005f, dy * 0.005f);
    } else if (m_panning) {
        float k = m_camera.distance() * 0.0025f;
        if (m_camera.move(dy * k, -dx * k)) m_hud.toast("Camera: free");
    }
}

void Application::onScroll(double dy) {
    if (dy > 0.0) m_camera.zoom(-OrbitCamera::ZOOM_STEP);
    if (dy < 0.0) m_camera.zoom(OrbitCamera::ZOOM_STEP);
}

} // namespace dk
