#include "TextureCache.h"

#include "Paths.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <cstdio>
#include <iostream>
#include <vector>

TextureCache::TextureCache() {
    stbi_set_flip_vertically_on_load(true);
}

TextureCache::~TextureCache() {
    for (const auto& entry : textures_) {
        glDeleteTextures(1, &entry.second);
    }
}

GLuint TextureCache::uploadRGBA(const unsigned char* pixels, int width, int height) const {
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return id;
}

GLuint TextureCache::solid(const glm::vec3& color) {
    char key[64];
    std::snprintf(key, sizeof(key), "solid:%.3f,%.3f,%.3f", color.r, color.g, color.b);
    auto it = textures_.find(key);
    if (it != textures_.end()) {
        return it->second;
    }
    const unsigned char px[4] = {
        static_cast<unsigned char>(glm::clamp(color.r, 0.0f, 1.0f) * 255.0f),
        static_cast<unsigned char>(glm::clamp(color.g, 0.0f, 1.0f) * 255.0f),
        static_cast<unsigned char>(glm::clamp(color.b, 0.0f, 1.0f) * 255.0f),
        255};
    const GLuint id = uploadRGBA(px, 1, 1);
    textures_.emplace(key, id);
    return id;
}

GLuint TextureCache::tryLoad(const std::string& relativePath) {
    const std::string key = Paths::normalizeKey(relativePath);
    auto it = textures_.find(key);
    if (it != textures_.end()) {
        return it->second;
    }

    std::vector<unsigned char> raw;
    if (!Paths::readBinary(Paths::resource(key), raw)) {
        return 0;
    }
    int w = 0;
    int h = 0;
    int ch = 0;
    unsigned char* pixels = stbi_load_from_memory(raw.data(), static_cast<int>(raw.size()), &w, &h, &ch, 4);
    if (!pixels) {
        return 0;
    }
    const GLuint id = uploadRGBA(pixels, w, h);
    stbi_image_free(pixels);
    textures_.emplace(key, id);
    return id;
}

GLuint TextureCache::load(const std::string& relativePath) {
    const GLuint id = tryLoad(relativePath);
    if (id != 0) {
        return id;
    }
    std::cerr << "[Увага] Текстуру не знайдено, використано заглушку: " << relativePath << '\n';
    return solid(glm::vec3(1.0f));
}

GLuint TextureCache::loadFromMemory(const std::string& key, const unsigned char* data, int size) {
    auto it = textures_.find(key);
    if (it != textures_.end()) {
        return it->second;
    }
    int w = 0;
    int h = 0;
    int ch = 0;
    unsigned char* pixels = stbi_load_from_memory(data, size, &w, &h, &ch, 4);
    if (!pixels) {
        std::cerr << "[Увага] Вбудовану текстуру не декодовано: " << key << '\n';
        return solid(glm::vec3(1.0f));
    }
    const GLuint id = uploadRGBA(pixels, w, h);
    stbi_image_free(pixels);
    textures_.emplace(key, id);
    return id;
}
