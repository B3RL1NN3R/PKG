#pragma once
#include "clipping/ClipEngine.h"
#include <istream>
#include <string>
namespace clip {
struct Scene { std::vector<Segment> segments; std::vector<Polygon> polygons; std::vector<Region> regions; std::optional<Rect> suggestedRect; std::optional<Polygon> suggestedPolygon; };
Scene readScene(std::istream& in);
Polygon readVertices(std::istream& in);
}
