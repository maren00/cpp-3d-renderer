// Renders every stage of the software renderer to PPM files. Needs no window and no GPU.
// Usage: software_gallery [existing_output_directory]
#include <cstdio>
#include <string>

#include "core/procedural.h"
#include "software/pipeline.h"
#include "software/rasterizer.h"

static const Color kBackground{40, 45, 60};

static Image drawLines() {
    Image image(400, 400, kBackground);
    const Color colors[] = {{255, 255, 255}, {255, 90, 90}, {255, 220, 80}, {150, 150, 150},
                            {200, 120, 255}, {110, 230, 120}, {110, 160, 255}, {90, 230, 230}};
    for (int i = 0; i < 32; ++i) {  // four lines in each octant
        const float angle = 2 * kPi * (i + 0.5f) / 32;
        drawLineBresenham(image, 200, 200, int(200 + 180 * std::cos(angle)), int(200 + 180 * std::sin(angle)),
                          colors[i / 4]);
    }
    return image;
}

static Image drawCircles() {
    Image image(400, 400, kBackground);
    drawCircle(image, 200, 200, 60, {110, 160, 255}, true);
    for (int r = 80; r <= 180; r += 20) drawCircle(image, 200, 200, r, {110, 160, 255}, false);
    return image;
}

static Image drawTriangles() {
    Image image(400, 400, kBackground);
    drawTriangle(image, {20, 220}, {180, 220}, {100, 380}, {255, 255, 255}, false);
    drawTriangle(image, {220, 220}, {380, 220}, {300, 380}, {200, 120, 255}, true);
    drawTriangleInterpolated(image, {20, 20}, {380, 20}, {200, 190}, {255, 0, 0}, {0, 255, 0}, {0, 0, 255});
    return image;
}

int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? std::string(argv[1]) + "/" : "";
    bool ok = savePPM(drawLines(), dir + "raster_lines.ppm") && savePPM(drawCircles(), dir + "raster_circles.ppm") &&
              savePPM(drawTriangles(), dir + "raster_triangles.ppm");

    const Surface surface = torusKnot(2.6f, 1.5f);
    const Mesh coarse = tessellate(surface, 96, 12);
    const Mesh fine = tessellate(surface, 256, 32);
    const BrickTexture bricks = makeBricks(surface, 64, 10, 2048, 256, 0.12f);

    SoftwareScene scene;
    scene.camera.eye = {0, 6, 24};
    scene.texture = &bricks.color;

    const struct {
        const char* name;
        ShadingMode mode;
        const Mesh* mesh;
    } stages[] = {
        {"pipeline_wireframe", ShadingMode::Wireframe, &coarse},
        {"pipeline_no_depth", ShadingMode::VertexColors, &coarse},
        {"pipeline_depth", ShadingMode::VertexColorsDepth, &coarse},
        {"pipeline_textured", ShadingMode::Textured, &fine},
        {"pipeline_phong", ShadingMode::Phong, &fine},
    };
    Image framebuffer(600, 600);
    DepthBuffer depth(600, 600);
    for (const auto& stage : stages) {
        scene.mesh = stage.mesh;
        renderSoftware(scene, stage.mode, framebuffer, depth);
        std::printf("%s: %d triangles\n", stage.name, int(stage.mesh->positions.size() / 3));
        ok = savePPM(framebuffer, dir + stage.name + ".ppm") && ok;
    }
    if (!ok) std::fprintf(stderr, "could not write to '%s'\n", dir.c_str());
    return ok ? 0 : 1;
}
