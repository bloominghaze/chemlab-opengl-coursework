#pragma once
#include "Camera.h"
#include "Lights.h"
#include "Mesh.h"
#include "Model.h"
#include "Shader.h"
#include "TextureCache.h"

#include <glm/glm.hpp>

#include <array>
#include <memory>
#include <string>
#include <vector>

// Параметри матеріалу поверхні: текстури, блиск, прозорість і масштаб повтору.
struct SurfaceMaterial {
    std::string diffuse;
    std::string specular;
    float shininess = 32.0f;
    float opacity = 1.0f;
    glm::vec3 tint{1.0f};
    float tile = 1.0f;
    bool adjustableOpacity = false;
};

// Локальна система координат площини стіни: u — вправо, v — вгору, n — всередину кімнати.
struct WallPlane {
    glm::vec3 origin;
    glm::vec3 u;
    glm::vec3 v;
    glm::vec3 n;

    glm::mat4 toWorld() const;
};

// Тривимірна сцена «Хімічна лабораторія»: геометрія, імпортовані моделі, освітлення та прозорість.
class Scene {
public:
    explicit Scene(TextureCache& textures);

    void update(float deltaTime);
    void render(const Camera& camera, float aspect);

    void toggleDirLight();
    void toggleCeilingLights();
    void toggleBurnerLight();
    void toggleSpotLight();
    void cycleBurnerColor();
    void adjustGlassOpacity(float delta);
    void printStats() const;

private:
    struct SceneObject {
        Mesh mesh;
        glm::mat4 model;
        float shininess;
        float opacity;
        glm::vec3 tint;
        bool adjustableOpacity;
    };

    struct ImportedInstance {
        std::unique_ptr<Model> model;
        glm::mat4 transform;
        bool adjustableGlass;
    };

    struct Opening {
        float u0, v0, u1, v1;
    };

    void add(Mesh mesh, const glm::mat4& model, const SurfaceMaterial& mat);
    void addBox(const glm::mat4& parent, const glm::vec3& center, const glm::vec3& size, const SurfaceMaterial& mat);
    void addQuad(const glm::mat4& parent, const glm::vec3& center, const glm::vec2& size, const SurfaceMaterial& mat);
    void addCylinder(const glm::mat4& parent, const glm::vec3& center, float radius, float height, const SurfaceMaterial& mat);
    void addFrustum(const glm::mat4& parent, const glm::vec3& center, float rBottom, float rTop, float height, const SurfaceMaterial& mat);
    void addSphere(const glm::mat4& parent, const glm::vec3& center, float radius, const SurfaceMaterial& mat);
    void addTorus(const glm::mat4& parent, const glm::vec3& center, float majorR, float minorR, const SurfaceMaterial& mat);
    void addWallBand(const WallPlane& plane, float width, float vStart, float vEnd, const Opening* hole, const SurfaceMaterial& mat);
    void addImported(const std::string& path, const glm::vec3& pos, float yawDeg, float targetHeight,
                     bool adjustableGlass, void (Scene::*fallback)(const glm::mat4&));

    void buildRoom();
    void buildLeftWindow(const WallPlane& wall);
    void buildFrontDoor(const WallPlane& wall);
    void buildCeilingFixtures();
    void buildPeriodicTable(const WallPlane& wall);
    void buildReagentRack();
    void buildFumeHood();
    void buildSinkCabinetAndBin();
    void buildMainBench();
    void buildAnalyticalBalance();
    void buildBunsenBurner();
    void buildImportedEquipment();
    void buildLights();

    void buildStoolFallback(const glm::mat4& base);
    void buildFlaskFallback(const glm::mat4& base);
    void buildDistillerFallback(const glm::mat4& base);

    std::vector<Texture> resolveTextures(const SurfaceMaterial& mat);
    void uploadObjectUniforms(const glm::mat4& model, float shininess, float opacity, const glm::vec3& tint) const;
    void drawLightMarkers(const glm::mat4& view, const glm::mat4& projection);
    void applyBurnerColor();

    TextureCache& textures_;
    Shader lit_;
    Shader marker_;
    Mesh panelMesh_;
    Mesh flameMesh_;

    std::vector<SceneObject> opaque_;
    std::vector<SceneObject> transparent_;
    std::vector<ImportedInstance> models_;
    std::vector<std::unique_ptr<Model>> loadedModels_;

    DirLight dirLight_;
    std::array<PointLight, 3> pointLights_;
    SpotLight spotLight_;

    size_t burnerColorIdx_ = 0;
    float glassOpacity_ = 0.30f;
    float elapsedTime_ = 0.0f;
};
