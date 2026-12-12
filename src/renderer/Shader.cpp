#include "renderer/Shader.h"

#include "core/Paths.h"

#include <glm/gtc/type_ptr.hpp>

#include <cstdio>

namespace dk {
namespace {

GLuint compile(GLenum type, const std::string &src, const std::string &label) {
    GLuint s = glCreateShader(type);
    const char *p = src.c_str();
    glShaderSource(s, 1, &p, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Shader compile error in %s:\n%s\n", label.c_str(), log);
        glDeleteShader(s);
        return 0;
    }
    return s;
}

// Replace lines of the form  #include "file.glsl"  with that file's text.
std::string resolveIncludes(const std::string &src, int depth = 0) {
    if (depth > 4) return src;
    std::string out;
    size_t pos = 0;
    while (pos < src.size()) {
        size_t end = src.find('\n', pos);
        if (end == std::string::npos) end = src.size();
        std::string line = src.substr(pos, end - pos);
        size_t inc = line.find("#include");
        if (inc != std::string::npos) {
            size_t q0 = line.find('"', inc), q1 = line.rfind('"');
            std::string body;
            if (q0 != std::string::npos && q1 > q0 &&
                readTextFile(dataPath("shaders/" + line.substr(q0 + 1, q1 - q0 - 1)), body)) {
                out += resolveIncludes(body, depth + 1);
            } else {
                std::fprintf(stderr, "Shader include not found: %s\n", line.c_str());
            }
        } else {
            out += line;
        }
        out += '\n';
        pos = end + 1;
    }
    return out;
}

} // namespace

Shader::~Shader() {
    if (m_program) glDeleteProgram(m_program);
}

bool Shader::load(const std::string &name) {
    std::string vsPath = dataPath("shaders/" + name + ".vert");
    std::string fsPath = dataPath("shaders/" + name + ".frag");
    std::string vsSrc, fsSrc;
    if (!readTextFile(vsPath, vsSrc) || !readTextFile(fsPath, fsSrc)) {
        std::fprintf(stderr, "Could not read shader files for '%s' (looked in %s)\n",
                     name.c_str(), vsPath.c_str());
        return false;
    }
    vsSrc = resolveIncludes(vsSrc);
    fsSrc = resolveIncludes(fsSrc);
    GLuint vs = compile(GL_VERTEX_SHADER, vsSrc, vsPath);
    GLuint fs = compile(GL_FRAGMENT_SHADER, fsSrc, fsPath);
    if (!vs || !fs) return false;

    m_program = glCreateProgram();
    glAttachShader(m_program, vs);
    glAttachShader(m_program, fs);
    glLinkProgram(m_program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = 0;
    glGetProgramiv(m_program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(m_program, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Shader link error in '%s':\n%s\n", name.c_str(), log);
        glDeleteProgram(m_program);
        m_program = 0;
        return false;
    }
    return true;
}

GLint Shader::location(const char *name) {
    auto it = m_locations.find(name);
    if (it != m_locations.end()) return it->second;
    GLint loc = glGetUniformLocation(m_program, name);
    m_locations.emplace(name, loc);
    return loc;
}

void Shader::set(const char *name, int v) { glUniform1i(location(name), v); }
void Shader::set(const char *name, float v) { glUniform1f(location(name), v); }
void Shader::set(const char *name, const glm::vec3 &v) {
    glUniform3fv(location(name), 1, glm::value_ptr(v));
}
void Shader::set(const char *name, const glm::vec2 &v) {
    glUniform2fv(location(name), 1, glm::value_ptr(v));
}
void Shader::set(const char *name, const glm::vec4 &v) {
    glUniform4fv(location(name), 1, glm::value_ptr(v));
}
void Shader::set(const char *name, const glm::mat4 &m) {
    glUniformMatrix4fv(location(name), 1, GL_FALSE, glm::value_ptr(m));
}

} // namespace dk
