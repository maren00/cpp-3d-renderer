#include "software/pipeline.h"

#include <limits>

#include "software/rasterizer.h"

namespace {

struct Vertex {
    Vector3 world;
    Vector3 normal;
    Vector2 uv;
    Pixel pixel;
    float depth = 0;
    bool in_front = false;
};

}  // namespace

Vector3 phong(const Vector3& position, const Vector3& normal, const Vector3& eye, const Material& material,
              const Light& light, const Vector3& ambient_light) {
    const Vector3 n = normal.normalized();
    const Vector3 l = (light.position - position).normalized();
    const Vector3 r = (n * (2 * l.dot(n)) - l).normalized();
    const Vector3 v = (eye - position).normalized();

    const float ln = clamp(l.dot(n), 0, 1);
    const float rv = clamp(r.dot(v), 0, 1);

    return material.ambient * ambient_light + material.diffuse * light.diffuse * ln +
           material.specular * light.specular * std::pow(rv, material.shininess);
}

void renderSoftware(const SoftwareScene& scene, ShadingMode mode, Image& framebuffer, DepthBuffer& depth) {
    framebuffer.fill(scene.background);
    depth.fill(std::numeric_limits<float>::max());

    const int width = framebuffer.width(), height = framebuffer.height();
    const Matrix44 view_projection = scene.camera.viewProjectionMatrix();
    const Mesh& mesh = *scene.mesh;

    const auto processVertex = [&](std::size_t i) {
        Vertex out;
        out.world = scene.model.transformPoint(mesh.positions[i]);
        out.normal = scene.model.transformDirection(mesh.normals[i]);
        out.uv = mesh.uvs[i];
        const Vector4 clip = view_projection.transform({out.world.x, out.world.y, out.world.z, 1});
        out.in_front = clip.w > scene.camera.near_plane;
        if (out.in_front) {
            // Perspective divide, then from [-1, 1] to pixels.
            out.pixel.x = int((clip.x / clip.w + 1) * (width - 1) / 2);
            out.pixel.y = int((clip.y / clip.w + 1) * (height - 1) / 2);
            out.depth = clip.z / clip.w;
        }
        return out;
    };

    for (std::size_t i = 0; i + 2 < mesh.positions.size(); i += 3) {
        const Vertex a = processVertex(i), b = processVertex(i + 1), c = processVertex(i + 2);
        if (!a.in_front || !b.in_front || !c.in_front) continue;  // triangles are not clipped

        if (mode == ShadingMode::Wireframe) {
            drawTriangle(framebuffer, a.pixel, b.pixel, c.pixel, {255, 255, 255}, false);
            continue;
        }
        if (mode == ShadingMode::VertexColors) {
            drawTriangleInterpolated(framebuffer, a.pixel, b.pixel, c.pixel, {255, 0, 0}, {0, 255, 0}, {0, 0, 255});
            continue;
        }

        forEachPixelInTriangle(width, height, a.pixel, b.pixel, c.pixel, [&](int x, int y, Barycentric k) {
            const float z = a.depth * k.u + b.depth * k.v + c.depth * k.w;
            if (z > depth.at(x, y)) return;
            depth.at(x, y) = z;

            switch (mode) {
                case ShadingMode::Textured:
                    framebuffer.at(x, y) = sampleNearest(*scene.texture, a.uv * k.u + b.uv * k.v + c.uv * k.w);
                    break;
                case ShadingMode::Phong: {
                    const Vector3 position = a.world * k.u + b.world * k.v + c.world * k.w;
                    const Vector3 normal = a.normal * k.u + b.normal * k.v + c.normal * k.w;
                    framebuffer.at(x, y) = toColor(phong(position, normal, scene.camera.eye, scene.material,
                                                         scene.light, scene.ambient_light));
                    break;
                }
                default:
                    framebuffer.at(x, y) = toColor({k.u, k.v, k.w});
            }
        });
    }
}
