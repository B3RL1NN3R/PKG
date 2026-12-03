#include "ClipEngine.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
namespace clip {
static double cross2(Point a,Point b){return a.x*b.y-a.y*b.x;}
static double dot(Point a,Point b){return a.x*b.x+a.y*b.y;}
static double len(Point a){return std::hypot(a.x,a.y);}
static unsigned bits(Point p,Rect r){return (p.x<r.xmin-eps?1u:0u)|(p.x>r.xmax+eps?2u:0u)|(p.y<r.ymin-eps?4u:0u)|(p.y>r.ymax+eps?8u:0u);}
std::optional<Segment> cohenSutherland(Segment s,Rect r,Stats* st){if(!valid(r))return {};unsigned a=bits(s.a,r),b=bits(s.b,r);if(a&b){if(st)++st->rejected;return {};}for(int k=0;k<8;++k){if(!(a|b))return s;if(a&b)return {};unsigned c=a?a:b;Point d=s.b-s.a,p=s.a; if(c&12){if(std::abs(d.y)<=eps)return {};p.y=c&8?r.ymax:r.ymin;p.x+=d.x*((p.y-s.a.y)/d.y);}else{if(std::abs(d.x)<=eps)return {};p.x=c&2?r.xmax:r.xmin;p.y+=d.y*((p.x-s.a.x)/d.x);}if(st){++st->mul;++st->div;}if(a){s.a=p;a=bits(p,r);}else{s.b=p;b=bits(p,r);}}return {};}
double signedArea(const Polygon& p){double a=0;if(p.size()<3)return 0;for(size_t i=1;i+1<p.size();++i)a+=cross2(p[i]-p[0],p[i+1]-p[0]);return a/2;}
bool regionContains(const Region& r,Point p){bool in=false;for(auto& poly:r)for(size_t i=0;i<poly.size();++i){auto a=poly[i],b=poly[(i+1)%poly.size()];if((a.y>p.y)!=(b.y>p.y)&&p.x<a.x+(b.x-a.x)*(p.y-a.y)/(b.y-a.y))in=!in;}return in;}
struct Edge{Point a,b;std::vector<double> t{0,1};};
static void add(Edge& e,Point p){auto d=e.b-e.a;double l=len(d);if(l<=eps)return;double t=dot(p-e.a,d)/(l*l);if(t>=-eps/l&&t<=1+eps/l&&std::abs(cross2(d,p-e.a))/l<=eps)e.t.push_back(std::clamp(t,0.,1.));}
static void intersect(Edge& a,Edge& b){auto u=a.b-a.a,v=b.b-b.a,w=b.a-a.a;double l=len(u),m=len(v),det=cross2(u,v);if(l<=eps||m<=eps)return;if(std::abs(det)<=eps*std::max(l,m)){if(std::abs(cross2(u,w))/l<=eps){add(a,b.a);add(a,b.b);add(b,a.a);add(b,a.b);}return;}double t=cross2(w,v)/det,s=cross2(w,u)/det;if(t>=-eps/l&&t<=1+eps/l&&s>=-eps/m&&s<=1+eps/m){a.t.push_back(std::clamp(t,0.,1.));b.t.push_back(std::clamp(s,0.,1.));}}
static double distance(Point p,const Edge& e){auto d=e.b-e.a;double dd=dot(d,d);return len(p-(e.a+d*(dd<=eps*eps?0:std::clamp(dot(p-e.a,d)/dd,0.,1.))));}
// Generalized Weiler–Atherton contour traversal: split both boundary lists at
// mutual and self intersections, retain arcs with intersection interior on
// the left, and switch between lists at common vertices. Even-odd fill.
Region weilerAtherton(const Region& subject,const Region& window){
 std::vector<Edge> edges;for(auto r:{&subject,&window})for(auto& p:*r)for(size_t i=0;i<p.size();++i)if(!near(p[i],p[(i+1)%p.size()]))edges.push_back({p[i],p[(i+1)%p.size()]});
 // Bound work before the quadratic intersection pass and before tracing fragments.
 // Reject excessive complexity explicitly instead of hanging the GUI.
 if(edges.size()>3000)throw std::runtime_error("Слишком сложная область: более 3000 рёбер в паре фигур");
 for(size_t i=0;i<edges.size();++i)for(size_t j=i+1;j<edges.size();++j)intersect(edges[i],edges[j]);
 size_t fragments=0;for(auto& e:edges){auto d=e.b-e.a;double l=len(d);std::sort(e.t.begin(),e.t.end());e.t.erase(std::unique(e.t.begin(),e.t.end(),[&](double a,double b){return std::abs(a-b)*l<=eps;}),e.t.end());fragments+=e.t.size()-1;}
 if(fragments>15000||double(fragments)*edges.size()>20000000)throw std::runtime_error("Слишком много пересечений рёбер. Упростите многоугольники.");
 std::vector<Point> nodes;struct Arc{size_t a,b;bool used=false;};std::vector<Arc> arcs;std::vector<std::vector<size_t>> outgoing;
 auto vertex=[&](Point p){for(size_t i=0;i<nodes.size();++i)if(near(nodes[i],p))return i;nodes.push_back(p);outgoing.emplace_back();return nodes.size()-1;};
 auto in=[&](Point p){return regionContains(subject,p)&&regionContains(window,p);};
 for(auto& e:edges){auto d=e.b-e.a;double l=len(d);std::sort(e.t.begin(),e.t.end());e.t.erase(std::unique(e.t.begin(),e.t.end(),[&](double a,double b){return std::abs(a-b)*l<=eps;}),e.t.end());for(size_t j=1;j<e.t.size();++j){Point a=e.a+d*e.t[j-1],b=e.a+d*e.t[j],m=(a+b)*.5;double size=len(b-a);if(size<=eps)continue;Point normal{-(b.y-a.y)/size,(b.x-a.x)/size};double delta=size*.1;for(auto& other:edges){double dist=distance(m,other);if(dist>eps)delta=std::min(delta,dist*.25);}if(delta<=std::numeric_limits<double>::epsilon()*std::max({1.,std::abs(m.x),std::abs(m.y)}))continue;bool left=in(m+normal*delta),right=in(m-normal*delta);if(left==right)continue;if(!left)std::swap(a,b);auto u=vertex(a),v=vertex(b);if(u==v)continue;bool duplicate=false;for(auto k:outgoing[u])if(arcs[k].b==v)duplicate=true;if(!duplicate){outgoing[u].push_back(arcs.size());arcs.push_back({u,v});}}}
 Region result;constexpr double tau=6.283185307179586;for(size_t i=0;i<arcs.size();++i){if(arcs[i].used)continue;Polygon p;size_t k=i;bool closed=false;for(size_t count=0;count<=arcs.size();++count){auto& a=arcs[k];if(a.used)break;a.used=true;p.push_back(nodes[a.a]);if(a.b==arcs[i].a){closed=true;break;}Point back=nodes[a.a]-nodes[a.b];double angle=std::atan2(back.y,back.x),best=tau+1;size_t next=arcs.size();for(auto cand:outgoing[a.b]){if(arcs[cand].used)continue;auto d=nodes[arcs[cand].b]-nodes[a.b];double turn=std::fmod(angle-std::atan2(d.y,d.x)+tau,tau);if(turn<best){best=turn;next=cand;}}if(next==arcs.size())break;k=next;}if(closed&&p.size()>=3&&std::abs(signedArea(p))>eps*eps)result.push_back(std::move(p));}return result;
}
}
