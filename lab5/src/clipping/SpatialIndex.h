#pragma once
#include "ClipEngine.h"
#include <array>
#include <memory>
namespace clip {
Rect bounds(Segment s);
bool overlaps(Rect a, Rect b);
class Quadtree {
 struct Node { Rect box; std::vector<size_t> ids; std::array<std::unique_ptr<Node>,4> children; };
 std::unique_ptr<Node> root_; std::vector<Rect> boxes_; int depth_=9;
 void insert(Node&,size_t,int);
 void visit(const Node&,Rect,std::vector<size_t>&) const;
public:
 void build(const std::vector<Segment>&,int depth=9);
 void query(Rect,std::vector<size_t>&) const;
 Rect extent() const {return root_?root_->box:Rect{};}
};
std::vector<Segment> generateSegments(size_t count,double span=1000,unsigned seed=42);
}
