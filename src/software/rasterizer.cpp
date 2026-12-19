#include "software/rasterizer.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <utility>
#include <vector>

namespace {

// Horizontal extent covered by a triangle on one row of the image.
struct Span {
    int min_x = 1 << 30;
    int max_x = -(1 << 30);
};

// Walks an edge with the DDA algorithm and widens the span of every row it crosses.
// `spans[i]` belongs to row `first_row + i`.
void addEdge(std::vector<Span>& spans, int first_row, Pixel a, Pixel b) {
    const int steps = std::max(std::abs(b.x - a.x), std::abs(b.y - a.y));
    const float step_x = steps ? float(b.x - a.x) / steps : 0;
    const float step_y = steps ? float(b.y - a.y) / steps : 0;

    float x = a.x + 0.5f, y = a.y + 0.5f;
    for (int i = 0; i <= steps; ++i) {
        const int row = int(std::floor(y)) - first_row;
        if (row >= 0 && row < int(spans.size())) {
            const int column = int(std::floor(x));
            spans[row].min_x = std::min(spans[row].min_x, column);
            spans[row].max_x = std::max(spans[row].max_x, column);
        }
        x += step_x;
        y += step_y;
    }
}

// Calls `visit(x, y)` for the pixels between the edges, clipped to the target.
template <typename F>
void forEachCoveredPixel(int width, int height, Pixel p0, Pixel p1, Pixel p2, F visit) {
    const int first = std::max(0, std::min({p0.y, p1.y, p2.y}));
    const int last = std::min(height - 1, std::max({p0.y, p1.y, p2.y}));
    if (first > last) return;

    std::vector<Span> spans(last - first + 1);
    addEdge(spans, first, p0, p1);
    addEdge(spans, first, p0, p2);
    addEdge(spans, first, p1, p2);

    for (int y = first; y <= last; ++y) {
        const Span& span = spans[y - first];
        const int begin = std::max(0, span.min_x), end = std::min(width - 1, span.max_x);
        for (int x = begin; x <= end; ++x) visit(x, y);
    }
}

// Draws the points, or the horizontal spans, of the eight octants.
void drawCircleOctants(Image& target, int cx, int cy, int x, int y, Color c, bool fill) {
    for (const auto& p : {Pixel{x, y}, Pixel{y, x}}) {
        for (const int row : {cy + p.y, cy - p.y}) {
            if (fill) {
                for (int i = cx - p.x; i <= cx + p.x; ++i) target.set(i, row, c);
            } else {
                target.set(cx + p.x, row, c);
                target.set(cx - p.x, row, c);
            }
        }
    }
}

}  // namespace

void drawLineDDA(Image& target, int x0, int y0, int x1, int y1, Color c) {
    const int steps = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
    const float step_x = steps ? float(x1 - x0) / steps : 0;
    const float step_y = steps ? float(y1 - y0) / steps : 0;

    float x = x0 + 0.5f, y = y0 + 0.5f;
    for (int i = 0; i <= steps; ++i) {
        target.set(int(std::floor(x)), int(std::floor(y)), c);
        x += step_x;
        y += step_y;
    }
}

void drawLineBresenham(Image& target, int x0, int y0, int x1, int y1, Color c) {
    if (x0 > x1) {  // always walk to the right, so only four octants are left
        std::swap(x0, x1);
        std::swap(y0, y1);
    }
    const int dx = x1 - x0, dy = std::abs(y1 - y0);
    const int sign = y1 < y0 ? -1 : 1;
    const bool steep = dy > dx;

    const int longer = std::max(dx, dy), shorter = std::min(dx, dy);
    const int inc_straight = 2 * shorter;
    const int inc_diagonal = 2 * (shorter - longer);
    int d = 2 * shorter - longer;

    int x = x0, y = y0;
    target.set(x, y, c);
    for (int i = 0; i < longer; ++i) {
        if (d <= 0) {
            if (steep) y += sign;
            else ++x;
            d += inc_straight;
        } else {
            ++x;
            y += sign;
            d += inc_diagonal;
        }
        target.set(x, y, c);
    }
}

void drawCircle(Image& target, int cx, int cy, int radius, Color c, bool fill) {
    int x = 0, y = radius;
    int v = 1 - radius;
    drawCircleOctants(target, cx, cy, x, y, c, fill);
    while (y > x) {
        if (v < 0) {
            v += 2 * x + 3;
        } else {
            v += 2 * (x - y) + 5;
            --y;
        }
        ++x;
        drawCircleOctants(target, cx, cy, x, y, c, fill);
    }
}

void drawTriangle(Image& target, Pixel p0, Pixel p1, Pixel p2, Color c, bool fill) {
    if (fill) {
        forEachCoveredPixel(target.width(), target.height(), p0, p1, p2,
                            [&](int x, int y) { target.at(x, y) = c; });
    } else {
        drawLineBresenham(target, p0.x, p0.y, p1.x, p1.y, c);
        drawLineBresenham(target, p0.x, p0.y, p2.x, p2.y, c);
        drawLineBresenham(target, p1.x, p1.y, p2.x, p2.y, c);
    }
}

void forEachPixelInTriangle(int width, int height, Pixel p0, Pixel p1, Pixel p2,
                            const std::function<void(int, int, Barycentric)>& shade) {
    const Vector3 e0{float(p1.x - p0.x), float(p1.y - p0.y), 0};
    const Vector3 e1{float(p2.x - p0.x), float(p2.y - p0.y), 0};
    const float d00 = e0.dot(e0), d01 = e0.dot(e1), d11 = e1.dot(e1);
    const float denominator = d00 * d11 - d01 * d01;
    if (denominator == 0) return;  // the vertices are collinear

    forEachCoveredPixel(width, height, p0, p1, p2, [&](int x, int y) {
        const Vector3 p{float(x - p0.x), float(y - p0.y), 0};
        const float d20 = p.dot(e0), d21 = p.dot(e1);
        float v = (d11 * d20 - d01 * d21) / denominator;
        float w = (d00 * d21 - d01 * d20) / denominator;
        float u = 1 - v - w;

        // Edge pixels can fall slightly outside the triangle: clamp and renormalise.
        u = clamp(u, 0, 1);
        v = clamp(v, 0, 1);
        w = clamp(w, 0, 1);
        const float sum = u + v + w;
        shade(x, y, {u / sum, v / sum, w / sum});
    });
}

void drawTriangleInterpolated(Image& target, Pixel p0, Pixel p1, Pixel p2, Color c0, Color c1, Color c2) {
    const Vector3 a = toVector(c0), b = toVector(c1), c = toVector(c2);
    forEachPixelInTriangle(target.width(), target.height(), p0, p1, p2, [&](int x, int y, Barycentric k) {
        target.at(x, y) = toColor(a * k.u + b * k.v + c * k.w);
    });
}
