// Pixel buffers: an RGB colour image and a float image used as depth buffer.
// Row 0 is the bottom of the picture, as in OpenGL.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "core/math.h"

struct Color {
    std::uint8_t r = 0, g = 0, b = 0;
};
// Converts a [0, 1] colour, saturating values outside the range.
Color toColor(const Vector3& rgb);
Vector3 toVector(const Color& c);

template <typename T>
class Buffer2D {
public:
    Buffer2D() = default;
    Buffer2D(int width, int height, const T& value = T())
        : width_(width), height_(height), data_(static_cast<std::size_t>(width) * height, value) {}

    int width() const { return width_; }
    int height() const { return height_; }
    bool contains(int x, int y) const { return x >= 0 && y >= 0 && x < width_ && y < height_; }

    const T& at(int x, int y) const { return data_[static_cast<std::size_t>(y) * width_ + x]; }
    T& at(int x, int y) { return data_[static_cast<std::size_t>(y) * width_ + x]; }

    // Writes outside the buffer are ignored.
    void set(int x, int y, const T& value) {
        if (contains(x, y)) at(x, y) = value;
    }
    void fill(const T& value) { data_.assign(data_.size(), value); }
    const T* data() const { return data_.data(); }

private:
    int width_ = 0;
    int height_ = 0;
    std::vector<T> data_;
};

using Image = Buffer2D<Color>;
using DepthBuffer = Buffer2D<float>;

// Nearest-texel lookup with repeat wrapping; uv in [0, 1].
Color sampleNearest(const Image& texture, Vector2 uv);

// Binary PPM (P6).
bool savePPM(const Image& image, const std::string& path);
