#include "Lights.h"

namespace {

void uploadBase(const Shader& shader, const std::string& name, const glm::vec3& ambient,
                const glm::vec3& diffuse, const glm::vec3& specular, bool enabled) {
    shader.setVec3(name + ".ambient", ambient);
    shader.setVec3(name + ".diffuse", diffuse);
    shader.setVec3(name + ".specular", specular);
    shader.setBool(name + ".enabled", enabled);
}

void uploadAttenuation(const Shader& shader, const std::string& name, float c, float l, float q) {
    shader.setFloat(name + ".constant", c);
    shader.setFloat(name + ".linear", l);
    shader.setFloat(name + ".quadratic", q);
}

}

void uploadLight(const Shader& shader, const std::string& name, const DirLight& light) {
    shader.setVec3(name + ".direction", light.direction);
    uploadBase(shader, name, light.ambient, light.diffuse, light.specular, light.enabled);
}

void uploadLight(const Shader& shader, const std::string& name, const PointLight& light) {
    shader.setVec3(name + ".position", light.position);
    uploadAttenuation(shader, name, light.constant, light.linear, light.quadratic);
    uploadBase(shader, name, light.ambient, light.diffuse, light.specular, light.enabled);
}

void uploadLight(const Shader& shader, const std::string& name, const SpotLight& light) {
    shader.setVec3(name + ".position", light.position);
    shader.setVec3(name + ".direction", light.direction);
    shader.setFloat(name + ".cutOff", light.cutOff);
    shader.setFloat(name + ".outerCutOff", light.outerCutOff);
    uploadAttenuation(shader, name, light.constant, light.linear, light.quadratic);
    uploadBase(shader, name, light.ambient, light.diffuse, light.specular, light.enabled);
}
