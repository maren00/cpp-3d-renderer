// Scan conversion of 2D primitives into an RGB framebuffer, in integer pixel coordinates.
#pragma once

#include <functional>

#include "core/image.h"

struct Pixel {
    int x = 0, y = 0;
};

// Barycentric weights of a pixel with respect to the three vertices of a triangle.
struct Barycentric {
    float u, v, w;
};

void drawLineDDA(Image& target, int x0, int y0, int x1, int y1, Color c);
void drawLineBresenham(Image& target, int x0, int y0, int x1, int y1, Color c);
void drawCircle(Image& target, int cx, int cy, int radius, Color c, bool fill);

void drawTriangle(Image& target, Pixel p0, Pixel p1, Pixel p2, Color c, bool fill);
void drawTriangleInterpolated(Image& target, Pixel p0, Pixel p1, Pixel p2, Color c0, Color c1, Color c2);

// Calls `shade(x, y, weights)` for every pixel of the triangle inside a width x height target.
void forEachPixelInTriangle(int width, int height, Pixel p0, Pixel p1, Pixel p2,
                            const std::function<void(int, int, Barycentric)>& shade);
