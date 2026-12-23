#include "Shader.h"

#include "Paths.h"

#include <glm/gtc/type_ptr.hpp>

#include <stdexcept>
#include <utility>

Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath) {
    std::string vertCode;
    std::string fragCode;
    if (!Paths::readText(Paths::resource(vertexPath), vertCode)) {
        throw std::runtime_error("Не вдалося відкрити вершинний шейдер: " + vertexPath);
    }
    if (!Paths::readText(Paths::resource(fragmentPath), fragCode)) {
        throw std::runtime_error("Не вдалося відкрити фрагментний шейдер: " + fragmentPath);
    }

    const GLuint vs = compile(GL_VERTEX_SHADER, vertCode, vertexPath);
    GLuint fs = 0;
    try {
        fs = compile(GL_FRAGMENT_SHADER, fragCode, fragmentPath);
    } catch (...) {
        glDeleteShader(vs);
        throw;
    }

    id_ = glCreateProgram();
    glAttachShader(id_, vs);
    glAttachShader(id_, fs);
    glLinkProgram(id_);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = 0;
    glGetProgramiv(id_, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(id_, sizeof(log), nullptr, log);
        glDeleteProgram(id_);
        id_ = 0;
        throw std::runtime_error("Помилка лінкування шейдерної програми:\n" + std::string(log));
    }
}

Shader::~Shader() {
    if (id_ != 0) {
        glDeleteProgram(id_);
    }
}

Shader::Shader(Shader&& other) noexcept
    : id_(std::exchange(other.id_, 0)), cache_(std::move(other.cache_)) {}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (id_ != 0) {
            glDeleteProgram(id_);
        }
        id_ = std::exchange(other.id_, 0);
        cache_ = std::move(other.cache_);
    }
    return *this;
}

GLuint Shader::compile(GLenum type, const std::string& source, const std::string& label) {
    const GLuint shader = glCreateShader(type);
    const char* ptr = source.c_str();
    glShaderSource(shader, 1, &ptr, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error("Помилка компіляції шейдера " + label + ":\n" + log);
    }
    return shader;
}

void Shader::use() const {
    glUseProgram(id_);
}

GLint Shader::uniformLocation(const std::string& name) const {
    auto it = cache_.find(name);
    if (it != cache_.end()) {
        return it->second;
    }
    const GLint loc = glGetUniformLocation(id_, name.c_str());
    cache_.emplace(name, loc);
    return loc;
}

void Shader::setBool(const std::string& name, bool value) const {
    glUniform1i(uniformLocation(name), value ? 1 : 0);
}

void Shader::setInt(const std::string& name, int value) const {
    glUniform1i(uniformLocation(name), value);
}

void Shader::setFloat(const std::string& name, float value) const {
    glUniform1f(uniformLocation(name), value);
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) const {
    glUniform3fv(uniformLocation(name), 1, glm::value_ptr(value));
}

void Shader::setMat3(const std::string& name, const glm::mat3& value) const {
    glUniformMatrix3fv(uniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setMat4(const std::string& name, const glm::mat4& value) const {
    glUniformMatrix4fv(uniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}
