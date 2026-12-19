// Look-at camera with a perspective projection.
#pragma once

#include "core/math.h"

class Camera {
public:
    Vector3 eye{0, 10, 20};
    Vector3 center{0, 0, 0};
    Vector3 up{0, 1, 0};
    float fov = 45;  // vertical, in degrees
    float aspect = 1;
    float near_plane = 0.1f;
    float far_plane = 1000;

    Matrix44 viewMatrix() const;
    Matrix44 projectionMatrix() const;
    Matrix44 viewProjectionMatrix() const { return viewMatrix() * projectionMatrix(); }

    // Rotates the eye around the centre of interest.
    void orbit(float angle_rad, const Vector3& axis);
};
