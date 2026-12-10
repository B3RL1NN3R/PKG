#include "LetterMesh.h"
#include <array>

namespace lab {
namespace {
template<std::size_t N>
void addContour(LetterMesh &mesh, const std::array<Vec3, N> &contour) {
    const auto offset = mesh.vertices.size();
    for (double z : {-0.55, 0.55}) {
        for (const auto &v : contour) {
            mesh.vertices.push_back({v.x, v.y, z});
        }
    }
    for (std::size_t i = 0; i < N; ++i) {
        const auto j = (i + 1) % N;
        mesh.edges.push_back({offset + i, offset + j, false});
        mesh.edges.push_back({offset + N + i, offset + N + j, false});
        mesh.edges.push_back({offset + i, offset + N + i, true});
    }
}
}

LetterMesh makeLetter() {
    const std::array<Vec3, 12> outer{{
        {-2, -3, 0}, {-0.85, -3, 0}, {-0.85, 0.3, 0}, {1.1, 0.3, 0},
        {1.75, 0.5, 0}, {2.15, 1.0, 0}, {2.3, 1.65, 0}, {2.15, 2.3, 0},
        {1.75, 2.8, 0}, {1.1, 3, 0}, {-2, 3, 0}, {-2, 0.3, 0}
    }};
    const std::array<Vec3, 8> inner{{
        {-0.85, 1.25, 0}, {0.95, 1.25, 0}, {1.2, 1.4, 0}, {1.3, 1.65, 0},
        {1.2, 1.9, 0}, {0.95, 2.05, 0}, {-0.85, 2.05, 0}, {-0.85, 1.65, 0}
    }};
    LetterMesh mesh;
    addContour(mesh, outer);
    addContour(mesh, inner);
    return mesh;
}

std::vector<Vec3> transformed(const LetterMesh &mesh, const Mat4 &m) {
    std::vector<Vec3> result;
    result.reserve(mesh.vertices.size());
    for (const auto &p : mesh.vertices) {
        result.push_back(transformPoint(m, p));
    }
    return result;
}
}
