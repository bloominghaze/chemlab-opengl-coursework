#pragma once
#include "Mesh.h"
#include "Shader.h"
#include "TextureCache.h"

#include <assimp/material.h>
#include <assimp/scene.h>
#include <glm/glm.hpp>

#include <string>
#include <vector>

// Імпортована 3D-модель (Assimp): підтримка вузлів, сіток, текстур і прозорих матеріалів.
class Model {
public:
    Model(const std::string& relativePath, TextureCache& textures);

    bool isLoaded() const { return loaded_; }
    bool hasTransparency() const;
    void drawOpaque(const Shader& shader) const;
    void drawTransparent(const Shader& shader, const glm::mat4& transform,
                         const glm::vec3& cameraPosition, float opacityOverride) const;
    void printStats() const;

    // Повертає матрицю масштабування та встановлення моделі основою на площину y = 0.
    glm::mat4 fitTransform(float targetHeight) const;

private:
    struct MeshEntry {
        Mesh mesh;
        float opacity;
        glm::vec3 center;
    };

    void processNode(const aiNode* node, const aiScene* scene, const glm::mat4& parentTransform);
    MeshEntry processMesh(const aiMesh* mesh, const aiScene* scene, const glm::mat4& transform);
    Texture loadMaterialTexture(const aiMaterial* material, const aiScene* scene,
                                aiTextureType type, const char* typeName);

    TextureCache& textures_;
    std::string path_;
    std::string directory_;
    std::vector<MeshEntry> meshes_;
    std::vector<Texture> textures_loaded;
    glm::vec3 boundsMin_{1e30f};
    glm::vec3 boundsMax_{-1e30f};
    size_t vertexCount_ = 0;
    bool loaded_ = false;
};
