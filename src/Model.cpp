#include "Model.h"

#include "Paths.h"

#include <assimp/IOStream.hpp>
#include <assimp/IOSystem.hpp>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

namespace {

// Потік вводу Assimp на базі std::ifstream для коректної роботи з Unicode-шляхами.
class UnicodeIOStream : public Assimp::IOStream {
public:
    explicit UnicodeIOStream(const fs::path& path) : file_(path, std::ios::binary) {
        if (file_) {
            file_.seekg(0, std::ios::end);
            size_ = static_cast<size_t>(file_.tellg());
            file_.seekg(0, std::ios::beg);
        }
    }

    bool isOpen() const { return file_.is_open(); }

    size_t Read(void* buffer, size_t size, size_t count) override {
        file_.read(static_cast<char*>(buffer), static_cast<std::streamsize>(size * count));
        const size_t bytes = static_cast<size_t>(file_.gcount());
        file_.clear();
        return size == 0 ? 0 : bytes / size;
    }

    size_t Write(const void*, size_t, size_t) override { return 0; }

    aiReturn Seek(size_t offset, aiOrigin origin) override {
        file_.clear();
        const std::ios::seekdir dir = origin == aiOrigin_SET ? std::ios::beg
                                    : origin == aiOrigin_CUR ? std::ios::cur
                                                             : std::ios::end;
        file_.seekg(static_cast<std::streamoff>(offset), dir);
        return file_ ? aiReturn_SUCCESS : aiReturn_FAILURE;
    }

    size_t Tell() const override { return static_cast<size_t>(file_.tellg()); }
    size_t FileSize() const override { return size_; }
    void Flush() override {}

private:
    mutable std::ifstream file_;
    size_t size_ = 0;
};

// Потік вводу Assimp у пам'яті для зчитування резервних вбудованих ресурсів.
class MemoryIOStream : public Assimp::IOStream {
public:
    explicit MemoryIOStream(std::vector<unsigned char> data) : data_(std::move(data)) {}

    size_t Read(void* buffer, size_t size, size_t count) override {
        if (size == 0 || pos_ >= data_.size()) {
            return 0;
        }
        const size_t items = std::min(count, (data_.size() - pos_) / size);
        const size_t bytes = items * size;
        std::copy_n(data_.data() + pos_, bytes, static_cast<unsigned char*>(buffer));
        pos_ += bytes;
        return items;
    }

    size_t Write(const void*, size_t, size_t) override { return 0; }

    aiReturn Seek(size_t offset, aiOrigin origin) override {
        size_t target = 0;
        if (origin == aiOrigin_SET) {
            target = offset;
        } else if (origin == aiOrigin_CUR) {
            target = pos_ + offset;
        } else {
            target = data_.size() + offset;
        }
        if (target > data_.size()) {
            return aiReturn_FAILURE;
        }
        pos_ = target;
        return aiReturn_SUCCESS;
    }

    size_t Tell() const override { return pos_; }
    size_t FileSize() const override { return data_.size(); }
    void Flush() override {}

private:
    std::vector<unsigned char> data_;
    size_t pos_ = 0;
};

class UnicodeIOSystem : public Assimp::IOSystem {
public:
    bool Exists(const char* file) const override { return Paths::hasResource(fs::u8path(file)); }
    char getOsSeparator() const override { return '/'; }

    Assimp::IOStream* Open(const char* file, const char* mode = "rb") override {
        if (mode[0] != 'r') {
            return nullptr;
        }
        const fs::path path = fs::u8path(file);
        auto* stream = new UnicodeIOStream(path);
        if (stream->isOpen()) {
            return stream;
        }
        delete stream;
        std::vector<unsigned char> bytes;
        if (Paths::readBinary(path, bytes)) {
            return new MemoryIOStream(std::move(bytes));
        }
        return nullptr;
    }

