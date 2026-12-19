// Small vector and matrix types shared by the software and the OpenGL renderer.
#pragma once

#include <cmath>

constexpr float kPi = 3.14159265358979f;

inline float clamp(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

struct Vector2 {
    float x = 0, y = 0;
};
inline Vector2 operator+(Vector2 a, Vector2 b) { return {a.x + b.x, a.y + b.y}; }
inline Vector2 operator*(Vector2 a, float s) { return {a.x * s, a.y * s}; }

struct Vector3 {
    float x = 0, y = 0, z = 0;

    float dot(const Vector3& v) const { return x * v.x + y * v.y + z * v.z; }
    Vector3 cross(const Vector3& v) const {
        return {y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x};
    }
    float length() const { return std::sqrt(dot(*this)); }
    Vector3 normalized() const {
        const float len = length();
        return len > 0 ? Vector3{x / len, y / len, z / len} : *this;
    }
};
inline Vector3 operator+(const Vector3& a, const Vector3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vector3 operator-(const Vector3& a, const Vector3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vector3 operator*(const Vector3& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
// Component-wise product, used to filter light by a material colour.
inline Vector3 operator*(const Vector3& a, const Vector3& b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }

struct Vector4 {
    float x = 0, y = 0, z = 0, w = 0;
};

// Points are row vectors (p' = p * M), so transforms compose from left to right and the
// translation sits in M[3]. In memory this is the column-major layout OpenGL expects.
struct Matrix44 {
    float M[4][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};

    static Matrix44 translation(const Vector3& t);
    static Matrix44 rotation(float angle_rad, const Vector3& axis);

    Matrix44 operator*(const Matrix44& other) const;
    Vector4 transform(const Vector4& v) const;
    Vector3 transformPoint(const Vector3& p) const;
    Vector3 transformDirection(const Vector3& d) const;
};
