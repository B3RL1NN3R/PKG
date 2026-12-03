#pragma once
#include <vector>
#include <optional>
#include <cstddef>
namespace clip {
constexpr double eps=1e-7;
struct Point { double x=0,y=0; };
struct Segment { Point a,b; };
struct Rect { double xmin=-10,ymin=-8,xmax=10,ymax=8; };
using Polygon=std::vector<Point>;
struct Stats { std::size_t mul=0,div=0,rejected=0; };
Point operator+(Point a,Point b); Point operator-(Point a,Point b); Point operator*(Point a,double t);
bool near(Point a,Point b); bool valid(Rect r); bool convex(const Polygon& p); bool inside(const Polygon& p,Point q);
std::optional<Segment> liangBarsky(Segment s,Rect r,Stats* stats=nullptr);
Polygon sutherlandHodgman(const Polygon& subject,const Polygon& window);
}
namespace clip {
using Region=std::vector<Polygon>; // even-odd rings (outer contours, holes, self intersections)
std::optional<Segment> cohenSutherland(Segment,Rect,Stats* stats=nullptr);
Region weilerAtherton(const Region& subject,const Region& window);
double signedArea(const Polygon&);
bool regionContains(const Region&,Point);
}
