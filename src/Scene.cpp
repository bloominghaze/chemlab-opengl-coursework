#include "Scene.h"

#include "Geometry.h"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numeric>

namespace {

constexpr float kRoomW = 5.2f;
constexpr float kRoomD = 4.6f;
constexpr float kRoomH = 2.85f;
constexpr float kHalfW = kRoomW * 0.5f;
constexpr float kHalfD = kRoomD * 0.5f;
constexpr float kTileH = 1.42f;
constexpr float kBenchTopY = 0.88f;

constexpr float kMinOpacity = 0.1f;
constexpr float kMaxOpacity = 0.9f;

const glm::vec3 kLeftLampPos{-0.82f, 2.74f, -1.28f};
const glm::vec3 kRightLampPos{0.82f, 2.74f, -1.28f};
const glm::vec3 kBurnerBasePos{0.60f, kBenchTopY, 0.02f};
const glm::vec3 kBurnerFlamePos{0.60f, kBenchTopY + 0.31f, 0.02f};

struct FlamePreset {
    const char* name;
    glm::vec3 color;
};

// Характерні кольори полум'я в хімічних дослідах (натрій, пропан, мідь, літій, калій).
const std::array<FlamePreset, 5> kFlamePresets = {{
    {"помаранчевий (натрій)", {1.00f, 0.62f, 0.18f}},
    {"синій (газовий)",       {0.25f, 0.55f, 1.00f}},
    {"смарагдовий (мідь)",    {0.20f, 0.92f, 0.42f}},
    {"малиновий (літій)",     {0.96f, 0.22f, 0.45f}},
    {"фіолетовий (калій)",    {0.72f, 0.38f, 0.98f}},
}};

const SurfaceMaterial kLinoleumMat{"textures/floor_linoleum.jpg", "textures/floor_linoleum_spec.jpg", 24.0f, 1.0f, {1.0f, 1.0f, 1.0f}, 1.4f};
const SurfaceMaterial kTileMat{"textures/wall_tile.jpg", "textures/wall_tile_spec.jpg", 72.0f, 1.0f, {1.0f, 1.0f, 1.0f}, 1.0f};
const SurfaceMaterial kCreamWallMat{"textures/wall_cream.jpg", "", 10.0f, 1.0f, {1.0f, 1.0f, 1.0f}, 1.6f};
const SurfaceMaterial kCeilingMat{"textures/ceiling_grid.jpg", "", 12.0f, 1.0f, {1.0f, 1.0f, 1.0f}, 1.2f};
const SurfaceMaterial kBenchTopMat{"textures/bench_top.jpg", "textures/bench_top_spec.jpg", 96.0f, 1.0f, {1.0f, 1.0f, 1.0f}, 1.2f};
const SurfaceMaterial kCabinetMat{"textures/cabinet_white.jpg", "", 28.0f, 1.0f, {0.96f, 0.96f, 0.95f}, 1.0f};
const SurfaceMaterial kSteelMat{"textures/steel_brushed.jpg", "textures/steel_brushed_spec.jpg", 96.0f, 1.0f, {1.0f, 1.0f, 1.0f}, 0.8f};
const SurfaceMaterial kDarkMetalMat{"textures/steel_brushed.jpg", "textures/steel_brushed_spec.jpg", 48.0f, 1.0f, {0.32f, 0.34f, 0.36f}, 0.8f};
const SurfaceMaterial kCardboardMat{"textures/cardboard.jpg", "", 8.0f, 1.0f, {1.0f, 1.0f, 1.0f}, 0.6f};
const SurfaceMaterial kWhiteTrimMat{"", "", 24.0f, 1.0f, {0.93f, 0.94f, 0.93f}, 1.0f};
const SurfaceMaterial kDarkInteriorMat{"", "", 16.0f, 1.0f, {0.26f, 0.28f, 0.28f}, 1.0f};
const SurfaceMaterial kGreenBinMat{"", "", 42.0f, 1.0f, {0.06f, 0.50f, 0.27f}, 1.0f};
const SurfaceMaterial kAmberBottleMat{"", "", 96.0f, 1.0f, {0.26f, 0.11f, 0.04f}, 1.0f};
const SurfaceMaterial kBlackPlasticMat{"", "", 36.0f, 1.0f, {0.10f, 0.10f, 0.11f}, 1.0f};
const SurfaceMaterial kBlueGloveMat{"", "", 20.0f, 1.0f, {0.14f, 0.42f, 0.90f}, 1.0f};
const SurfaceMaterial kBurnerBlueMat{"", "", 64.0f, 1.0f, {0.10f, 0.24f, 0.82f}, 1.0f};
const SurfaceMaterial kBrassMat{"", "", 88.0f, 1.0f, {0.74f, 0.60f, 0.30f}, 1.0f};
const SurfaceMaterial kWindowGlassMat{"", "", 112.0f, 0.30f, {0.78f, 0.90f, 0.95f}, 1.0f, true};
const SurfaceMaterial kLabGlassMat{"", "", 128.0f, 0.30f, {0.82f, 0.92f, 0.96f}, 1.0f, true};

glm::mat4 translate(const glm::mat4& parent, const glm::vec3& offset) {
    return glm::translate(parent, offset);
}

glm::mat4 rotateX(const glm::mat4& parent, float deg) {
    return glm::rotate(parent, glm::radians(deg), glm::vec3(1.0f, 0.0f, 0.0f));
}

glm::mat4 rotateY(const glm::mat4& parent, float deg) {
    return glm::rotate(parent, glm::radians(deg), glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 rotateZ(const glm::mat4& parent, float deg) {
    return glm::rotate(parent, glm::radians(deg), glm::vec3(0.0f, 0.0f, 1.0f));
}

}

glm::mat4 WallPlane::toWorld() const {
    return glm::mat4(
        glm::vec4(u, 0.0f),
        glm::vec4(v, 0.0f),
        glm::vec4(n, 0.0f),
        glm::vec4(origin, 1.0f));
}

Scene::Scene(TextureCache& textures)
    : textures_(textures),
      lit_("shaders/lit.vert", "shaders/lit.frag"),
      marker_("shaders/light_marker.vert", "shaders/light_marker.frag"),
      panelMesh_(Geometry::box({0.64f, 0.018f, 0.56f})),
      flameMesh_(Geometry::frustum(0.016f, 0.001f, 0.095f, 20)) {
    lit_.use();
    lit_.setInt("material.diffuse", 0);
    lit_.setInt("material.specular", 1);

    buildRoom();
    buildCeilingFixtures();
    buildReagentRack();
    buildFumeHood();
    buildSinkCabinetAndBin();
    buildMainBench();
    buildAnalyticalBalance();
    buildBunsenBurner();
    buildImportedEquipment();
    buildLights();
}

std::vector<Texture> Scene::resolveTextures(const SurfaceMaterial& mat) {
    Texture diff{};
    diff.type = kTextureDiffuse;
    diff.id = mat.diffuse.empty() ? textures_.solid(glm::vec3(1.0f)) : textures_.load(mat.diffuse);

    Texture spec{};
    spec.type = kTextureSpecular;
    spec.id = mat.specular.empty() ? textures_.solid(glm::vec3(0.28f)) : textures_.load(mat.specular);
    return {diff, spec};
}

void Scene::add(Mesh mesh, const glm::mat4& model, const SurfaceMaterial& mat) {
    mesh.setTextures(resolveTextures(mat));
    const float alpha = mat.adjustableOpacity ? glassOpacity_ : mat.opacity;
    SceneObject obj{std::move(mesh), model, mat.shininess, alpha, mat.tint, mat.adjustableOpacity};
    if (alpha < 0.99f || mat.adjustableOpacity) {
        transparent_.push_back(std::move(obj));
    } else {
        opaque_.push_back(std::move(obj));
    }
}

void Scene::addBox(const glm::mat4& parent, const glm::vec3& center, const glm::vec3& size, const SurfaceMaterial& mat) {
    add(Geometry::box(size, mat.tile), translate(parent, center), mat);
}

void Scene::addQuad(const glm::mat4& parent, const glm::vec3& center, const glm::vec2& size, const SurfaceMaterial& mat) {
    add(Geometry::quad(size.x, size.y, mat.tile), translate(parent, center), mat);
}

void Scene::addCylinder(const glm::mat4& parent, const glm::vec3& center, float radius, float height, const SurfaceMaterial& mat) {
    add(Geometry::cylinder(radius, height, 24, mat.tile), translate(parent, center), mat);
}

void Scene::addFrustum(const glm::mat4& parent, const glm::vec3& center, float rBottom, float rTop, float height, const SurfaceMaterial& mat) {
    add(Geometry::frustum(rBottom, rTop, height, 24, mat.tile), translate(parent, center), mat);
}

void Scene::addSphere(const glm::mat4& parent, const glm::vec3& center, float radius, const SurfaceMaterial& mat) {
    add(Geometry::sphere(radius, 22, 14), translate(parent, center), mat);
}

void Scene::addTorus(const glm::mat4& parent, const glm::vec3& center, float majorR, float minorR, const SurfaceMaterial& mat) {
    add(Geometry::torus(majorR, minorR, 28, 12), translate(parent, center), mat);
}

// Будує горизонтальну смугу стіни з можливим прямокутним прорізом (вікно чи двері).
void Scene::addWallBand(const WallPlane& plane, float width, float vStart, float vEnd,
                        const Opening* hole, const SurfaceMaterial& mat) {
    const glm::mat4 base = plane.toWorld();
    auto strip = [&](float u0, float v0, float u1, float v1) {
        if (u1 - u0 > 0.002f && v1 - v0 > 0.002f) {
            addQuad(base, {(u0 + u1) * 0.5f, (v0 + v1) * 0.5f, 0.0f}, {u1 - u0, v1 - v0}, mat);
        }
    };
    if (!hole || hole->v1 <= vStart || hole->v0 >= vEnd) {
        strip(0.0f, vStart, width, vEnd);
        return;
    }
    const float h0 = std::max(vStart, hole->v0);
    const float h1 = std::min(vEnd, hole->v1);
    strip(0.0f, vStart, width, h0);
    strip(0.0f, h1, width, vEnd);
    strip(0.0f, h0, hole->u0, h1);
    strip(hole->u1, h0, width, h1);
}

void Scene::addImported(const std::string& path, const glm::vec3& pos, float yawDeg, float targetHeight,
                        bool adjustableGlass, void (Scene::*fallback)(const glm::mat4&)) {
    auto model = std::make_unique<Model>(path, textures_);
    const glm::mat4 placement = rotateY(translate(glm::mat4(1.0f), pos), yawDeg);
    if (model->isLoaded()) {
        const glm::mat4 world = placement * model->fitTransform(targetHeight);
        models_.push_back({std::move(model), world, adjustableGlass});
    } else {
        loadedModels_.push_back(std::move(model));
        (this->*fallback)(placement);
    }
}

void Scene::buildRoom() {
    // Підлога (лінолеум, нормаль вгору +Y) та стеля (сітка Армстронг, нормаль вниз -Y).
    addQuad(rotateX(glm::mat4(1.0f), -90.0f), {0.0f, 0.0f, 0.0f}, {kRoomW, kRoomD}, kLinoleumMat);
    addQuad(rotateX(translate(glm::mat4(1.0f), {0.0f, kRoomH, 0.0f}), 90.0f), {0.0f, 0.0f, 0.0f}, {kRoomW, kRoomD}, kCeilingMat);

    const WallPlane backWall{{-kHalfW, 0.0f, -kHalfD}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
    const WallPlane frontWall{{kHalfW, 0.0f, kHalfD}, {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -1.0f}};
    const WallPlane leftWall{{-kHalfW, 0.0f, kHalfD}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
    const WallPlane rightWall{{kHalfW, 0.0f, -kHalfD}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}};

    // Задня стіна: кахель знизу + кремова фарба зверху + плакат періодичної таблиці.
    addWallBand(backWall, kRoomW, 0.0f, kTileH, nullptr, kTileMat);
    addWallBand(backWall, kRoomW, kTileH, kRoomH, nullptr, kCreamWallMat);
    buildPeriodicTable(backWall);

    // Права стіна: суцільний кахель і кремова верхня частина.
    addWallBand(rightWall, kRoomD, 0.0f, kTileH, nullptr, kTileMat);
    addWallBand(rightWall, kRoomD, kTileH, kRoomH, nullptr, kCreamWallMat);

    // Ліва стіна: проріз під верхнє вікно денного світла.
    const Opening windowHole{1.65f, 2.02f, 3.15f, 2.66f};
    addWallBand(leftWall, kRoomD, 0.0f, kTileH, nullptr, kTileMat);
    addWallBand(leftWall, kRoomD, kTileH, kRoomH, &windowHole, kCreamWallMat);
    buildLeftWindow(leftWall);

    // Передня стіна (позаду початкової камери): проріз під вхідні двері лабораторії.
    const Opening doorHole{0.85f, 0.0f, 1.77f, 2.08f};
    addWallBand(frontWall, kRoomW, 0.0f, kTileH, &doorHole, kTileMat);
    addWallBand(frontWall, kRoomW, kTileH, kRoomH, &doorHole, kCreamWallMat);
    buildFrontDoor(frontWall);
}

void Scene::buildLeftWindow(const WallPlane& wall) {
    const glm::mat4 base = wall.toWorld();
    constexpr float u0 = 1.65f, u1 = 3.15f;
    constexpr float v0 = 2.02f, v1 = 2.66f;
    constexpr float w = u1 - u0;
    constexpr float h = v1 - v0;
    constexpr float uc = (u0 + u1) * 0.5f;
    constexpr float vc = (v0 + v1) * 0.5f;
    constexpr float depth = 0.22f;
    constexpr float frameT = 0.045f;

    // Укоси та підвіконня, заглиблені у товщу стіни.
    addBox(base, {uc, v0 + 0.015f, -depth * 0.4f}, {w + 0.06f, 0.03f, depth + 0.06f}, kWhiteTrimMat);
    addBox(base, {uc, v1 - 0.015f, -depth * 0.5f}, {w + 0.04f, 0.03f, depth}, kWhiteTrimMat);
    addBox(base, {u0 + 0.015f, vc, -depth * 0.5f}, {0.03f, h, depth}, kWhiteTrimMat);
    addBox(base, {u1 - 0.015f, vc, -depth * 0.5f}, {0.03f, h, depth}, kWhiteTrimMat);

    // Рама вікна.
    addBox(base, {uc, v0 + frameT * 0.5f, -depth + 0.04f}, {w, frameT, 0.05f}, kWhiteTrimMat);
    addBox(base, {uc, v1 - frameT * 0.5f, -depth + 0.04f}, {w, frameT, 0.05f}, kWhiteTrimMat);
    addBox(base, {u0 + frameT * 0.5f, vc, -depth + 0.04f}, {frameT, h, 0.05f}, kWhiteTrimMat);
    addBox(base, {u1 - frameT * 0.5f, vc, -depth + 0.04f}, {frameT, h, 0.05f}, kWhiteTrimMat);

    // Напівпрозоре матове скло вікна (елемент прозорості №1).
    addQuad(base, {uc, vc, -depth + 0.04f}, {w - frameT * 1.4f, h - frameT * 1.4f}, kWindowGlassMat);
}

void Scene::buildFrontDoor(const WallPlane& wall) {
    const glm::mat4 base = wall.toWorld();
    constexpr float u0 = 0.85f, u1 = 1.77f;
    constexpr float h = 2.08f;
    constexpr float w = u1 - u0;
    constexpr float uc = (u0 + u1) * 0.5f;

    // Коробка дверей.
    addBox(base, {u0 + 0.025f, h * 0.5f, 0.02f}, {0.05f, h, 0.08f}, kWhiteTrimMat);
    addBox(base, {u1 - 0.025f, h * 0.5f, 0.02f}, {0.05f, h, 0.08f}, kWhiteTrimMat);
    addBox(base, {uc, h - 0.025f, 0.02f}, {w, 0.05f, 0.08f}, kWhiteTrimMat);

    // Полотно дверей зі скляним оглядовим віконцем.
    addBox(base, {uc, 0.54f, 0.01f}, {w - 0.09f, 1.08f, 0.04f}, kCabinetMat);
    addBox(base, {uc, 1.94f, 0.01f}, {w - 0.09f, 0.20f, 0.04f}, kCabinetMat);
    addBox(base, {u0 + 0.14f, 1.46f, 0.01f}, {0.19f, 0.78f, 0.04f}, kCabinetMat);
    addBox(base, {u1 - 0.14f, 1.46f, 0.01f}, {0.19f, 0.78f, 0.04f}, kCabinetMat);
    addQuad(base, {uc, 1.46f, 0.01f}, {w - 0.44f, 0.80f}, kLabGlassMat);

    // Металева ручка.
    addBox(base, {u1 - 0.14f, 1.00f, 0.05f}, {0.11f, 0.025f, 0.05f}, kSteelMat);
}

void Scene::buildCeilingFixtures() {
    const glm::mat4 world(1.0f);
    // Решітка вентиляції між двома світильниками.
    const SurfaceMaterial ventMat{"textures/vent_grille.jpg", "", 20.0f, 1.0f, {1.0f, 1.0f, 1.0f}, 0.56f};
    addQuad(rotateX(translate(world, {0.0f, kRoomH - 0.004f, -1.28f}), 90.0f),
            {0.0f, 0.0f, 0.0f}, {0.56f, 0.56f}, ventMat);

    // Декоративні металеві рамки навколо стельових LED-панелей.
    for (float x : {kLeftLampPos.x, kRightLampPos.x}) {
        addBox(world, {x, kRoomH - 0.008f, -1.28f}, {0.69f, 0.014f, 0.61f}, kSteelMat);
    }
}

void Scene::buildPeriodicTable(const WallPlane& wall) {
    const glm::mat4 base = wall.toWorld();
    const float u = kHalfW - 0.36f;
    const float v = 1.84f;
    const float w = 0.66f;
    const float h = 0.46f;

    addBox(base, {u, v, 0.008f}, {w + 0.04f, h + 0.04f, 0.016f}, kDarkMetalMat);
    const SurfaceMaterial posterMat{"textures/periodic_table.jpg", "", 16.0f, 1.0f, {1.0f, 1.0f, 1.0f}, 1.0f};
    // Щоб текстура розтягнулась рівно 1:1 по плакату, задаємо квад із tile = max та окремим масштабом.
    const glm::mat4 posterModel = glm::scale(translate(base, {u, v, 0.018f}), {w, h, 1.0f});
    add(Geometry::quad(1.0f, 1.0f, 1.0f), posterModel, posterMat);
}

void Scene::buildReagentRack() {
    const glm::mat4 world(1.0f);
    constexpr float rackX = -2.30f;
    constexpr float rackW = 0.48f;
    constexpr float rackD = 1.92f;
    constexpr float rackZ = -0.62f;
    constexpr float rackH = 1.68f;

    // 4 вертикальні хромовані стійки стелажа.
    for (float dx : {-rackW * 0.46f, rackW * 0.46f}) {
        for (float dz : {-rackD * 0.48f, rackD * 0.48f}) {
            addCylinder(world, {rackX + dx, rackH * 0.5f, rackZ + dz}, 0.013f, rackH, kSteelMat);
        }
    }

    // 4 полиці.
    const std::array<float, 4> shelfYs = {0.10f, 0.56f, 1.10f, 1.65f};
    for (float sy : shelfYs) {
        addBox(world, {rackX, sy, rackZ}, {rackW, 0.022f, rackD}, kSteelMat);
    }

    // Картонні коробки на нижній полиці.
    addBox(world, {rackX + 0.02f, 0.25f, rackZ - 0.42f}, {0.38f, 0.27f, 0.62f}, kCardboardMat);
    addBox(world, {rackX + 0.03f, 0.22f, rackZ + 0.34f}, {0.36f, 0.22f, 0.58f}, kCardboardMat);

    // Ряди темно-коричневих бутлів із реактивами та білими етикетками на 2-й і 3-й полицях.
    const SurfaceMaterial labelMat{"textures/bottle_label.jpg", "", 16.0f, 1.0f, {1.0f, 1.0f, 1.0f}, 0.22f};
    for (float sy : {shelfYs[1], shelfYs[2]}) {
        for (int i = 0; i < 6; ++i) {
            const float bz = rackZ - 0.72f + static_cast<float>(i) * 0.28f;
            const float bx = rackX + (i % 2 == 0 ? 0.05f : -0.02f);
            const float bodyH = (i % 3 == 0) ? 0.20f : 0.17f;
            const float r = (i % 3 == 0) ? 0.055f : 0.048f;
            const float baseY = sy + 0.012f;

            addCylinder(world, {bx, baseY + bodyH * 0.5f, bz}, r, bodyH, kAmberBottleMat);
            addFrustum(world, {bx, baseY + bodyH + 0.022f, bz}, r, r * 0.42f, 0.044f, kAmberBottleMat);
            addCylinder(world, {bx, baseY + bodyH + 0.058f, bz}, r * 0.40f, 0.032f, kAmberBottleMat);
            addCylinder(world, {bx, baseY + bodyH + 0.080f, bz}, r * 0.44f, 0.024f, kBlackPlasticMat);
            // Паперова етикетка на передній стороні пляшки.
            addCylinder(world, {bx, baseY + bodyH * 0.48f, bz}, r + 0.002f, bodyH * 0.46f, labelMat);
        }
    }

    // Синя нітрилова рукавичка, акуратно перекинута через передній край верхньої полиці стелажа.
    const float edgeX = rackX + rackW * 0.5f;
    const float topY = shelfYs[3] + 0.012f;
    const float gz = rackZ - 0.22f;
    // Манжета лежить на полиці, плавний перегин на краю, долоня і 5 пальців звисають зовні без перетину з полицею.
    addBox(world, {edgeX - 0.065f, topY + 0.008f, gz}, {0.13f, 0.015f, 0.095f}, kBlueGloveMat);
    addCylinder(rotateX(translate(world, {edgeX + 0.006f, topY - 0.002f, gz}), 90.0f),
                {0.0f, 0.0f, 0.0f}, 0.011f, 0.095f, kBlueGloveMat);
    addBox(world, {edgeX + 0.016f, topY - 0.056f, gz}, {0.016f, 0.105f, 0.092f}, kBlueGloveMat);
    // 4 основні пальці (вказівний, середній, безіменний, мізинець) + великий палець збоку.
    const std::array<std::pair<float, float>, 4> fingers = {{
        {-0.033f, 0.064f}, {-0.011f, 0.074f}, {0.011f, 0.070f}, {0.032f, 0.054f}
    }};
    for (const auto& [dz, len] : fingers) {
        const float fy = topY - 0.108f - len * 0.5f;
        addCylinder(world, {edgeX + 0.016f, fy, gz + dz}, 0.0085f, len, kBlueGloveMat);
        addSphere(world, {edgeX + 0.016f, fy - len * 0.5f, gz + dz}, 0.0085f, kBlueGloveMat);
    }
    const glm::mat4 thumbBase = rotateX(translate(world, {edgeX + 0.016f, topY - 0.088f, gz - 0.052f}), -28.0f);
    addCylinder(thumbBase, {0.0f, -0.026f, 0.0f}, 0.009f, 0.052f, kBlueGloveMat);
    addSphere(thumbBase, {0.0f, -0.052f, 0.0f}, 0.009f, kBlueGloveMat);
}

void Scene::buildFumeHood() {
    const glm::mat4 world(1.0f);
    // Невелика допоміжна сіра тумба біля задньої стіни ліворуч від витяжної шафи.
    addBox(world, {-0.58f, 0.42f, -1.98f}, {0.78f, 0.84f, 0.54f}, kCabinetMat);
    addBox(world, {-0.58f, 0.86f, -1.98f}, {0.82f, 0.04f, 0.58f}, kDarkMetalMat);

    // Витяжна шафа (права частина задньої стіни).
    constexpr float cx = 0.94f;
    constexpr float w = 1.48f;
    constexpr float d = 0.78f;
    constexpr float zBack = -2.28f;
    constexpr float zCenter = zBack + d * 0.5f;
    constexpr float zFront = zBack + d;

    // Нижня тумба з двома шухлядами.
    addBox(world, {cx, 0.44f, zCenter}, {w, 0.88f, d}, kCabinetMat);
    addBox(world, {cx - 0.35f, 0.68f, zFront + 0.012f}, {0.66f, 0.26f, 0.02f}, kWhiteTrimMat);
    addBox(world, {cx + 0.35f, 0.68f, zFront + 0.012f}, {0.66f, 0.26f, 0.02f}, kWhiteTrimMat);
    addBox(world, {cx - 0.35f, 0.68f, zFront + 0.035f}, {0.20f, 0.022f, 0.025f}, kSteelMat);
    addBox(world, {cx + 0.35f, 0.68f, zFront + 0.035f}, {0.20f, 0.022f, 0.025f}, kSteelMat);

    // Робоча поверхня всередині камери та задня/бічні стінки.
    addBox(world, {cx, 0.90f, zCenter}, {w, 0.04f, d}, kDarkMetalMat);
    addBox(world, {cx, 1.54f, zBack + 0.04f}, {w - 0.10f, 1.24f, 0.08f}, kDarkInteriorMat);
    addBox(world, {cx - w * 0.5f + 0.05f, 1.75f, zCenter}, {0.10f, 1.66f, d}, kSteelMat);
    addBox(world, {cx + w * 0.5f - 0.05f, 1.75f, zCenter}, {0.10f, 1.66f, d}, kSteelMat);

    // Верхній витяжний купол (з невеликим заглибленням планки для уникнення z-fighting).
    addBox(world, {cx, 2.34f, zCenter}, {w, 0.48f, d}, kSteelMat);
    addBox(world, {cx, 2.07f, zFront - 0.04f}, {w - 0.20f, 0.06f, 0.06f}, kDarkMetalMat);

    // Акуратний набір скляних колб і реактивів усередині витяжної шафи.
    const float deckY = 0.92f;
    // Конічна колба №1 (ліворуч, зі світло-блакитним розчином).
    const glm::vec3 f1{cx - 0.26f, deckY, zCenter - 0.02f};
    addFrustum(world, f1 + glm::vec3(0.0f, 0.032f, 0.0f), 0.056f, 0.042f, 0.060f, kBlueGloveMat);
    addFrustum(world, f1 + glm::vec3(0.0f, 0.080f, 0.0f), 0.062f, 0.022f, 0.160f, kLabGlassMat);
    addCylinder(world, f1 + glm::vec3(0.0f, 0.185f, 0.0f), 0.022f, 0.050f, kLabGlassMat);

    // Конічна колба №2 (по центру, менша).
    const glm::vec3 f2{cx + 0.02f, deckY, zCenter + 0.04f};
    addFrustum(world, f2 + glm::vec3(0.0f, 0.026f, 0.0f), 0.048f, 0.036f, 0.048f, kBrassMat);
    addFrustum(world, f2 + glm::vec3(0.0f, 0.068f, 0.0f), 0.054f, 0.019f, 0.136f, kLabGlassMat);
    addCylinder(world, f2 + glm::vec3(0.0f, 0.158f, 0.0f), 0.019f, 0.044f, kLabGlassMat);

    // Хімічна склянка та темний бутель праворуч.
    addCylinder(world, {cx + 0.24f, deckY + 0.055f, zCenter + 0.05f}, 0.036f, 0.11f, kLabGlassMat);
    const glm::vec3 bPos{cx + 0.42f, deckY, zCenter - 0.04f};
    addCylinder(world, bPos + glm::vec3(0.0f, 0.085f, 0.0f), 0.048f, 0.17f, kAmberBottleMat);
    addFrustum(world, bPos + glm::vec3(0.0f, 0.190f, 0.0f), 0.048f, 0.020f, 0.040f, kAmberBottleMat);
    addCylinder(world, bPos + glm::vec3(0.0f, 0.225f, 0.0f), 0.021f, 0.030f, kBlackPlasticMat);

    // Прозоре підйомне скло витяжної шафи (елемент прозорості №2) та горизонтальна рама.
    addBox(world, {cx, 1.64f, zFront - 0.02f}, {w - 0.20f, 0.034f, 0.032f}, kSteelMat);
    addQuad(world, {cx, 1.84f, zFront - 0.02f}, {w - 0.20f, 0.40f}, kLabGlassMat);
    addQuad(world, {cx, 1.28f, zFront - 0.02f}, {w - 0.20f, 0.70f}, kLabGlassMat);
}

void Scene::buildSinkCabinetAndBin() {
    const glm::mat4 world(1.0f);

    // Зелений пластиковий сміттєвий бак із кришкою у правому дальньому куті.
    const glm::vec3 binBase{2.22f, 0.0f, -1.68f};
    addFrustum(world, binBase + glm::vec3(0.0f, 0.32f, 0.0f), 0.185f, 0.225f, 0.64f, kGreenBinMat);
    addTorus(world, binBase + glm::vec3(0.0f, 0.65f, 0.0f), 0.225f, 0.020f, kGreenBinMat);
    addFrustum(world, binBase + glm::vec3(0.0f, 0.68f, 0.0f), 0.23f, 0.18f, 0.055f, kGreenBinMat);
    addBox(world, binBase + glm::vec3(0.0f, 0.72f, 0.0f), {0.11f, 0.025f, 0.035f}, kGreenBinMat);

    // Біла лабораторна тумба з чорною стільницею вздовж правої стіни.
    constexpr float cabX = 2.28f;
    constexpr float cabW = 0.60f;
    constexpr float cabD = 2.35f;
    constexpr float cabZ = 0.08f;
    addBox(world, {cabX, 0.43f, cabZ}, {cabW, 0.86f, cabD}, kCabinetMat);
    addBox(world, {cabX - 0.01f, 0.88f, cabZ}, {cabW + 0.04f, 0.045f, cabD + 0.04f}, kBenchTopMat);

    // Фасадні дверцята та ручки.
    for (float dz : {-0.58f, 0.58f}) {
        addBox(world, {cabX - cabW * 0.5f - 0.01f, 0.42f, cabZ + dz}, {0.02f, 0.74f, 1.06f}, kWhiteTrimMat);
        addCylinder(world, {cabX - cabW * 0.5f - 0.035f, 0.58f, cabZ + dz - 0.38f}, 0.010f, 0.16f, kSteelMat);
    }

    // Мийка з нержавіючої сталі та вигнутий кран.
    const glm::vec3 sinkPos{2.26f, 0.905f, -0.52f};
    addBox(world, sinkPos, {0.42f, 0.012f, 0.52f}, kSteelMat);
    addBox(world, sinkPos + glm::vec3(0.0f, 0.007f, 0.0f), {0.34f, 0.006f, 0.44f}, kDarkMetalMat);

    const glm::vec3 faucetBase{2.48f, 0.905f, -0.52f};
    // Основа змішувача, вертикальна стійка, напівкруглий вигин (180°), носик і важіль.
    addCylinder(world, faucetBase + glm::vec3(0.0f, 0.012f, 0.0f), 0.026f, 0.024f, kSteelMat);
    addCylinder(world, faucetBase + glm::vec3(0.0f, 0.125f, 0.0f), 0.013f, 0.25f, kSteelMat);
    add(Geometry::torus(0.070f, 0.012f, 20, 12, glm::pi<float>()),
        rotateX(translate(world, faucetBase + glm::vec3(-0.070f, 0.250f, 0.0f)), -90.0f), kSteelMat);
    addCylinder(world, faucetBase + glm::vec3(-0.140f, 0.222f, 0.0f), 0.012f, 0.056f, kSteelMat);
    addCylinder(world, faucetBase + glm::vec3(-0.140f, 0.190f, 0.0f), 0.014f, 0.012f, kDarkMetalMat);
    addCylinder(rotateX(translate(world, faucetBase + glm::vec3(0.0f, 0.055f, 0.042f)), 90.0f),
                {0.0f, 0.0f, 0.0f}, 0.007f, 0.075f, kSteelMat);

    // Білий лоток для сушіння посуду поруч із мийкою.
    addBox(world, {2.24f, 0.93f, 0.10f}, {0.42f, 0.05f, 0.54f}, kWhiteTrimMat);
}

void Scene::buildMainBench() {
    const glm::mat4 world(1.0f);
    constexpr float w = 3.08f;
    constexpr float d = 1.00f;
    constexpr float z = -0.10f;
    constexpr float topThick = 0.055f;

    // Товста темно-коричнева/чорна глянцева хімічна стільниця.
    addBox(world, {0.0f, kBenchTopY - topThick * 0.5f, z}, {w, topThick, d}, kBenchTopMat);

    // Бічні опори та задня панель столу (простір під столом відкритий для двох табуретів).
    const float legH = kBenchTopY - topThick;
    addBox(world, {-w * 0.44f, legH * 0.5f, z}, {0.10f, legH, d - 0.16f}, kCabinetMat);
    addBox(world, {w * 0.44f, legH * 0.5f, z}, {0.10f, legH, d - 0.16f}, kCabinetMat);
    addBox(world, {0.0f, legH * 0.5f, z - d * 0.40f}, {w * 0.88f, legH, 0.05f}, kCabinetMat);
}

void Scene::buildAnalyticalBalance() {
    const glm::mat4 base = translate(glm::mat4(1.0f), {-1.02f, kBenchTopY, -0.04f});

    // Білий корпус електронних ваг із похилою панеллю дисплея.
    addBox(base, {0.0f, 0.045f, 0.0f}, {0.34f, 0.09f, 0.36f}, kWhiteTrimMat);
    addBox(base, {0.0f, 0.025f, 0.21f}, {0.34f, 0.05f, 0.10f}, kWhiteTrimMat);

    // Текстурована передня панель з РК-дисплеєм «0.0000 g» і кнопками.
    const SurfaceMaterial panelMat{"textures/balance_panel.jpg", "", 32.0f, 1.0f, {1.0f, 1.0f, 1.0f}, 1.0f};
    const glm::mat4 lcdModel = glm::scale(rotateX(translate(base, {0.0f, 0.056f, 0.212f}), -62.0f), {0.30f, 0.10f, 1.0f});
    add(Geometry::quad(1.0f, 1.0f, 1.0f), lcdModel, panelMat);

    // Металева чашка для зважування всередині камери.
    addCylinder(base, {0.0f, 0.102f, -0.02f}, 0.068f, 0.016f, kSteelMat);
    addCylinder(base, {0.0f, 0.114f, -0.02f}, 0.052f, 0.008f, kDarkMetalMat);

    // Каркас вітрозахисної камери аналітичних ваг (4 кутові стійки + верхня кришка).
    constexpr float cw = 0.28f;
    constexpr float cd = 0.28f;
    constexpr float ch = 0.34f;
    constexpr float cy = 0.09f + ch * 0.5f;
    for (float dx : {-cw * 0.5f, cw * 0.5f}) {
        for (float dz : {-cd * 0.5f, cd * 0.5f}) {
            addBox(base, {dx, cy, dz - 0.02f}, {0.016f, ch, 0.016f}, kWhiteTrimMat);
        }
    }
    addBox(base, {0.0f, 0.09f + ch, -0.02f}, {cw + 0.025f, 0.024f, cd + 0.025f}, kWhiteTrimMat);

    // 4 напівпрозорі скляні стінки ковпака ваг (елемент прозорості №3).
    addQuad(base, {0.0f, cy, -0.02f + cd * 0.5f}, {cw - 0.015f, ch - 0.015f}, kLabGlassMat);
    addQuad(rotateY(base, 180.0f), {0.0f, cy, 0.02f + cd * 0.5f}, {cw - 0.015f, ch - 0.015f}, kLabGlassMat);
    addQuad(rotateY(base, -90.0f), {-0.02f, cy, cw * 0.5f}, {cd - 0.015f, ch - 0.015f}, kLabGlassMat);
    addQuad(rotateY(base, 90.0f), {0.02f, cy, cw * 0.5f}, {cd - 0.015f, ch - 0.015f}, kLabGlassMat);
}

void Scene::buildBunsenBurner() {
    const glm::mat4 base = translate(glm::mat4(1.0f), kBurnerBasePos);
    // Синя основа пальника, латунна муфта регулювання повітря та вертикальна хромована трубка.
    addFrustum(base, {0.0f, 0.018f, 0.0f}, 0.068f, 0.036f, 0.036f, kBurnerBlueMat);
    addCylinder(base, {0.0f, 0.048f, 0.0f}, 0.024f, 0.032f, kBrassMat);
    addCylinder(base, {0.0f, 0.160f, 0.0f}, 0.013f, 0.200f, kSteelMat);
    addCylinder(base, {0.0f, 0.262f, 0.0f}, 0.015f, 0.014f, kBrassMat);
    // Газопідвідний штуцер збоку.
    addCylinder(rotateZ(base, 90.0f), {0.045f, -0.045f, 0.0f}, 0.007f, 0.055f, kBrassMat);
}

void Scene::buildImportedEquipment() {
    // 1 та 2: Імпортовані лабораторні табурети перед головним столом (зелений та бірюзовий).
    addImported("models/stool_green/stool.obj", {-0.58f, 0.0f, 0.44f}, 15.0f, 0.58f, false, &Scene::buildStoolFallback);
    addImported("models/stool_cyan/stool.obj", {0.58f, 0.0f, 0.44f}, -20.0f, 0.58f, false, &Scene::buildStoolFallback);

    // 3: Імпортований набір скляного хімічного посуду (колби Ерленмейєра, циліндр, склянка) із прозорим склом.
    addImported("models/flask_set/flask_set.obj", {-0.10f, kBenchTopY, 0.02f}, 0.0f, 0.36f, true, &Scene::buildFlaskFallback);

    // 4: Імпортований дистиляційний апарат із холодильником Лібіха праворуч від пальника.
    addImported("models/distiller/distiller.obj", {1.02f, kBenchTopY, -0.04f}, -12.0f, 0.46f, true, &Scene::buildDistillerFallback);
}

void Scene::buildStoolFallback(const glm::mat4& base) {
    addCylinder(base, {0.0f, 0.54f, 0.0f}, 0.17f, 0.08f, kGreenBinMat);
    addCylinder(base, {0.0f, 0.27f, 0.0f}, 0.025f, 0.52f, kSteelMat);
}

void Scene::buildFlaskFallback(const glm::mat4& base) {
    addFrustum(base, {0.0f, 0.10f, 0.0f}, 0.06f, 0.02f, 0.20f, kLabGlassMat);
}

void Scene::buildDistillerFallback(const glm::mat4& base) {
    addBox(base, {0.0f, 0.015f, 0.0f}, {0.18f, 0.03f, 0.14f}, kDarkMetalMat);
    addCylinder(base, {0.05f, 0.22f, 0.0f}, 0.008f, 0.42f, kSteelMat);
}

void Scene::buildLights() {
    // Спрямоване денне світло з лівого верхнього вікна.
    dirLight_.direction = glm::normalize(glm::vec3(0.75f, -0.55f, -0.18f));
    dirLight_.ambient = glm::vec3(0.10f, 0.11f, 0.12f);
    dirLight_.diffuse = glm::vec3(0.24f, 0.26f, 0.28f);
    dirLight_.specular = glm::vec3(0.22f, 0.24f, 0.26f);
    dirLight_.enabled = true;

    // Стельові LED-панелі (точкові джерела 0 і 1).
    for (int i = 0; i < 2; ++i) {
        pointLights_[i].position = (i == 0) ? kLeftLampPos : kRightLampPos;
        pointLights_[i].ambient = glm::vec3(0.11f, 0.11f, 0.105f);
        pointLights_[i].diffuse = glm::vec3(0.42f, 0.41f, 0.38f);
        pointLights_[i].specular = glm::vec3(0.38f, 0.38f, 0.36f);
        pointLights_[i].constant = 1.0f;
        pointLights_[i].linear = 0.15f;
        pointLights_[i].quadratic = 0.065f;
        pointLights_[i].enabled = true;
    }

    // Полум'я пальника Бунзена на столі (точкове джерело 2, колір змінюється клавішею C).
    pointLights_[2].position = kBurnerFlamePos;
    pointLights_[2].constant = 1.0f;
    pointLights_[2].linear = 0.28f;
    pointLights_[2].quadratic = 0.24f;
    pointLights_[2].enabled = true;
    applyBurnerColor();

    // Ручний ліхтарик на камері (SpotLight).
    spotLight_.ambient = glm::vec3(0.0f);
    spotLight_.diffuse = glm::vec3(0.85f, 0.88f, 0.92f);
    spotLight_.specular = glm::vec3(0.85f, 0.88f, 0.92f);
    spotLight_.cutOff = std::cos(glm::radians(13.0f));
    spotLight_.outerCutOff = std::cos(glm::radians(19.0f));
    spotLight_.enabled = false;
}

void Scene::applyBurnerColor() {
    const glm::vec3 col = kFlamePresets[burnerColorIdx_].color;
    pointLights_[2].ambient = col * 0.07f;
    pointLights_[2].diffuse = col * 0.78f;
    pointLights_[2].specular = col * 0.70f;
}

void Scene::update(float deltaTime) {
    elapsedTime_ += deltaTime;
}

void Scene::uploadObjectUniforms(const glm::mat4& model, float shininess, float opacity, const glm::vec3& tint) const {
    lit_.setMat4("model", model);
    lit_.setMat3("normalMatrix", glm::mat3(glm::transpose(glm::inverse(model))));
    lit_.setFloat("material.shininess", shininess);
    lit_.setFloat("opacity", opacity);
    lit_.setVec3("tint", tint);
}

void Scene::drawLightMarkers(const glm::mat4& view, const glm::mat4& projection) {
    marker_.use();
    marker_.setMat4("view", view);
    marker_.setMat4("projection", projection);

    // Стельові LED-світильники.
    const glm::vec3 panelCol = pointLights_[0].enabled ? glm::vec3(1.0f, 0.99f, 0.94f) : glm::vec3(0.38f, 0.40f, 0.42f);
    marker_.setVec3("markerColor", panelCol);
    marker_.setFloat("markerAlpha", 1.0f);
    for (float x : {kLeftLampPos.x, kRightLampPos.x}) {
        marker_.setMat4("model", translate(glm::mat4(1.0f), {x, kRoomH - 0.015f, -1.28f}));
        panelMesh_.draw();
    }

    // Полум'я пальника Бунзена з плавним мерехтінням на базі DeltaTime.
    if (pointLights_[2].enabled) {
        const float flicker = 1.0f + 0.09f * std::sin(elapsedTime_ * 14.0f) + 0.05f * std::cos(elapsedTime_ * 23.0f);
        const glm::vec3 flameCol = kFlamePresets[burnerColorIdx_].color;
        const glm::mat4 outerFlame = glm::scale(translate(glm::mat4(1.0f), kBurnerFlamePos),
                                                {1.0f, flicker, 1.0f});
        marker_.setVec3("markerColor", flameCol);
        marker_.setFloat("markerAlpha", 0.92f);
        marker_.setMat4("model", outerFlame);
        flameMesh_.draw();

        // Світліше ядро полум'я.
        const glm::mat4 innerFlame = glm::scale(translate(glm::mat4(1.0f), kBurnerFlamePos - glm::vec3(0.0f, 0.014f, 0.0f)),
                                                {0.55f, 0.62f * flicker, 0.55f});
        marker_.setVec3("markerColor", glm::mix(flameCol, glm::vec3(1.0f), 0.72f));
        marker_.setFloat("markerAlpha", 1.0f);
        marker_.setMat4("model", innerFlame);
        flameMesh_.draw();
    }
}

void Scene::render(const Camera& camera, float aspect) {
    const glm::mat4 view = camera.viewMatrix();
    const glm::mat4 projection = camera.projectionMatrix(aspect);

    // Плавна модуляція інтенсивності полум'я пальника в залежності від часу.
    PointLight burnerLight = pointLights_[2];
    if (burnerLight.enabled) {
        const float pulse = 0.94f + 0.06f * std::sin(elapsedTime_ * 11.0f);
        burnerLight.diffuse *= pulse;
        burnerLight.specular *= pulse;
    }

    lit_.use();
    lit_.setMat4("view", view);
    lit_.setMat4("projection", projection);
    lit_.setVec3("viewPos", camera.position());

    uploadLight(lit_, "dirLight", dirLight_);
    uploadLight(lit_, "pointLights[0]", pointLights_[0]);
    uploadLight(lit_, "pointLights[1]", pointLights_[1]);
    uploadLight(lit_, "pointLights[2]", burnerLight);
    spotLight_.position = camera.position();
    spotLight_.direction = camera.front();
    uploadLight(lit_, "spotLight", spotLight_);

    // 1. Непрозорі власні об'єкти сцени.
    for (const SceneObject& obj : opaque_) {
        uploadObjectUniforms(obj.model, obj.shininess, 1.0f, obj.tint);
        obj.mesh.draw();
    }

    // 2. Непрозорі частини імпортованих 3D-моделей.
    for (const ImportedInstance& inst : models_) {
        uploadObjectUniforms(inst.transform, 48.0f, 1.0f, glm::vec3(1.0f));
        inst.model->drawOpaque(lit_);
    }

    // 3. Маркери джерел світла (стельові панелі та полум'я пальника).
    drawLightMarkers(view, projection);

    // 4. Прозорий прохід (Back-to-Front) з вимкненим записом у Z-буфер (glDepthMask).
    lit_.use();
    glDepthMask(GL_FALSE);

    std::vector<size_t> order(transparent_.size());
    std::iota(order.begin(), order.end(), 0);
    auto objDist = [&](size_t idx) {
        return glm::length(glm::vec3(transparent_[idx].model[3]) - camera.position());
    };
    std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return objDist(a) > objDist(b); });

    for (size_t idx : order) {
        const SceneObject& obj = transparent_[idx];
        const float alpha = obj.adjustableOpacity ? glassOpacity_ : obj.opacity;
        uploadObjectUniforms(obj.model, obj.shininess, alpha, obj.tint);
        obj.mesh.draw();
    }

    // Прозорі скляні меші імпортованих моделей (колби, дистилятор).
    std::vector<const ImportedInstance*> transparentModels;
    for (const ImportedInstance& inst : models_) {
        if (inst.model->hasTransparency()) {
            transparentModels.push_back(&inst);
        }
    }
    auto modelDist = [&](const ImportedInstance* inst) {
        return glm::length(glm::vec3(inst->transform[3]) - camera.position());
    };
    std::sort(transparentModels.begin(), transparentModels.end(),
              [&](const ImportedInstance* a, const ImportedInstance* b) { return modelDist(a) > modelDist(b); });

    for (const ImportedInstance* inst : transparentModels) {
        uploadObjectUniforms(inst->transform, 96.0f, glassOpacity_, glm::vec3(1.0f));
        inst->model->drawTransparent(lit_, inst->transform, camera.position(),
                                     inst->adjustableGlass ? glassOpacity_ : -1.0f);
    }

    glDepthMask(GL_TRUE);
}

void Scene::toggleDirLight() {
    dirLight_.enabled = !dirLight_.enabled;
    std::cout << "Спрямоване світло (вікно): " << (dirLight_.enabled ? "УВІМК" : "ВИМК") << '\n';
}

void Scene::toggleCeilingLights() {
    const bool next = !pointLights_[0].enabled;
    pointLights_[0].enabled = next;
    pointLights_[1].enabled = next;
    std::cout << "Стельові LED-панелі: " << (next ? "УВІМК" : "ВИМК") << '\n';
}

void Scene::toggleBurnerLight() {
    pointLights_[2].enabled = !pointLights_[2].enabled;
    std::cout << "Пальник Бунзена (світло 2): " << (pointLights_[2].enabled ? "УВІМК" : "ВИМК") << '\n';
}

void Scene::toggleSpotLight() {
    spotLight_.enabled = !spotLight_.enabled;
    std::cout << "Ліхтарик на камері (SpotLight): " << (spotLight_.enabled ? "УВІМК" : "ВИМК") << '\n';
}

void Scene::cycleBurnerColor() {
    burnerColorIdx_ = (burnerColorIdx_ + 1) % kFlamePresets.size();
    applyBurnerColor();
    std::cout << "Колір полум'я пальника: " << kFlamePresets[burnerColorIdx_].name << '\n';
}

void Scene::adjustGlassOpacity(float delta) {
    glassOpacity_ = std::clamp(std::round((glassOpacity_ + delta) * 10.0f) / 10.0f, kMinOpacity, kMaxOpacity);
    std::cout << std::fixed << std::setprecision(1) << "Прозорість скла (alpha): " << glassOpacity_ << '\n';
}

void Scene::printStats() const {
    size_t verts = 0;
    for (const SceneObject& obj : opaque_) {
        verts += obj.mesh.vertexCount();
    }
    for (const SceneObject& obj : transparent_) {
        verts += obj.mesh.vertexCount();
    }
    std::cout << "Сцена «Хімічна лабораторія»: об'єктів - " << (opaque_.size() + transparent_.size())
              << " (прозорих - " << transparent_.size() << "), вершин власної геометрії - " << verts << '\n';
    for (const ImportedInstance& inst : models_) {
        inst.model->printStats();
    }
    for (const auto& failed : loadedModels_) {
        failed->printStats();
    }
}
