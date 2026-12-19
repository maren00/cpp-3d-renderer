#include "core/image.h"

#include <fstream>

Color toColor(const Vector3& rgb) {
    const auto channel = [](float v) { return static_cast<std::uint8_t>(clamp(v, 0.0f, 1.0f) * 255.0f); };
    return {channel(rgb.x), channel(rgb.y), channel(rgb.z)};
}

Vector3 toVector(const Color& c) { return Vector3{float(c.r), float(c.g), float(c.b)} * (1.0f / 255.0f); }

Color sampleNearest(const Image& texture, Vector2 uv) {
    const auto wrap = [](float t, int size) {
        const int i = static_cast<int>(std::floor(t * size)) % size;
        return i < 0 ? i + size : i;
    };
    return texture.at(wrap(uv.x, texture.width()), wrap(uv.y, texture.height()));
}

bool savePPM(const Image& image, const std::string& path) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << image.width() << ' ' << image.height() << "\n255\n";
    for (int y = image.height() - 1; y >= 0; --y)
        out.write(reinterpret_cast<const char*>(&image.at(0, y)), image.width() * 3);
    return out.good();
}
