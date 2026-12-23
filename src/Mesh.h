#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

#include <cstddef>
#include <string>
#include <vector>

constexpr const char* kTextureDiffuse = "texture_diffuse";
constexpr const char* kTextureSpecular = "texture_specular";

struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

struct Texture {
    GLuint id = 0;
    std::string type;
    std::string path;
};

// Полігональна сітка OpenGL (VAO/VBO/EBO, RAII, переміщувана).
class Mesh {
public:
    Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<Texture> textures = {});
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void setTextures(std::vector<Texture> textures);
    void draw() const;
    size_t vertexCount() const { return vertexCount_; }

private:
    void release();

    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;
    size_t vertexCount_ = 0;
    std::vector<Texture> textures_;
};
