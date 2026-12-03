#include "SpatialIndex.h"
#include <algorithm>
#include <random>
namespace clip {
Rect bounds(Segment s){return {std::min(s.a.x,s.b.x),std::min(s.a.y,s.b.y),std::max(s.a.x,s.b.x),std::max(s.a.y,s.b.y)};}
bool overlaps(Rect a,Rect b){return a.xmin<=b.xmax+eps&&a.xmax>=b.xmin-eps&&a.ymin<=b.ymax+eps&&a.ymax>=b.ymin-eps;}
void Quadtree::build(const std::vector<Segment>& v,int depth){root_.reset();boxes_.clear();depth_=std::clamp(depth,0,14);if(v.empty())return;boxes_.reserve(v.size());auto r=bounds(v.front());for(auto s:v){auto b=bounds(s);boxes_.push_back(b);r={std::min(r.xmin,b.xmin),std::min(r.ymin,b.ymin),std::max(r.xmax,b.xmax),std::max(r.ymax,b.ymax)};}r.xmin-=eps;r.ymin-=eps;r.xmax+=eps;r.ymax+=eps;root_=std::make_unique<Node>();root_->box=r;for(size_t i=0;i<v.size();++i)insert(*root_,i,0);}
void Quadtree::insert(Node& n,size_t i,int level){auto b=boxes_[i];auto r=n.box;double x=(r.xmin+r.xmax)/2,y=(r.ymin+r.ymax)/2;int ix=b.xmax<=x?0:b.xmin>=x?1:-1,iy=b.ymax<=y?0:b.ymin>=y?1:-1;if(level>=depth_||ix<0||iy<0||r.xmax-r.xmin<=eps||r.ymax-r.ymin<=eps){n.ids.push_back(i);return;}int k=ix+2*iy;if(!n.children[k]){n.children[k]=std::make_unique<Node>();n.children[k]->box={ix?x:r.xmin,iy?y:r.ymin,ix?r.xmax:x,iy?r.ymax:y};}insert(*n.children[k],i,level+1);}
void Quadtree::visit(const Node& n,Rect r,std::vector<size_t>& out)const{if(!overlaps(n.box,r))return;for(auto i:n.ids)if(overlaps(boxes_[i],r))out.push_back(i);for(auto& c:n.children)if(c)visit(*c,r,out);}
void Quadtree::query(Rect r,std::vector<size_t>& out)const{out.clear();if(root_)visit(*root_,r,out);}
std::vector<Segment> generateSegments(size_t n,double span,unsigned seed){std::mt19937 rng(seed);std::uniform_real_distribution<double> p(-span,span),d(-5,5);std::vector<Segment> v;v.reserve(n);for(size_t i=0;i<n;++i){Point a{p(rng),p(rng)};v.push_back({a,{a.x+d(rng),a.y+d(rng)}});}return v;}
}
