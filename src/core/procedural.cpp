#include "core/procedural.h"

#include <algorithm>

namespace {

Vector3 surfaceNormal(const Surface& s, float u, float v) {
    const float h = 1e-3f;
    return (s(u + h, v) - s(u - h, v)).cross(s(u, v + h) - s(u, v - h)).normalized();
}

Vector3 knotCenter(float t, float scale) {
    const float r = 2 + std::cos(3 * t);
    return Vector3{r * std::cos(2 * t), r * std::sin(2 * t), -std::sin(3 * t)} * scale;
}

float smoothStep(float lo, float hi, float x) {
    const float t = clamp((x - lo) / (hi - lo), 0, 1);
    return t * t * (3 - 2 * t);
}

struct BrickSample {
    float height;  // 0 in the mortar, 1 on the brick
    int id;
};

BrickSample sampleBricks(float u, float v, int columns, int rows) {
    v -= std::floor(v);
    const int row = std::min(static_cast<int>(v * rows), rows - 1);
    float x = u * columns + (row % 2 ? 0.5f : 0.0f);
    x -= std::floor(x / columns) * columns;
    const int column = std::min(static_cast<int>(x), columns - 1);

    const float fx = x - column, fy = v * rows - row;
    const float edge_x = std::min(fx, 1 - fx), edge_y = std::min(fy, 1 - fy);
    return {smoothStep(0.03f, 0.10f, edge_x) * smoothStep(0.05f, 0.16f, edge_y), row * columns + column};
}

}  // namespace

Surface torus(float major_radius, float minor_radius) {
    return [=](float u, float v) {
        const float a = 2 * kPi * u, b = 2 * kPi * v;
        const float r = major_radius + minor_radius * std::cos(b);
        return Vector3{r * std::cos(a), r * std::sin(a), minor_radius * std::sin(b)};
    };
}

Surface torusKnot(float scale, float tube_radius) {
    return [=](float u, float v) {
        const float t = 2 * kPi * u, b = 2 * kPi * v, h = 1e-2f;
        const Vector3 center = knotCenter(t, scale);
        const Vector3 tangent = (knotCenter(t + h, scale) - knotCenter(t - h, scale)).normalized();
        // Frame built from the position vector, which is never parallel to the tangent here.
        const Vector3 side = tangent.cross(center).normalized();
        const Vector3 out = side.cross(tangent);
        return center + out * (tube_radius * std::cos(b)) + side * (-tube_radius * std::sin(b));
    };
}

Mesh tessellate(const Surface& surface, int u_steps, int v_steps) {
    Mesh mesh;
    const auto add = [&](int i, int j) {
        const float u = float(i) / u_steps, v = float(j) / v_steps;
        mesh.positions.push_back(surface(u, v));
        mesh.normals.push_back(surfaceNormal(surface, u, v));
        mesh.uvs.push_back({u, v});
    };
    for (int i = 0; i < u_steps; ++i)
        for (int j = 0; j < v_steps; ++j) {
            add(i, j); add(i + 1, j); add(i + 1, j + 1);
            add(i, j); add(i + 1, j + 1); add(i, j + 1);
        }
    return mesh;
}

BrickTexture makeBricks(const Surface& surface, int columns, int rows, int width, int height, float depth) {
    BrickTexture t{Image(width, height), Image(width, height), Image(width, height)};
    const Surface displaced = [&](float u, float v) {
        return surface(u, v) + surfaceNormal(surface, u, v) * (depth * sampleBricks(u, v, columns, rows).height);
    };
    const Vector3 mortar{0.55f, 0.53f, 0.50f};
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const float u = (x + 0.5f) / width, v = (y + 0.5f) / height;
            const BrickSample brick = sampleBricks(u, v, columns, rows);
            const float tone = 0.75f + 0.25f * ((brick.id * 7919) % 17) / 16.0f;
            const Vector3 clay = Vector3{0.72f, 0.30f, 0.20f} * tone;
            t.color.at(x, y) = toColor(mortar + (clay - mortar) * brick.height);
            t.gloss.at(x, y) = toColor(Vector3{1, 1, 1} * brick.height);

            const float du = 0.5f / width, dv = 0.5f / height;
            const Vector3 n = (displaced(u + du, v) - displaced(u - du, v))
                                  .cross(displaced(u, v + dv) - displaced(u, v - dv))
                                  .normalized();
            t.normal.at(x, y) = toColor((n + Vector3{1, 1, 1}) * 0.5f);
        }
    return t;
}
