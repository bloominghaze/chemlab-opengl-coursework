#pragma once
#include "Mesh.h"

#include <glm/glm.hpp>

// Фабрика власних геометричних примітивів із коректними нормалями та UV-координатами.
namespace Geometry {

Mesh quad(float width, float height, float tile = 1.0f);
Mesh box(const glm::vec3& size, float tile = 1.0f);
Mesh cylinder(float radius, float height, int segments = 24, float tile = 1.0f);
Mesh frustum(float bottomRadius, float topRadius, float height, int segments = 24, float tile = 1.0f);
Mesh sphere(float radius, int segments = 24, int rings = 16);
Mesh torus(float majorRadius, float minorRadius, int majorSegments = 28, int minorSegments = 12,
           float arcRadians = 6.2831853f);

}
