#include "core/camera.h"

Matrix44 Camera::viewMatrix() const {
    const Vector3 front = (center - eye).normalized();
    const Vector3 side = front.cross(up).normalized();
    const Vector3 top = side.cross(front);

    Matrix44 basis;
    basis.M[0][0] = side.x; basis.M[0][1] = top.x; basis.M[0][2] = -front.x;
    basis.M[1][0] = side.y; basis.M[1][1] = top.y; basis.M[1][2] = -front.y;
    basis.M[2][0] = side.z; basis.M[2][1] = top.z; basis.M[2][2] = -front.z;

    return Matrix44::translation(eye * -1.0f) * basis;
}

Matrix44 Camera::projectionMatrix() const {
    const float f = 1.0f / std::tan(fov * kPi / 180.0f / 2.0f);

    Matrix44 p;
    p.M[0][0] = f / aspect;
    p.M[1][1] = f;
    p.M[2][2] = (far_plane + near_plane) / (near_plane - far_plane);
    p.M[2][3] = -1;
    p.M[3][2] = 2 * far_plane * near_plane / (near_plane - far_plane);
    p.M[3][3] = 0;
    return p;
}

void Camera::orbit(float angle_rad, const Vector3& axis) {
    eye = center + Matrix44::rotation(angle_rad, axis).transformDirection(eye - center);
}
