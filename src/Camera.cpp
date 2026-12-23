#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace {
constexpr float kSpeed = 2.1f;
constexpr float kMouseSensitivity = 0.1f;
constexpr float kDefaultFov = 58.0f;
constexpr float kMinFov = 14.0f;
constexpr float kMaxFov = 75.0f;
constexpr float kZoomStep = 2.5f;
constexpr float kPitchLimit = 89.0f;
const glm::vec3 kWorldUp{0.0f, 1.0f, 0.0f};
}

Camera::Camera(const glm::vec3& position, float yaw, float pitch)
    : position_(position), yaw_(yaw), pitch_(pitch), fov_(kDefaultFov) {
    rebuildBasis();
}

glm::mat4 Camera::viewMatrix() const {
    return glm::lookAt(position_, position_ + front_, up_);
}

glm::mat4 Camera::projectionMatrix(float aspect) const {
    return glm::perspective(glm::radians(fov_), aspect, 0.05f, 80.0f);
}

void Camera::move(Direction dir, float deltaTime) {
    const float dist = kSpeed * deltaTime;
    switch (dir) {
    case Direction::Forward:  position_ += front_ * dist; break;
    case Direction::Backward: position_ -= front_ * dist; break;
    case Direction::Left:     position_ -= right_ * dist; break;
    case Direction::Right:    position_ += right_ * dist; break;
    case Direction::Up:       position_ += kWorldUp * dist; break;
    case Direction::Down:     position_ -= kWorldUp * dist; break;
    }
}

void Camera::rotate(float xOffset, float yOffset) {
    yaw_ += xOffset * kMouseSensitivity;
    pitch_ = std::clamp(pitch_ + yOffset * kMouseSensitivity, -kPitchLimit, kPitchLimit);
    rebuildBasis();
}

void Camera::zoomBy(float scrollDelta) {
    fov_ = std::clamp(fov_ - scrollDelta * kZoomStep, kMinFov, kMaxFov);
}

void Camera::resetZoom() {
    fov_ = kDefaultFov;
}

void Camera::rebuildBasis() {
    const float y = glm::radians(yaw_);
    const float p = glm::radians(pitch_);
    front_ = glm::normalize(glm::vec3(std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p)));
    right_ = glm::normalize(glm::cross(front_, kWorldUp));
    up_ = glm::normalize(glm::cross(right_, front_));
}
