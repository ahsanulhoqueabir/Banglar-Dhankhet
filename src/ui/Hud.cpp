#include "ui/Hud.h"

#include "core/MathUtil.h"
#include "core/Paths.h"
#include "world/Environment.h"
#include "world/Farmer.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <cstdio>
#include <filesystem>

namespace dk {
namespace {

ImU32 rgba(float r, float g, float b, float a = 1.0f) {
    return ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, a));
}

const ImU32 TEXT_TITLE = IM_COL32(250, 199, 82, 255);
const ImU32 TEXT_MAIN  = IM_COL32(255, 255, 255, 255);
const ImU32 TEXT_SOFT  = IM_COL32(217, 224, 235, 255);
const ImU32 TEXT_KEY   = IM_COL32(255, 219, 140, 255);

void drawPanel(ImDrawList *dl, float x, float y, float w, float h) {
    dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), rgba(0.04f, 0.06f, 0.09f, 0.62f));
    dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + 3.0f), rgba(0.95f, 0.72f, 0.25f, 0.9f));
}

} // namespace

bool Hud::init(GLFWwindow *window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;            // no imgui.ini next to the program
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

    std::string fontPath = dataPath("assets/fonts/Inter.ttf");
    std::error_code ec;
    if (std::filesystem::exists(fontPath, ec)) {
        m_fontSmall = io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 14.0f);
        m_fontLarge = io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 19.0f);
    }
    if (!m_fontSmall || !m_fontLarge) {
        std::fprintf(stderr, "UI font not found (%s); using the built-in font.\n",
                     fontPath.c_str());
        m_fontSmall = m_fontLarge = io.Fonts->AddFontDefault();
    }
    ImGui::StyleColorsDark();
    if (!ImGui_ImplGlfw_InitForOpenGL(window, true)) return false;
    return ImGui_ImplOpenGL3_Init("#version 330 core");
}

void Hud::shutdown() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void Hud::toast(const std::string &message) {
    m_toast = message;
    m_toastTimer = 2.2f;
}

void Hud::update(float dt) {
    if (m_toastTimer > 0.0f) m_toastTimer -= dt;
}

void Hud::setMouseEnabled(bool on) {
    ImGuiIO &io = ImGui::GetIO();
    if (on) io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
    else    io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
}

