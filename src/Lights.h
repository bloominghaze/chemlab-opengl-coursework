#pragma once
#include "Shader.h"

#include <glm/glm.hpp>

#include <string>

// Спрямоване джерело світла (денне освітлення з вікна).
struct DirLight {
    glm::vec3 direction;
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
    bool enabled = true;
};

// Точкове джерело світла з квадратичним затуханням (стельові панелі, пальник Бунзена).
struct PointLight {
    glm::vec3 position;
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
    float constant = 1.0f;
    float linear = 0.14f;
    float quadratic = 0.07f;
    bool enabled = true;
};

// Прожектор із м'яким конусом (ліхтарик на камері).
struct SpotLight {
    glm::vec3 position;
    glm::vec3 direction;
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
    float constant = 1.0f;
    float linear = 0.09f;
    float quadratic = 0.032f;
    float cutOff;
    float outerCutOff;
    bool enabled = false;
};

void uploadLight(const Shader& shader, const std::string& name, const DirLight& light);
void uploadLight(const Shader& shader, const std::string& name, const PointLight& light);
void uploadLight(const Shader& shader, const std::string& name, const SpotLight& light);
