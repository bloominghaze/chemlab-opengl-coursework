#include "Geometry.h"

#include <glm/gtc/constants.hpp>

#include <cmath>
#include <utility>

namespace {

// Допоміжний конструктор сітки з автоматичним узгодженням орієнтації трикутників.
class MeshBuilder {
public:
    unsigned int addVertex(const glm::vec3& pos, const glm::vec3& norm, const glm::vec2& uv) {
        vertices.push_back({pos, norm, uv});
        return static_cast<unsigned int>(vertices.size() - 1);
    }

    void addTriangle(unsigned int a, unsigned int b, unsigned int c) {
        const glm::vec3 faceN = glm::cross(vertices[b].Position - vertices[a].Position,
                                           vertices[c].Position - vertices[a].Position);
        const glm::vec3 avgN = vertices[a].Normal + vertices[b].Normal + vertices[c].Normal;
        if (glm::dot(faceN, avgN) < 0.0f) {
            std::swap(b, c);
        }
        indices.insert(indices.end(), {a, b, c});
    }

    void addQuad(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, float tile) {
        const glm::vec3 n = glm::normalize(glm::cross(p1 - p0, p3 - p0));
        const float u = glm::length(p1 - p0) / tile;
        const float v = glm::length(p3 - p0) / tile;
        const unsigned int i0 = addVertex(p0, n, {0.0f, 0.0f});
        const unsigned int i1 = addVertex(p1, n, {u, 0.0f});
        const unsigned int i2 = addVertex(p2, n, {u, v});
        const unsigned int i3 = addVertex(p3, n, {0.0f, v});
        addTriangle(i0, i1, i2);
        addTriangle(i0, i2, i3);
    }

    Mesh build() { return Mesh(std::move(vertices), std::move(indices)); }

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
};

}

