#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

#include <string>
#include <unordered_map>

// Кеш 2D-текстур OpenGL (завантаження через stb_image, генерація mipmap, однотонні заглушки).
class TextureCache {
public:
    TextureCache();
    ~TextureCache();

    TextureCache(const TextureCache&) = delete;
    TextureCache& operator=(const TextureCache&) = delete;

    GLuint load(const std::string& relativePath);
    GLuint tryLoad(const std::string& relativePath);
    GLuint loadFromMemory(const std::string& key, const unsigned char* data, int size);
    GLuint solid(const glm::vec3& color);

private:
    GLuint uploadRGBA(const unsigned char* pixels, int width, int height) const;

    std::unordered_map<std::string, GLuint> textures_;
};
