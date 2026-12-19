// Light, material and mesh data used by both renderers.
#pragma once

#include <vector>

#include "core/math.h"

struct Light {
    Vector3 position{50, 50, 0};
    Vector3 diffuse{0.6f, 0.6f, 0.6f};
    Vector3 specular{0.6f, 0.6f, 0.6f};
};

struct Material {
    Vector3 ambient{1, 1, 1};
    Vector3 diffuse{1, 1, 1};
    Vector3 specular{1, 1, 1};
    float shininess = 30;
};

// Non-indexed triangle list: every three consecutive vertices form a triangle.
struct Mesh {
    std::vector<Vector3> positions;
    std::vector<Vector3> normals;
    std::vector<Vector2> uvs;
};
