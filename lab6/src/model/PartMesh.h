#pragma once
#include "LetterMesh.h"
#include <array>
#include <cstdint>

namespace lab {
struct Vec4 { double x=0, y=0, z=0, w=1; };
struct Triangle { std::size_t a,b,c; };
struct PartParameters {
    int teeth=0, holeSides=0;
    double outer=100, inner=0, hole=0, dx=0, dy=0, height=0, twist=0, taper=0;
};
struct PartMesh {
    std::vector<Vec4> vertices;
    std::vector<Triangle> triangles;
    std::vector<Edge> edges;
    PartParameters parameters;
};
struct Diagnostics {
    std::size_t vertices=0, edges=0, faces=0;
    long long euler=0;
    bool closed=false;
    Vec3 center{};
    double area=0;
};
PartMesh makePart(std::uint32_t seed, int refinement=0);
std::vector<Vec3> transformed(const PartMesh &mesh, const Mat4 &m);
Diagnostics diagnose(const PartMesh &mesh, const std::vector<Vec3> &points);
Vec4 multiply(const Mat4 &m, Vec4 v);
Mat4 lookAt(Vec3 eye, Vec3 target, Vec3 up);
Mat4 perspective(double fov, double aspect, double nearPlane, double farPlane);
struct ModelParameters {
    Vec3 scale{1,1,1}, shift{}, euler{}, p1{}, p2{0,1,0};
    double angle=0;
};
bool valid(const ModelParameters &p);
Mat4 modelMatrix(const ModelParameters &p);
double determinant3(const Mat4 &m);
}
