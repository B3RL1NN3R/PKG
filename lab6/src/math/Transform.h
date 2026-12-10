#pragma once

#include <array>

namespace lab {
struct Vec3 {
    double x = 0, y = 0, z = 0;
};

Vec3 operator+(Vec3 a, Vec3 b);
Vec3 operator-(Vec3 a, Vec3 b);
Vec3 operator*(Vec3 a, double s);
double dot(Vec3 a, Vec3 b);
Vec3 cross(Vec3 a, Vec3 b);
double length(Vec3 v);

struct Mat4 {
    std::array<std::array<double, 4>, 4> m{};
    static Mat4 identity();
};

Mat4 operator*(const Mat4 &a, const Mat4 &b);
Vec3 transformPoint(const Mat4 &m, Vec3 p);
Mat4 translation(Vec3 t);
Mat4 scaling(Vec3 s);
Mat4 rotation(Vec3 axis, double degrees);

struct Parameters {
    Vec3 scale{1, 1, 1};
    Vec3 shift{};
    Vec3 axis{0, 1, 0};
    Vec3 pivot{};
    double angle = 0;
};

bool valid(const Parameters &p);
Mat4 modelMatrix(const Parameters &p);

enum class Plane { XY, XZ, YZ };
std::array<double, 2> project(Vec3 p, Plane plane);

struct AxisAngle {
    Vec3 axis{0, 1, 0};
    double degrees = 0;
};
AxisAngle toAxisAngle(const Mat4 &r);
}
