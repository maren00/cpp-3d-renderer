// Checks of the software renderer. No test framework: the exit code says whether a check failed.
#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "core/procedural.h"
#include "software/pipeline.h"
#include "software/rasterizer.h"

static int failures = 0;
#define CHECK(condition)                                               \
    do {                                                               \
        if (!(condition)) {                                            \
            std::printf("line %d failed: %s\n", __LINE__, #condition); \
            ++failures;                                                \
        }                                                              \
    } while (0)

static const Color kWhite{255, 255, 255};

static int countLit(const Image& image) {
    int n = 0;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x) n += image.at(x, y).r > 0;
    return n;
}

static void linesReachBothEnds() {
    const int ends[][2] = {{60, 40}, {40, 60}, {24, 60}, {4, 40}, {4, 24}, {24, 4}, {40, 4}, {60, 24},
                           {60, 32}, {32, 60}, {4, 32}, {32, 4}, {32, 32}};
    for (const auto& e : ends) {
        const int length = std::max(std::abs(e[0] - 32), std::abs(e[1] - 32));
        Image a(64, 64), b(64, 64);
        drawLineBresenham(a, 32, 32, e[0], e[1], kWhite);
        drawLineDDA(b, 32, 32, e[0], e[1], kWhite);
        for (const Image* image : {&a, &b}) {
            CHECK(image->at(32, 32).r == 255);
            CHECK(image->at(e[0], e[1]).r == 255);
            CHECK(countLit(*image) == length + 1);  // one pixel per step of the longer axis
        }
    }
}

static void circleHasTheRightRadius() {
    Image outline(101, 101), disc(101, 101);
    drawCircle(outline, 50, 50, 40, kWhite, false);
    drawCircle(disc, 50, 50, 40, kWhite, true);
    for (int y = 0; y < 101; ++y)
        for (int x = 0; x < 101; ++x) {
            const float r = std::hypot(float(x - 50), float(y - 50));
            if (outline.at(x, y).r) CHECK(std::fabs(r - 40) < 1);
            if (r < 39) CHECK(disc.at(x, y).r == 255);
            if (r > 41) CHECK(disc.at(x, y).r == 0);
        }
}

static void barycentricWeightsRecoverThePixel() {
    const Pixel a{5, 5}, b{90, 20}, c{30, 80};
    int pixels = 0;
    forEachPixelInTriangle(100, 100, a, b, c, [&](int x, int y, Barycentric k) {
        ++pixels;
        CHECK(std::fabs(k.u + k.v + k.w - 1) < 1e-5f);
        CHECK(std::fabs(a.x * k.u + b.x * k.v + c.x * k.w - x) < 1.5f);
        CHECK(std::fabs(a.y * k.u + b.y * k.v + c.y * k.w - y) < 1.5f);
    });
    const float area = 0.5f * ((b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y));
    CHECK(std::fabs(pixels - area) < 0.05f * area);
}

static void drawingOutsideTheImageIsSafe() {
    Image image(32, 32);
    drawLineBresenham(image, -50, -10, 80, 60, kWhite);
    drawCircle(image, 0, 0, 100, kWhite, true);
    CHECK(countLit(image) == 32 * 32);
    image.fill({});
    drawTriangle(image, {-100, -100}, {200, 10}, {10, 200}, kWhite, true);
    CHECK(countLit(image) == 32 * 32);
}

static void cameraProjectsItsCenterToTheOrigin() {
    Camera camera;
    camera.eye = {3, 7, 11};
    camera.center = {1, 2, 3};
    const Vector4 clip = camera.viewProjectionMatrix().transform({1, 2, 3, 1});
    CHECK(std::fabs(clip.x / clip.w) < 1e-5f);
    CHECK(std::fabs(clip.y / clip.w) < 1e-5f);

    const Vector4 n = camera.projectionMatrix().transform({0, 0, -camera.near_plane, 1});
    const Vector4 f = camera.projectionMatrix().transform({0, 0, -camera.far_plane, 1});
    CHECK(std::fabs(n.z / n.w + 1) < 1e-3f);
    CHECK(std::fabs(f.z / f.w - 1) < 1e-3f);
}

// With a depth buffer the picture must not depend on the order of the triangles.
static void depthBufferMakesOrderIrrelevant() {
    const Mesh mesh = tessellate(torusKnot(2.6f, 1.5f), 96, 12);
    Mesh reversed;
    for (std::size_t i = mesh.positions.size(); i >= 3; i -= 3)
        for (std::size_t j = i - 3; j < i; ++j) {
            reversed.positions.push_back(mesh.positions[j]);
            reversed.normals.push_back(mesh.normals[j]);
            reversed.uvs.push_back(mesh.uvs[j]);
        }

    SoftwareScene scene;
    const int size = 200;
    const auto differingPixels = [&](ShadingMode mode, int tolerance) {
        Image a(size, size), b(size, size);
        DepthBuffer depth(size, size);
        scene.mesh = &mesh;
        renderSoftware(scene, mode, a, depth);
        scene.mesh = &reversed;
        renderSoftware(scene, mode, b, depth);
        int n = 0;
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) {
                const Color p = a.at(x, y), q = b.at(x, y);
                n += std::max({std::abs(p.r - q.r), std::abs(p.g - q.g), std::abs(p.b - q.b)}) > tolerance;
            }
        return n;
    };
    const int without = differingPixels(ShadingMode::VertexColors, 0);
    const int with = differingPixels(ShadingMode::VertexColorsDepth, 0);
    // Shading is continuous across an edge, so here ties between neighbours do not show.
    const int smooth = differingPixels(ShadingMode::Phong, 8);
    std::printf("pixels that depend on the triangle order: %d without z-buffer, %d with, %d with Phong shading\n",
                without, with, smooth);
    CHECK(with * 10 < without);
    CHECK(smooth < 100);
}

// Positive volume means that the triangles, and so the normals, face outwards.
static void proceduralMeshesFaceOutwards() {
    for (const Surface& surface : {torus(5, 2), torusKnot(2.6f, 1.5f)}) {
        const Mesh mesh = tessellate(surface, 96, 16);
        float volume = 0;
        for (std::size_t i = 0; i < mesh.positions.size(); i += 3) {
            const Vector3 &a = mesh.positions[i], &b = mesh.positions[i + 1], &c = mesh.positions[i + 2];
            volume += a.dot(b.cross(c)) / 6;
            CHECK((b - a).cross(c - a).dot(mesh.normals[i]) > 0);
        }
        CHECK(volume > 0);
    }
}

int main() {
    linesReachBothEnds();
    circleHasTheRightRadius();
    barycentricWeightsRecoverThePixel();
    drawingOutsideTheImageIsSafe();
    cameraProjectsItsCenterToTheOrigin();
    depthBufferMakesOrderIrrelevant();
    proceduralMeshesFaceOutwards();
    if (failures) std::printf("%d checks failed\n", failures);
    else std::printf("all checks passed\n");
    return failures != 0;
}