    void Close(Assimp::IOStream* stream) override { delete stream; }
};

constexpr float kOpaqueThreshold = 0.99f;

glm::mat4 toGlm(const aiMatrix4x4& m) {
    return glm::mat4(m.a1, m.b1, m.c1, m.d1,
                     m.a2, m.b2, m.c2, m.d2,
                     m.a3, m.b3, m.c3, m.d3,
                     m.a4, m.b4, m.c4, m.d4);
}

}

Model::Model(const std::string& relativePath, TextureCache& textures)
    : textures_(textures), path_(relativePath) {
    directory_ = fs::u8path(relativePath).parent_path().generic_string();

    Assimp::Importer importer;
    importer.SetIOHandler(new UnicodeIOSystem());
    const aiScene* scene = importer.ReadFile(
        Paths::resource(relativePath).generic_u8string(),
        aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenSmoothNormals | aiProcess_JoinIdenticalVertices);

    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
        std::cerr << "[Увага] Модель не завантажено (застосовано заглушку): " << relativePath << '\n';
        return;
    }

    processNode(scene->mRootNode, scene, glm::mat4(1.0f));
    loaded_ = !meshes_.empty();
}

void Model::processNode(const aiNode* node, const aiScene* scene, const glm::mat4& parentTransform) {
    const glm::mat4 transform = parentTransform * toGlm(node->mTransformation);
    for (unsigned int i = 0; i < node->mNumMeshes; ++i) {
        meshes_.push_back(processMesh(scene->mMeshes[node->mMeshes[i]], scene, transform));
    }
    for (unsigned int i = 0; i < node->mNumChildren; ++i) {
        processNode(node->mChildren[i], scene, transform);
    }
}

Model::MeshEntry Model::processMesh(const aiMesh* mesh, const aiScene* scene, const glm::mat4& transform) {
    const glm::mat3 normalMat = glm::mat3(glm::transpose(glm::inverse(transform)));

    std::vector<Vertex> vertices;
    vertices.reserve(mesh->mNumVertices);
    glm::vec3 meshMin(1e30f);
    glm::vec3 meshMax(-1e30f);
    for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
        Vertex v{};
        const glm::vec3 pos(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
        v.Position = glm::vec3(transform * glm::vec4(pos, 1.0f));
        if (mesh->HasNormals()) {
            const glm::vec3 norm(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);
            v.Normal = glm::normalize(normalMat * norm);
        }
        if (mesh->mTextureCoords[0]) {
            v.TexCoords = {mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y};
        }
        meshMin = glm::min(meshMin, v.Position);
        meshMax = glm::max(meshMax, v.Position);
        boundsMin_ = glm::min(boundsMin_, v.Position);
        boundsMax_ = glm::max(boundsMax_, v.Position);
        vertices.push_back(v);
    }
    vertexCount_ += vertices.size();

    std::vector<unsigned int> indices;
    for (unsigned int i = 0; i < mesh->mNumFaces; ++i) {
        const aiFace& face = mesh->mFaces[i];
        indices.insert(indices.end(), face.mIndices, face.mIndices + face.mNumIndices);
    }

    const aiMaterial* mat = scene->mMaterials[mesh->mMaterialIndex];
    std::vector<Texture> textures;
    textures.push_back(loadMaterialTexture(mat, scene, aiTextureType_DIFFUSE, kTextureDiffuse));
    textures.push_back(loadMaterialTexture(mat, scene, aiTextureType_SPECULAR, kTextureSpecular));

    float opacity = 1.0f;
    mat->Get(AI_MATKEY_OPACITY, opacity);
    return MeshEntry{Mesh(std::move(vertices), std::move(indices), std::move(textures)), opacity, (meshMin + meshMax) * 0.5f};
}

