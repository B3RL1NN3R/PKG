#pragma once

#include "math/Transform.h"
#include <cstddef>
#include <vector>

namespace lab {
struct Edge {
    std::size_t a, b;
    bool connector = false;
};

struct LetterMesh {
    std::vector<Vec3> vertices;
    std::vector<Edge> edges;
};

LetterMesh makeLetter();
std::vector<Vec3> transformed(const LetterMesh &mesh, const Mat4 &m);
}
