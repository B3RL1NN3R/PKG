#include "Transform.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace lab {
namespace {
constexpr double pi = 3.14159265358979323846;
constexpr double epsilon = 1e-9;

bool bounded(Vec3 v, double limit) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z) &&
           std::abs(v.x) <= limit && std::abs(v.y) <= limit && std::abs(v.z) <= limit;
}
}

Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 operator*(Vec3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
double length(Vec3 v) { return std::sqrt(dot(v, v)); }

Mat4 Mat4::identity() {
    Mat4 a;
    for (int i = 0; i < 4; ++i) {
        a.m[i][i] = 1;
    }
    return a;
}

Mat4 operator*(const Mat4 &a, const Mat4 &b) {
    Mat4 result;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            for (int k = 0; k < 4; ++k) {
                result.m[i][j] += a.m[i][k] * b.m[k][j];
            }
        }
    }
    return result;
}

Vec3 transformPoint(const Mat4 &m, Vec3 p) {
    const auto &a = m.m;
    return {a[0][0]*p.x + a[0][1]*p.y + a[0][2]*p.z + a[0][3],
            a[1][0]*p.x + a[1][1]*p.y + a[1][2]*p.z + a[1][3],
            a[2][0]*p.x + a[2][1]*p.y + a[2][2]*p.z + a[2][3]};
}

Mat4 translation(Vec3 t) {
    auto m = Mat4::identity();
    m.m[0][3] = t.x;
    m.m[1][3] = t.y;
    m.m[2][3] = t.z;
    return m;
}

Mat4 scaling(Vec3 s) {
    auto m = Mat4::identity();
    m.m[0][0] = s.x;
    m.m[1][1] = s.y;
    m.m[2][2] = s.z;
    return m;
}

Mat4 rotation(Vec3 axis, double degrees) {
    const double n = length(axis);
    if (!std::isfinite(n) || n < epsilon || !std::isfinite(degrees)) {
        throw std::invalid_argument("Invalid rotation axis or angle");
    }
    const auto u = axis * (1.0 / n);
    const double x = u.x, y = u.y, z = u.z;
    const double theta = degrees * pi / 180.0;
    const double c = std::cos(theta), s = std::sin(theta), k = 1 - c;
    auto m = Mat4::identity();
    m.m[0] = {c + x*x*k, x*y*k - z*s, x*z*k + y*s, 0};
    m.m[1] = {y*x*k + z*s, c + y*y*k, y*z*k - x*s, 0};
    m.m[2] = {z*x*k - y*s, z*y*k + x*s, c + z*z*k, 0};
    return m;
}

bool valid(const Parameters &p) {
    return bounded(p.scale, 20) && std::abs(p.scale.x) >= 0.1 &&
           std::abs(p.scale.y) >= 0.1 && std::abs(p.scale.z) >= 0.1 &&
           bounded(p.shift, 100) && bounded(p.pivot, 100) && bounded(p.axis, 100) &&
           length(p.axis) >= epsilon && std::isfinite(p.angle) && std::abs(p.angle) <= 360;
}

Mat4 modelMatrix(const Parameters &p) {
    if (!valid(p)) {
        throw std::invalid_argument("Invalid transformation parameters");
    }
    return translation(p.shift) * translation(p.pivot) * rotation(p.axis, p.angle) *
           translation(p.pivot * -1) * scaling(p.scale);
}

std::array<double, 2> project(Vec3 p, Plane plane) {
    switch (plane) {
    case Plane::XY: return {p.x, p.y};
    case Plane::XZ: return {p.x, p.z};
    case Plane::YZ: return {p.y, p.z};
    }
    return {0, 0};
}

AxisAngle toAxisAngle(const Mat4 &r) {
    const auto &a = r.m;
    double w, x, y, z;
    const double trace = a[0][0] + a[1][1] + a[2][2];
    if (trace > 0) {
        const double s = 2 * std::sqrt(trace + 1);
        w = s / 4; x = (a[2][1] - a[1][2]) / s;
        y = (a[0][2] - a[2][0]) / s; z = (a[1][0] - a[0][1]) / s;
    } else if (a[0][0] >= a[1][1] && a[0][0] >= a[2][2]) {
        const double s = 2 * std::sqrt(1 + a[0][0] - a[1][1] - a[2][2]);
        w = (a[2][1] - a[1][2]) / s; x = s / 4;
        y = (a[0][1] + a[1][0]) / s; z = (a[0][2] + a[2][0]) / s;
    } else if (a[1][1] >= a[2][2]) {
        const double s = 2 * std::sqrt(1 + a[1][1] - a[0][0] - a[2][2]);
        w = (a[0][2] - a[2][0]) / s; x = (a[0][1] + a[1][0]) / s;
        y = s / 4; z = (a[1][2] + a[2][1]) / s;
    } else {
        const double s = 2 * std::sqrt(1 + a[2][2] - a[0][0] - a[1][1]);
        w = (a[1][0] - a[0][1]) / s; x = (a[0][2] + a[2][0]) / s;
        y = (a[1][2] + a[2][1]) / s; z = s / 4;
    }
    if (w < 0) {
        w = -w; x = -x; y = -y; z = -z;
    }
    const double n = length({x, y, z});
    if (n < epsilon) {
        return {};
    }
    return {{x/n, y/n, z/n}, 2 * std::atan2(n, w) * 180 / pi};
}
}
