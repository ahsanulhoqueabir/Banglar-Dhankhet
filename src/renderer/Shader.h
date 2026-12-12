// A compiled and linked GLSL program with cached uniform lookups.
#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>

#include <string>
#include <unordered_map>

namespace dk {

class Shader {
public:
    Shader() = default;
    ~Shader();
    Shader(const Shader &) = delete;
    Shader &operator=(const Shader &) = delete;

    // Load "<name>.vert" and "<name>.frag" from the shaders/ folder.
    bool load(const std::string &name);
    void use() const { glUseProgram(m_program); }
    GLuint id() const { return m_program; }

    void set(const char *name, int v);
    void set(const char *name, float v);
    void set(const char *name, const glm::vec2 &v);
    void set(const char *name, const glm::vec3 &v);
    void set(const char *name, const glm::vec4 &v);
    void set(const char *name, const glm::mat4 &m);

private:
    GLint location(const char *name);

    GLuint m_program = 0;
    std::unordered_map<std::string, GLint> m_locations;
};

} // namespace dk
