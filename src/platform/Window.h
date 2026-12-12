// The application window and OpenGL 3.3 core context (GLFW).
#pragma once

#include <string>

struct GLFWwindow;

namespace dk {

class Window {
public:
    bool create(int width, int height, const std::string &title, bool visible = true);
    void destroy();

    bool shouldClose() const;
    void requestClose();
    void swapBuffers();
    void pollEvents();
    void toggleFullscreen();

    void framebufferSize(int &w, int &h) const;
    double time() const;
    GLFWwindow *handle() const { return m_window; }

private:
    GLFWwindow *m_window = nullptr;
    bool m_fullscreen = false;
    int m_savedX = 80, m_savedY = 60, m_savedW = 1280, m_savedH = 720;
};

} // namespace dk