MenuAction Hud::render(const World &world, const HudStatus &status, Settings *menu) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImDrawList *dl = ImGui::GetForegroundDrawList();
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const float L = m_fontLarge->FontSize, S = m_fontSmall->FontSize;
    char line[160], timeBuf[16];

    // --- Information panel (top left) ----------------------------------------
    const int rows = status.walking ? 5 : 4;
    const float px = 16.0f, py = 16.0f, pw = 340.0f, ph = 90.0f + rows * 18.0f;
    drawPanel(dl, px, py, pw, ph);
    float tx = px + 14.0f, y = py + 12.0f;
    dl->AddText(m_fontLarge, L, ImVec2(tx, y), TEXT_TITLE, "BANGLAR DHANKHET");
    y += 26.0f;
    formatTime(world.clock.hour, timeBuf, sizeof(timeBuf));
    std::snprintf(line, sizeof(line), "%s   -   %s", timeBuf, phaseName(world.clock.hour));
    dl->AddText(m_fontLarge, L, ImVec2(tx, y), TEXT_MAIN, line);
    y += 28.0f;
    std::snprintf(line, sizeof(line), "Speed %gx   |   %s   |   Motion %s",
                  world.clock.speed(), world.clock.paused ? "PAUSED" : "Running",
                  world.clock.animate ? "on" : "off");
    dl->AddText(m_fontSmall, S, ImVec2(tx, y), TEXT_SOFT, line);
    const char *cameraText = status.walking ? "Walking (first person)"
                           : status.following ? "Overview, following the farmer"
                                              : "Overview (free orbit)";
    const char *labels[5][2] = {
        {"Weather", weatherName(world.weather.state)},
        {"Crop", cropName(world.crop.stage)},
        {"Farmer", farmerStatus(world.farmer)},
        {"Camera", cameraText},
        {"Underfoot", status.ground ? status.ground : ""},
    };
    for (int r = 0; r < rows; ++r) {
        const auto &row = labels[r];
        y += 18.0f;
        std::snprintf(line, sizeof(line), "%s:  %s", row[0], row[1]);
        dl->AddText(m_fontSmall, S, ImVec2(tx, y), TEXT_SOFT, line);
    }

    // --- 24-hour timeline, coloured by the sky ---------------------------------
    const float ty0 = py + ph + 10.0f, bw = 312.0f, bh = 14.0f, bx = px + 14.0f;
    drawPanel(dl, px, ty0, pw, 80.0f);
    dl->AddText(m_fontSmall, S, ImVec2(bx, ty0 + 9.0f),
                world.clock.paused ? IM_COL32(255, 191, 77, 255) : TEXT_SOFT,
                world.clock.paused ? "24-HOUR CYCLE  -  PAUSED" : "24-HOUR CYCLE");
    const float barY = ty0 + 38.0f;
    const int STEPS = 96;
    for (int i = 0; i < STEPS; ++i) {
        float sky0[3], sky1[3], l[3], s;
        sampleSky(24.0f * i / STEPS, sky0, l, s);
        sampleSky(24.0f * (i + 1) / STEPS, sky1, l, s);
        float x0 = bx + bw * i / STEPS, x1 = bx + bw * (i + 1) / STEPS;
        ImU32 c0 = rgba(sky0[0], sky0[1], sky0[2]), c1 = rgba(sky1[0], sky1[1], sky1[2]);
        dl->AddRectFilledMultiColor(ImVec2(x0, barY), ImVec2(x1 + 0.5f, barY + bh), c0, c1, c1, c0);
    }
    const char *ticks[5] = {"0", "6", "12", "18", "24"};
    for (int i = 0; i < 5; ++i) {
        float lx = bx + bw * i / 4.0f;
        dl->AddRectFilled(ImVec2(lx - 0.5f, barY + bh), ImVec2(lx + 0.5f, barY + bh + 4.0f),
                          rgba(1, 1, 1, 0.6f));
        float tw = m_fontSmall->CalcTextSizeA(S, FLT_MAX, 0.0f, ticks[i]).x;
        dl->AddText(m_fontSmall, S, ImVec2(lx - tw * 0.5f, barY + bh + 5.0f), TEXT_SOFT, ticks[i]);
    }
    float mx = bx + bw * world.clock.hour / 24.0f;
    dl->AddRectFilled(ImVec2(mx - 1.5f, barY - 3.0f), ImVec2(mx + 1.5f, barY + bh + 3.0f),
                      IM_COL32_WHITE);
    dl->AddTriangleFilled(ImVec2(mx - 6.0f, barY - 10.0f), ImVec2(mx + 6.0f, barY - 10.0f),
                          ImVec2(mx, barY - 3.0f), IM_COL32_WHITE);

    // --- Controls panel (bottom left) or a hint ----------------------------------
    if (showHelp) {
        static const char *WALK_ROWS[][2] = {
            {"Mouse", "Look around"},             {"W A S D", "Walk"},
            {"Shift", "Run"},                     {"Ctrl", "Crouch"},
            {"Space", "Jump / step up"},          {"V", "Overview camera"},
            {"M", "Map on / off"},                {"T", "Next tour stop"},
            {"U", "Guided tour on / off"},
            {"P", "Pause / resume time"},         {"[  ]", "Slower / faster"},
            {",  .", "Time -/+ 30 minutes"},      {"1 - 6", "Dawn/Morn/Noon/Aft/Dusk/Night"},
            {"N", "New day (05:00)"},             {"R", "Next weather"},
            {"G", "Next crop stage"},             {"Y", "Next season"},
            {"F", "Freeze / resume motion"},
            {"F12", "Save screenshot (.png)"},    {"F11", "Fullscreen"},
            {"H", "Hide this panel"},             {"Esc", "Menu and settings"},
        };
        static const char *ORBIT_ROWS[][2] = {
            {"Mouse L-drag", "Orbit camera"},     {"Mouse R-drag", "Pan camera"},
            {"Wheel / + -", "Zoom"},              {"W A S D", "Move camera"},
            {"Arrow keys", "Orbit camera"},       {"C", "Follow the farmer"},
            {"Backspace", "Reset camera"},        {"V", "Walk from here"},
            {"P", "Pause / resume time"},         {"[  ]", "Slower / faster"},
            {",  .", "Time -/+ 30 minutes"},      {"1 - 6", "Dawn/Morn/Noon/Aft/Dusk/Night"},
            {"N", "New day (05:00)"},             {"R", "Next weather"},
            {"G", "Next crop stage"},             {"Y", "Next season"},
            {"F", "Freeze / resume motion"},
            {"F12", "Save screenshot (.png)"},    {"F11", "Fullscreen"},
            {"H", "Hide this panel"},             {"Esc", "Menu and settings"},
        };
        const char *(*ROWS)[2] = status.walking ? WALK_ROWS : ORBIT_ROWS;
        const int N = status.walking ? static_cast<int>(sizeof(WALK_ROWS) / sizeof(WALK_ROWS[0]))
                                     : static_cast<int>(sizeof(ORBIT_ROWS) / sizeof(ORBIT_ROWS[0]));
        const int PER_COL = (N + 1) / 2;
        const float lineH = 18.0f, colW = 310.0f, hw = colW * 2.0f + 10.0f;
        const float hh = PER_COL * lineH + 46.0f, hy = screen.y - 16.0f - hh;
        drawPanel(dl, px, hy, hw, hh);
        dl->AddText(m_fontLarge, L, ImVec2(px + 14.0f, hy + 10.0f), TEXT_TITLE, "Controls");
        for (int i = 0; i < N; ++i) {
            float cx = px + 14.0f + (i / PER_COL) * colW;
            float ry = hy + 38.0f + (i % PER_COL) * lineH;
            dl->AddText(m_fontSmall, S, ImVec2(cx, ry), TEXT_KEY, ROWS[i][0]);
            dl->AddText(m_fontSmall, S, ImVec2(cx + 104.0f, ry), TEXT_SOFT, ROWS[i][1]);
        }
    } else {
        const char *hint = "Press H for controls";
        float tw = m_fontSmall->CalcTextSizeA(S, FLT_MAX, 0.0f, hint).x;
        dl->AddText(m_fontSmall, S, ImVec2(screen.x - tw - 16.0f, screen.y - S - 14.0f),
                    IM_COL32(255, 255, 255, 204), hint);
    }

    // --- Information card (bottom centre) ----------------------------------------
    if (status.infoTitle && status.infoText) {
        const float cw = 520.0f, pad = 16.0f;
        ImVec2 wrapped = m_fontSmall->CalcTextSizeA(S, FLT_MAX, 0.0f, status.infoText);
        int lines = static_cast<int>(wrapped.x / (cw - 2 * pad)) + 2;
        float chh = 40.0f + lines * (S + 3.0f), cx = (screen.x - cw) * 0.5f, cy = screen.y - 20.0f - chh;
        drawPanel(dl, cx, cy, cw, chh);
        dl->AddText(m_fontLarge, L, ImVec2(cx + pad, cy + 10.0f), TEXT_TITLE, status.infoTitle);
        dl->AddText(m_fontSmall, S, ImVec2(cx + pad, cy + 36.0f), TEXT_MAIN, status.infoText, nullptr, cw - 2 * pad);
    }

    // --- Minimap (top right, M) ----------------------------------------------------
    if (showMap && !status.stops.empty()) {
        const float ms = 190.0f, mx0 = screen.x - ms - 16.0f, my0 = 16.0f;
        drawPanel(dl, mx0, my0, ms, ms);
        // World range shown: x -150..150 (west-east), z -75..75 is too narrow, so use a square.
        const float R = 160.0f;
        auto toMap = [&](float x, float z) {
            return ImVec2(mx0 + ms * 0.5f + (x / R) * (ms * 0.5f - 8.0f),
                          my0 + ms * 0.5f + (z / R) * (ms * 0.5f - 8.0f));
        };
        dl->AddRectFilled(toMap(-R, -R), toMap(R, R), IM_COL32(52, 82, 42, 255));
        for (const auto &o : mapShapes) {
            if (o.kind == 0) dl->AddLine(toMap(o.x0, o.z0), toMap(o.x1, o.z1), IM_COL32(70, 140, 200, 255), 3.0f);
            else if (o.kind == 1) dl->AddLine(toMap(o.x0, o.z0), toMap(o.x1, o.z1), IM_COL32(170, 140, 100, 255), 3.0f);
            else dl->AddCircleFilled(toMap(o.x0, o.z0), o.x1, o.kind == 2 ? IM_COL32(70, 140, 200, 255) : IM_COL32(120, 100, 70, 255));
        }
        for (size_t i = 0; i + 1 < status.stops.size(); i += 2)
            dl->AddCircleFilled(toMap(status.stops[i], status.stops[i + 1]), 3.0f, IM_COL32(250, 199, 82, 255));
        ImVec2 p = toMap(status.viewX, status.viewZ);
        float a = status.viewYawDeg * 3.14159265f / 180.0f;
        ImVec2 f(-std::sin(a), -std::cos(a)), r(-f.y, f.x);
        dl->AddTriangleFilled(ImVec2(p.x + f.x * 7, p.y + f.y * 7),
                              ImVec2(p.x - f.x * 5 + r.x * 4, p.y - f.y * 5 + r.y * 4),
                              ImVec2(p.x - f.x * 5 - r.x * 4, p.y - f.y * 5 - r.y * 4), IM_COL32_WHITE);
        dl->AddText(m_fontSmall, S, ImVec2(mx0 + 8.0f, my0 + ms - S - 6.0f), TEXT_SOFT, "M map  T stop  U tour");
    }

    // --- Toast (top centre) ------------------------------------------------------
    if (m_toastTimer > 0.0f && !m_toast.empty()) {
        float a = clampf(m_toastTimer / 0.5f, 0.0f, 1.0f);
        ImVec2 ts = m_fontLarge->CalcTextSizeA(L, FLT_MAX, 0.0f, m_toast.c_str());
        float x = (screen.x - ts.x) * 0.5f, ty = 30.0f;
        dl->AddRectFilled(ImVec2(x - 18.0f, ty - 9.0f), ImVec2(x + ts.x + 18.0f, ty + ts.y + 9.0f),
                          rgba(0.04f, 0.06f, 0.09f, 0.7f * a), 4.0f);
        dl->AddText(m_fontLarge, L, ImVec2(x, ty), rgba(1.0f, 0.95f, 0.85f, a), m_toast.c_str());
    }

    // --- Crosshair while walking -----------------------------------------------
    if (status.walking && !menu) {
        ImVec2 c(screen.x * 0.5f, screen.y * 0.5f);
        dl->AddCircleFilled(c, 3.0f, IM_COL32(0, 0, 0, 90));
        dl->AddCircleFilled(c, 2.0f, IM_COL32(255, 255, 255, 200));
    }

    MenuAction action = MenuAction::None;
    if (menu) action = drawMenu(*menu, screen);

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    return action;
}

