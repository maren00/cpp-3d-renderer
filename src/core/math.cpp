#include "core/math.h"

Matrix44 Matrix44::translation(const Vector3& t) {
    Matrix44 r;
    r.M[3][0] = t.x;
    r.M[3][1] = t.y;
    r.M[3][2] = t.z;
    return r;
}

Matrix44 Matrix44::rotation(float angle_rad, const Vector3& axis) {
    const Vector3 a = axis.normalized();
    const float c = std::cos(angle_rad), s = std::sin(angle_rad), t = 1 - c;
    Matrix44 r;
    r.M[0][0] = t * a.x * a.x + c;
    r.M[0][1] = t * a.x * a.y + s * a.z;
    r.M[0][2] = t * a.x * a.z - s * a.y;
    r.M[1][0] = t * a.x * a.y - s * a.z;
    r.M[1][1] = t * a.y * a.y + c;
    r.M[1][2] = t * a.y * a.z + s * a.x;
    r.M[2][0] = t * a.x * a.z + s * a.y;
    r.M[2][1] = t * a.y * a.z - s * a.x;
    r.M[2][2] = t * a.z * a.z + c;
    return r;
}

Matrix44 Matrix44::operator*(const Matrix44& other) const {
    Matrix44 r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            r.M[i][j] = 0;
            for (int k = 0; k < 4; ++k) r.M[i][j] += M[i][k] * other.M[k][j];
        }
    return r;
}

Vector4 Matrix44::transform(const Vector4& v) const {
    const auto column = [&](int j) {
        return v.x * M[0][j] + v.y * M[1][j] + v.z * M[2][j] + v.w * M[3][j];
    };
    return {column(0), column(1), column(2), column(3)};
}

Vector3 Matrix44::transformPoint(const Vector3& p) const {
    const Vector4 r = transform({p.x, p.y, p.z, 1});
    return {r.x, r.y, r.z};
}

Vector3 Matrix44::transformDirection(const Vector3& d) const {
    const Vector4 r = transform({d.x, d.y, d.z, 0});
    return {r.x, r.y, r.z};
}