namespace Geometry {

Mesh quad(float width, float height, float tile) {
    const float hx = width * 0.5f;
    const float hy = height * 0.5f;
    MeshBuilder b;
    b.addQuad({-hx, -hy, 0.0f}, {hx, -hy, 0.0f}, {hx, hy, 0.0f}, {-hx, hy, 0.0f}, tile);
    return b.build();
}

Mesh box(const glm::vec3& size, float tile) {
    const glm::vec3 h = size * 0.5f;
    MeshBuilder b;
    b.addQuad({-h.x, -h.y, h.z}, {h.x, -h.y, h.z}, {h.x, h.y, h.z}, {-h.x, h.y, h.z}, tile);
    b.addQuad({h.x, -h.y, -h.z}, {-h.x, -h.y, -h.z}, {-h.x, h.y, -h.z}, {h.x, h.y, -h.z}, tile);
    b.addQuad({h.x, -h.y, h.z}, {h.x, -h.y, -h.z}, {h.x, h.y, -h.z}, {h.x, h.y, h.z}, tile);
    b.addQuad({-h.x, -h.y, -h.z}, {-h.x, -h.y, h.z}, {-h.x, h.y, h.z}, {-h.x, h.y, -h.z}, tile);
    b.addQuad({-h.x, h.y, h.z}, {h.x, h.y, h.z}, {h.x, h.y, -h.z}, {-h.x, h.y, -h.z}, tile);
    b.addQuad({-h.x, -h.y, -h.z}, {h.x, -h.y, -h.z}, {h.x, -h.y, h.z}, {-h.x, -h.y, h.z}, tile);
    return b.build();
}

Mesh frustum(float bottomRadius, float topRadius, float height, int segments, float tile) {
    const float halfH = height * 0.5f;
    const float avgRadius = (bottomRadius + topRadius) * 0.5f;
    const float circumference = glm::two_pi<float>() * std::max(avgRadius, 0.01f);
    const float dr = bottomRadius - topRadius;
    const float slant = std::hypot(dr, height);
    const float ny = slant > 0.0f ? dr / slant : 0.0f;
    const float nr = slant > 0.0f ? height / slant : 1.0f;

    MeshBuilder b;
    for (int i = 0; i <= segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        const float ang = t * glm::two_pi<float>();
        const float cx = std::cos(ang);
        const float cz = std::sin(ang);
        const glm::vec3 n(cx * nr, ny, cz * nr);
        const float u = t * circumference / tile;
        b.addVertex({cx * bottomRadius, -halfH, cz * bottomRadius}, n, {u, 0.0f});
        b.addVertex({cx * topRadius, halfH, cz * topRadius}, n, {u, height / tile});
    }
    for (int i = 0; i < segments; ++i) {
        const unsigned int base = static_cast<unsigned int>(i * 2);
        b.addTriangle(base, base + 2, base + 1);
        b.addTriangle(base + 1, base + 2, base + 3);
    }

    auto addCap = [&](float y, float rad, float sign) {
        if (rad <= 1e-5f) {
            return;
        }
        const glm::vec3 n(0.0f, sign, 0.0f);
        const unsigned int center = b.addVertex({0.0f, y, 0.0f}, n, {0.5f, 0.5f});
        std::vector<unsigned int> ring;
        ring.reserve(static_cast<size_t>(segments + 1));
        for (int i = 0; i <= segments; ++i) {
            const float ang = static_cast<float>(i) / static_cast<float>(segments) * glm::two_pi<float>();
            const float cx = std::cos(ang);
            const float cz = std::sin(ang);
            ring.push_back(b.addVertex({cx * rad, y, cz * rad}, n, {0.5f + 0.5f * cx, 0.5f + 0.5f * cz}));
        }
        for (int i = 0; i < segments; ++i) {
            b.addTriangle(center, ring[i], ring[i + 1]);
        }
    };
    addCap(-halfH, bottomRadius, -1.0f);
    addCap(halfH, topRadius, 1.0f);
    return b.build();
}

Mesh cylinder(float radius, float height, int segments, float tile) {
    return frustum(radius, radius, height, segments, tile);
}

Mesh sphere(float radius, int segments, int rings) {
    MeshBuilder b;
    for (int r = 0; r <= rings; ++r) {
        const float v = static_cast<float>(r) / static_cast<float>(rings);
        const float phi = v * glm::pi<float>();
        for (int s = 0; s <= segments; ++s) {
            const float u = static_cast<float>(s) / static_cast<float>(segments);
            const float theta = u * glm::two_pi<float>();
            const glm::vec3 n(std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta));
            b.addVertex(n * radius, n, {u, 1.0f - v});
        }
    }
    const unsigned int stride = static_cast<unsigned int>(segments + 1);
    for (int r = 0; r < rings; ++r) {
        for (int s = 0; s < segments; ++s) {
            const unsigned int a = static_cast<unsigned int>(r) * stride + static_cast<unsigned int>(s);
            b.addTriangle(a, a + stride, a + 1);
            b.addTriangle(a + 1, a + stride, a + stride + 1);
        }
    }
    return b.build();
}

Mesh torus(float majorRadius, float minorRadius, int majorSegments, int minorSegments, float arcRadians) {
    MeshBuilder b;
    for (int i = 0; i <= majorSegments; ++i) {
        const float u = static_cast<float>(i) / static_cast<float>(majorSegments);
        const float a = u * arcRadians;
        const float ca = std::cos(a);
        const float sa = std::sin(a);
        for (int j = 0; j <= minorSegments; ++j) {
            const float v = static_cast<float>(j) / static_cast<float>(minorSegments);
            const float t = v * glm::two_pi<float>();
            const float ct = std::cos(t);
            const float st = std::sin(t);
            const float rr = majorRadius + minorRadius * ct;
            const glm::vec3 pos(rr * ca, minorRadius * st, rr * sa);
            const glm::vec3 norm(ct * ca, st, ct * sa);
            b.addVertex(pos, glm::normalize(norm), {u, v});
        }
    }
    const unsigned int stride = static_cast<unsigned int>(minorSegments + 1);
    for (int i = 0; i < majorSegments; ++i) {
        for (int j = 0; j < minorSegments; ++j) {
            const unsigned int a = static_cast<unsigned int>(i) * stride + static_cast<unsigned int>(j);
            b.addTriangle(a, a + stride, a + 1);
            b.addTriangle(a + 1, a + stride, a + stride + 1);
        }
    }
    return b.build();
}

}