MenuAction Hud::drawMenu(Settings &st, ImVec2 screen) {
    MenuAction action = MenuAction::None;
    // Dim the scene behind the menu.
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), screen, IM_COL32(0, 0, 0, 110));

    const float w = 400.0f;
    ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y * 0.5f), ImGuiCond_Always,
                            ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(w, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22.0f, 18.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 9.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.04f, 0.06f, 0.09f, 0.92f));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.95f, 0.72f, 0.25f, 0.85f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.80f, 0.35f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.85f, 0.62f, 0.18f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.95f, 0.72f, 0.25f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(0.95f, 0.72f, 0.25f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.16f, 0.19f, 0.24f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.22f, 0.26f, 0.32f, 1.0f));

    ImGui::Begin("Menu", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                     ImGuiWindowFlags_NoSavedSettings);
    ImGui::PushFont(m_fontLarge);
    ImGui::TextColored(ImVec4(0.98f, 0.78f, 0.32f, 1.0f), "Paused");
    ImGui::PopFont();
    ImGui::TextDisabled("Time stands still while this menu is open.");
    ImGui::Separator();

    ImGui::PushFont(m_fontSmall);
    ImGui::PushItemWidth(-150.0f);
    ImGui::TextUnformatted("Controls");
    ImGui::SliderFloat("Mouse sensitivity", &st.mouseSensitivity, 0.2f, 3.0f, "%.1f");
    ImGui::Checkbox("Invert mouse Y", &st.invertY);
    ImGui::SliderFloat("Field of view", &st.fovDeg, 55.0f, 100.0f, "%.0f deg");
    ImGui::Checkbox("Head bob while walking", &st.headBob);
    ImGui::Spacing();
    ImGui::TextUnformatted("Graphics");
    ImGui::Checkbox("Reflections in the water", &st.waterReflections);
    ImGui::Checkbox("Shadows", &st.shadows);
    ImGui::Checkbox("Glow and colour grading", &st.postProcessing);
    ImGui::Spacing();
    ImGui::TextUnformatted("Sound");
    ImGui::SliderFloat("Master volume", &st.masterVolume, 0.0f, 1.0f, "%.2f");
    ImGui::SliderFloat("Footsteps", &st.footstepVolume, 0.0f, 1.0f, "%.2f");
    ImGui::SliderFloat("Ambience", &st.ambienceVolume, 0.0f, 1.0f, "%.2f");
    ImGui::PopItemWidth();
    ImGui::Spacing();
    ImGui::TextDisabled("Press H at any time to show or hide the controls.");
    ImGui::Separator();

    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.06f, 0.02f, 1.0f));
    float bw = (w - 44.0f - 8.0f) * 0.5f;
    if (ImGui::Button("Resume  (Esc)", ImVec2(bw, 34.0f))) action = MenuAction::Resume;
    ImGui::SameLine();
    if (ImGui::Button("Quit", ImVec2(bw, 34.0f))) action = MenuAction::Quit;
    ImGui::PopStyleColor();
    ImGui::PopFont();
    ImGui::End();

    ImGui::PopStyleColor(8);
    ImGui::PopStyleVar(4);
    return action;
}

} // namespace dk