Texture Model::loadMaterialTexture(const aiMaterial* material, const aiScene* scene,
                                   aiTextureType type, const char* typeName) {
    Texture tex;
    tex.type = typeName;

    if (material->GetTextureCount(type) > 0) {
        aiString name;
        material->GetTexture(type, 0, &name);
        const std::string ref = name.C_Str();

        for (const Texture& loaded : textures_loaded) {
            if (loaded.path == ref && loaded.type == typeName) {
                return loaded;
            }
        }

        if (!ref.empty() && ref[0] == '*') {
            const aiTexture* embedded = scene->GetEmbeddedTexture(ref.c_str());
            if (embedded && embedded->mHeight == 0) {
                tex.id = textures_.loadFromMemory(path_ + ref,
                                                  reinterpret_cast<const unsigned char*>(embedded->pcData),
                                                  static_cast<int>(embedded->mWidth));
            }
        } else {
            const std::string rel = directory_.empty() ? ref : directory_ + "/" + ref;
            tex.id = textures_.tryLoad(rel);
        }
        if (tex.id != 0) {
            tex.path = ref;
            textures_loaded.push_back(tex);
            return tex;
        }
    }

    aiColor3D color(1.0f, 1.0f, 1.0f);
    if (type == aiTextureType_SPECULAR) {
        if (material->Get(AI_MATKEY_COLOR_SPECULAR, color) != AI_SUCCESS) {
            color = aiColor3D(0.3f, 0.3f, 0.3f);
        }
    } else {
        material->Get(AI_MATKEY_COLOR_DIFFUSE, color);
    }
    tex.id = textures_.solid(glm::vec3(color.r, color.g, color.b));
    return tex;
}

void Model::drawOpaque(const Shader& shader) const {
    shader.setFloat("opacity", 1.0f);
    for (const MeshEntry& entry : meshes_) {
        if (entry.opacity >= kOpaqueThreshold) {
            entry.mesh.draw();
        }
    }
}

void Model::drawTransparent(const Shader& shader, const glm::mat4& transform,
                            const glm::vec3& cameraPosition, float opacityOverride) const {
    std::vector<const MeshEntry*> sorted;
    for (const MeshEntry& entry : meshes_) {
        if (entry.opacity < kOpaqueThreshold) {
            sorted.push_back(&entry);
        }
    }
    auto dist = [&](const MeshEntry* e) {
        return glm::length(glm::vec3(transform * glm::vec4(e->center, 1.0f)) - cameraPosition);
    };
    std::sort(sorted.begin(), sorted.end(), [&](const MeshEntry* a, const MeshEntry* b) { return dist(a) > dist(b); });

    for (const MeshEntry* entry : sorted) {
        const float alpha = opacityOverride > 0.0f ? opacityOverride : entry->opacity;
        shader.setFloat("opacity", alpha);
        entry->mesh.draw();
    }
}

bool Model::hasTransparency() const {
    return std::any_of(meshes_.begin(), meshes_.end(),
                       [](const MeshEntry& entry) { return entry.opacity < kOpaqueThreshold; });
}

void Model::printStats() const {
    std::cout << "Модель " << path_ << ": ";
    if (!loaded_) {
        std::cout << "не завантажена (використано заглушку)\n";
        return;
    }
    const auto transparent = std::count_if(meshes_.begin(), meshes_.end(),
                                           [](const MeshEntry& e) { return e.opacity < kOpaqueThreshold; });
    std::cout << "мешів - " << meshes_.size() << " (прозорих - " << transparent << "), вершин - " << vertexCount_
              << ", текстур - " << textures_loaded.size() << '\n';
}

glm::mat4 Model::fitTransform(float targetHeight) const {
    const glm::vec3 size = boundsMax_ - boundsMin_;
    const float scale = size.y > 0.0f ? targetHeight / size.y : 1.0f;
    const glm::vec3 center = (boundsMin_ + boundsMax_) * 0.5f;
    return glm::scale(glm::mat4(1.0f), glm::vec3(scale)) *
           glm::translate(glm::mat4(1.0f), glm::vec3(-center.x, -boundsMin_.y, -center.z));
}
