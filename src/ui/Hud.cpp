#include "ui/Hud.h"

#include "core/MathUtil.h"
#include "core/Paths.h"
#include "gameplay/OrbitCamera.h"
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

void Hud::render(const World &world, const OrbitCamera &camera) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImDrawList *dl = ImGui::GetForegroundDrawList();
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const float L = m_fontLarge->FontSize, S = m_fontSmall->FontSize;
    char line[160], timeBuf[16];

    // --- Information panel (top left) ----------------------------------------
    const float px = 16.0f, py = 16.0f, pw = 340.0f, ph = 162.0f;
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
    const char *labels[4][2] = {
        {"Weather", world.weather.raining ? "Monsoon rain" : "Clear sky"},
        {"Crop", cropName(world.crop.stage)},
        {"Farmer", farmerStatus(world.farmer)},
        {"Camera", camera.following() ? "Following the farmer" : "Free orbit"},
    };
    for (const auto &row : labels) {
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
        static const char *ROWS[][2] = {
            {"Mouse L-drag", "Orbit camera"},     {"Mouse R-drag", "Pan camera"},
            {"Wheel / + -", "Zoom"},              {"W A S D", "Move camera"},
            {"Arrow keys", "Orbit camera"},       {"C", "Follow the farmer"},
            {"R", "Reset camera"},                {"Space", "Pause / resume time"},
            {"[  ]", "Slower / faster"},          {",  .", "Time -/+ 30 minutes"},
            {"1 - 6", "Dawn/Morn/Noon/Aft/Dusk/Night"}, {"T", "Restart day (05:00)"},
            {"M", "Monsoon rain on/off"},         {"G", "Next crop stage"},
            {"F", "Freeze / resume motion"},      {"P", "Save screenshot (.png)"},
            {"F11", "Fullscreen"},                {"H", "Hide this panel"},
            {"Esc", "Quit"},
        };
        const int N = sizeof(ROWS) / sizeof(ROWS[0]);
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

    // --- Toast (top centre) ------------------------------------------------------
    if (m_toastTimer > 0.0f && !m_toast.empty()) {
        float a = clampf(m_toastTimer / 0.5f, 0.0f, 1.0f);
        ImVec2 ts = m_fontLarge->CalcTextSizeA(L, FLT_MAX, 0.0f, m_toast.c_str());
        float x = (screen.x - ts.x) * 0.5f, ty = 30.0f;
        dl->AddRectFilled(ImVec2(x - 18.0f, ty - 9.0f), ImVec2(x + ts.x + 18.0f, ty + ts.y + 9.0f),
                          rgba(0.04f, 0.06f, 0.09f, 0.7f * a), 4.0f);
        dl->AddText(m_fontLarge, L, ImVec2(x, ty), rgba(1.0f, 0.95f, 0.85f, a), m_toast.c_str());
    }

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

} // namespace dk
