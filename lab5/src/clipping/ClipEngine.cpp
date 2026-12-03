#include "ClipEngine.h"
#include <algorithm>
#include <cmath>
namespace clip {
Point operator+(Point a,Point b){return {a.x+b.x,a.y+b.y};}
Point operator-(Point a,Point b){return {a.x-b.x,a.y-b.y};}
Point operator*(Point a,double t){return {a.x*t,a.y*t};}
bool near(Point a,Point b){return std::abs(a.x-b.x)<=eps && std::abs(a.y-b.y)<=eps;}
bool valid(Rect r){return r.xmax-r.xmin>eps && r.ymax-r.ymin>eps;}
static double cross(Point a,Point b){return a.x*b.y-a.y*b.x;}
static double side(Point a,Point b,Point q){auto d=b-a;return cross(d,q-a)/std::hypot(d.x,d.y);}
static double orientation(const Polygon& p){double a=0;for(size_t i=1;i+1<p.size();++i)a+=cross(p[i]-p[0],p[i+1]-p[0]);return a;}
bool convex(const Polygon& p){if(p.size()<3)return false;double a=orientation(p);if(std::abs(a)<=eps)return false;double sign=a>0?1:-1;for(size_t i=0;i<p.size();++i){auto u=p[i],v=p[(i+1)%p.size()];if(near(u,v))return false;for(size_t j=0;j<p.size();++j){if(j!=i && near(u,p[j]))return false;if(sign*side(u,v,p[j]) < -eps)return false;}}return true;}
bool inside(const Polygon& p,Point q){if(p.size()<3)return false;double sign=orientation(p)>0?1:-1;for(size_t i=0;i<p.size();++i)if(sign*side(p[i],p[(i+1)%p.size()],q)<-eps)return false;return true;}
static unsigned code(Point p,Rect r){return (p.x<r.xmin-eps?1u:0u)|(p.x>r.xmax+eps?2u:0u)|(p.y<r.ymin-eps?4u:0u)|(p.y>r.ymax+eps?8u:0u);}
std::optional<Segment> liangBarsky(Segment s,Rect r,Stats* st){
 if(!valid(r))return {}; // AABB rejection via common outside bits
 if(code(s.a,r)&code(s.b,r)){if(st)++st->rejected;return {};}
 auto d=s.b-s.a; double p[]={-d.x,d.x,-d.y,d.y};double q[]={s.a.x-r.xmin,r.xmax-s.a.x,s.a.y-r.ymin,r.ymax-s.a.y};double lo=0,hi=1;
 for(int i=0;i<4;++i){if(std::abs(p[i])<=eps){if(q[i]<-eps)return {};continue;}double t=q[i]/p[i];if(st)++st->div;if(p[i]<0)lo=std::max(lo,t);else hi=std::min(hi,t);if(lo-hi>eps/std::max({1.0,std::abs(d.x),std::abs(d.y)}))return {};}
 if(lo>hi){double t=std::clamp((lo+hi)/2,0.0,1.0);lo=hi=t;}lo=std::clamp(lo,0.0,1.0);hi=std::clamp(hi,0.0,1.0);if(st)st->mul+=4;return Segment{s.a+d*lo,s.a+d*hi};
}
static void append(Polygon& out,Point p){if(out.empty()||!near(out.back(),p))out.push_back(p);}
Polygon sutherlandHodgman(const Polygon& subject,const Polygon& window){
 if(subject.empty()||window.size()<3)return {};
 Polygon out=subject;double sign=orientation(window)>0?1:-1;
 for(size_t i=0;i<window.size()&&!out.empty();++i){Point a=window[i],b=window[(i+1)%window.size()];Polygon input=std::move(out);out.clear();Point s=input.back();double ds=sign*side(a,b,s);for(Point e:input){double de=sign*side(a,b,e);bool si=ds>=-eps,ei=de>=-eps;if(si!=ei){double den=ds-de;if(std::abs(den)>eps)append(out,s+(e-s)*std::clamp(ds/den,0.0,1.0));else append(out,si?s:e);}if(ei)append(out,e);s=e;ds=de;}if(out.size()>1&&near(out.front(),out.back()))out.pop_back();}
 return out;
}
}
