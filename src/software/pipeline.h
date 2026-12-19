// 3D pipeline on the CPU: vertex projection, rasterisation, depth test and shading.
#pragma once

#include "core/camera.h"
#include "core/image.h"
#include "core/scene.h"

enum class ShadingMode {
    Wireframe,
    VertexColors,       // red, green and blue vertices, no depth test
    VertexColorsDepth,  // the same with the z-buffer
    Textured,
    Phong,
};

struct SoftwareScene {
    const Mesh* mesh = nullptr;
    Matrix44 model;
    Camera camera;
    const Image* texture = nullptr;  // needed by ShadingMode::Textured
    Material material;
    Light light;
    Vector3 ambient_light{0.1f, 0.2f, 0.3f};
    Color background{40, 45, 60};
};

Vector3 phong(const Vector3& position, const Vector3& normal, const Vector3& eye, const Material& material,
              const Light& light, const Vector3& ambient_light);

void renderSoftware(const SoftwareScene& scene, ShadingMode mode, Image& framebuffer, DepthBuffer& depth);
