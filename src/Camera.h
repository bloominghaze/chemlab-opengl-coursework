#pragma once
#include <glm/glm.hpp>

// Інтерактивна FPS-камера: переміщення через DeltaTime, огляд за кутами Ейлера, оптичний zoom.
class Camera {
public:
    enum class Direction { Forward, Backward, Left, Right, Up, Down };

    explicit Camera(const glm::vec3& position, float yaw = -90.0f, float pitch = 0.0f);

    glm::mat4 viewMatrix() const;
    glm::mat4 projectionMatrix(float aspect) const;

    void move(Direction dir, float deltaTime);
    void rotate(float xOffset, float yOffset);
    void zoomBy(float scrollDelta);
    void resetZoom();

    const glm::vec3& position() const { return position_; }
    const glm::vec3& front() const { return front_; }
    float fov() const { return fov_; }

private:
    void rebuildBasis();

    glm::vec3 position_;
    glm::vec3 front_{0.0f, 0.0f, -1.0f};
    glm::vec3 right_{1.0f, 0.0f, 0.0f};
    glm::vec3 up_{0.0f, 1.0f, 0.0f};
    float yaw_;
    float pitch_;
    float fov_;
};
