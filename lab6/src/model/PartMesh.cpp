#include "PartMesh.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <random>
#include <stdexcept>

namespace lab {
namespace {
constexpr double pi=3.14159265358979323846;
Vec3 xyz(Vec4 v) { return {v.x,v.y,v.z}; }
Vec3 unit(Vec3 p) {
    const double n=length(p);
    if (!(n>1e-12)) { throw std::invalid_argument("Zero vector"); }
    return p*(1/n);
}
using Key=std::pair<std::size_t,std::size_t>;
Key key(std::size_t a,std::size_t b) { return std::minmax(a,b); }
void buildEdges(PartMesh &m) {
    std::map<Key,bool> edges;
    for (auto t:m.triangles) {
        for (auto e:{key(t.a,t.b),key(t.b,t.c),key(t.c,t.a)}) { edges[e]=true; }
    }
    m.edges.clear();
    for (const auto &e:edges) { m.edges.push_back({e.first.first,e.first.second,false}); }
}
void refine(PartMesh &m) {
    std::map<Key,std::size_t> cache;
    auto midpoint=[&](std::size_t a,std::size_t b) {
        const auto k=key(a,b);
        auto it=cache.find(k);
        if (it!=cache.end()) { return it->second; }
        const auto p=(xyz(m.vertices[a])+xyz(m.vertices[b]))*0.5;
        const auto i=m.vertices.size();
        m.vertices.push_back({p.x,p.y,p.z,1});
        cache.emplace(k,i);
        return i;
    };
    std::vector<Triangle> next;
    next.reserve(m.triangles.size()*4);
    for (auto t:m.triangles) {
        auto ab=midpoint(t.a,t.b), bc=midpoint(t.b,t.c), ca=midpoint(t.c,t.a);
        next.insert(next.end(),{{t.a,ab,ca},{ab,t.b,bc},{ca,bc,t.c},{ab,bc,ca}});
    }
    m.triangles=std::move(next);
}
}

PartMesh makePart(std::uint32_t seed,int refinement) {
    if (refinement<0 || refinement>3) { throw std::invalid_argument("Refinement must be 0..3"); }
    std::mt19937 rng(seed);
    auto random=[&](double a,double b) { return a+(b-a)*(static_cast<double>(rng())/4294967296.0); };
    PartMesh m;
    auto &p=m.parameters;
    p.teeth=5+static_cast<int>(rng()%4); p.holeSides=3+static_cast<int>(rng()%4);
    p.outer=100; p.inner=random(55,75); p.hole=random(0.24,0.38)*p.inner;
    const double offset=random(0.04,0.10)*p.inner, phi=random(0,2*pi);
    p.dx=offset*std::cos(phi); p.dy=offset*std::sin(phi);
    p.height=random(40,80); p.twist=random(15,45); p.taper=random(0.75,0.95);
    const int n=2*p.teeth, h=p.holeSides, k=n+h;
    for (int i=0;i<n;++i) {
        const double a=2*pi*i/n, r=i%2?p.inner:p.outer;
        m.vertices.push_back({r*std::cos(a),r*std::sin(a),0,1});
    }
    for (int i=0;i<h;++i) {
        const double a=2*pi*i/h;
        m.vertices.push_back({p.dx+p.hole*std::cos(a),p.dy+p.hole*std::sin(a),0,1});
    }
    const double c=std::cos(p.twist*pi/180), s=std::sin(p.twist*pi/180);
    for (int i=0;i<k;++i) {
        const auto v=m.vertices[i];
        m.vertices.push_back({p.taper*(c*v.x-s*v.y),p.taper*(s*v.x+c*v.y),p.height,1});
    }
    auto add=[&](int a,int b,int c0) { m.triangles.push_back({static_cast<std::size_t>(a),static_cast<std::size_t>(b),static_cast<std::size_t>(c0)}); };
    for (int i=0;i<n;++i) {
        int j=(i+1)%n;
        add(i,j,j+k); add(i,j+k,i+k);
    }
    for (int i=0;i<h;++i) {
        int a=n+i,b=n+(i+1)%h;
        add(a,b+k,b); add(a,a+k,b+k);
    }
    // Angular annulus triangulation: an outer anchor for each inner edge.
    std::vector<double> angles;
    for (int i=0;i<n;++i) {
        const auto v=m.vertices[i];
        double a=std::atan2(v.y-p.dy,v.x-p.dx);
        if (i) { while (a<=angles.back()) { a+=2*pi; } }
        angles.push_back(a);
    }
    auto angleAt=[&](int i) {
        const int mod=(i%n+n)%n;
        return angles[mod]+2*pi*((i-mod)/n);
    };
    std::vector<int> anchors;
    for (int j=0;j<h;++j) {
        const double a=2*pi*(j+0.5)/h;
        int best=-n;
        for (int i=-n;i<2*n;++i) {
            if (std::abs(angleAt(i)-a)<std::abs(angleAt(best)-a)) { best=i; }
        }
        anchors.push_back(best);
    }
    auto cap=[&](int a,int b,int c0) {
        // a,b,c0 are CCW as seen from +Z.
        add(a,c0,b); add(a+k,b+k,c0+k);
    };
    for (int j=0;j<h;++j) {
        const int a=anchors[j], b=j+1<h?anchors[j+1]:anchors[0]+n;
        const int inner=n+(j+1)%h;
        auto outer=[&](int i) { return (i%n+n)%n; };
        cap(outer(a),inner,n+j);
        for (int i=a;i<b;++i) { cap(outer(i),outer(i+1),inner); }
    }
    for (int i=0;i<refinement;++i) { refine(m); }
    buildEdges(m);
    return m;
}

std::vector<Vec3> transformed(const PartMesh &m,const Mat4 &matrix) {
    std::vector<Vec3> out; out.reserve(m.vertices.size());
    for (auto v:m.vertices) { auto p=multiply(matrix,v); out.push_back({p.x,p.y,p.z}); }
    return out;
}
Diagnostics diagnose(const PartMesh &m,const std::vector<Vec3> &p) {
    Diagnostics d; d.vertices=p.size(); d.faces=m.triangles.size();
    std::map<Key,std::pair<int,int>> incidence;
    for (auto t:m.triangles) {
        d.area+=0.5*length(cross(p[t.b]-p[t.a],p[t.c]-p[t.a]));
        for (auto e:{Key{t.a,t.b},Key{t.b,t.c},Key{t.c,t.a}}) {
            auto &v=incidence[key(e.first,e.second)]; ++v.first; v.second+=e.first<e.second?1:-1;
        }
    }
    d.edges=incidence.size();
    d.euler=static_cast<long long>(d.vertices)-static_cast<long long>(d.edges)+static_cast<long long>(d.faces);
    d.closed=!m.triangles.empty() && std::all_of(incidence.begin(),incidence.end(),[](const auto &v){return v.second.first==2 && v.second.second==0;});
    for (auto v:p) { d.center=d.center+v; }
    if (!p.empty()) { d.center=d.center*(1.0/p.size()); }
    return d;
}
Vec4 multiply(const Mat4 &m,Vec4 v) {
    const double a[4]={v.x,v.y,v.z,v.w}; double b[4]={};
    for (int i=0;i<4;++i) { for (int j=0;j<4;++j) { b[i]+=m.m[i][j]*a[j]; } }
    return {b[0],b[1],b[2],b[3]};
}
Mat4 lookAt(Vec3 eye,Vec3 target,Vec3 up) {
    const auto f=unit(target-eye), r=unit(cross(f,up)), u=cross(r,f);
    auto m=Mat4::identity();
    m.m[0]={r.x,r.y,r.z,-dot(r,eye)};
    m.m[1]={u.x,u.y,u.z,-dot(u,eye)};
    m.m[2]={-f.x,-f.y,-f.z,dot(f,eye)};
    return m;
}
Mat4 perspective(double fov,double aspect,double n,double f) {
    if (!(fov>0 && fov<180 && aspect>0 && n>0 && f>n)) { throw std::invalid_argument("Invalid perspective"); }
    const double a=1/std::tan(fov*pi/360);
    Mat4 m;
    m.m[0][0]=a/aspect; m.m[1][1]=a;
    m.m[2][2]=-(f+n)/(f-n); m.m[2][3]=-2*f*n/(f-n); m.m[3][2]=-1;
    return m;
}
bool valid(const ModelParameters &p) {
    auto bounded=[](Vec3 v,double max) { return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&std::abs(v.x)<=max&&std::abs(v.y)<=max&&std::abs(v.z)<=max; };
    return bounded(p.scale,20)&&std::abs(p.scale.x)>=0.1&&std::abs(p.scale.y)>=0.1&&std::abs(p.scale.z)>=0.1&&bounded(p.shift,10000)&&bounded(p.euler,360)&&bounded(p.p1,10000)&&bounded(p.p2,10000)&&length(p.p2-p.p1)>1e-9&&std::isfinite(p.angle)&&std::abs(p.angle)<=360;
}
Mat4 modelMatrix(const ModelParameters &p) {
    if (!valid(p)) { throw std::invalid_argument("Invalid model parameters"); }
    return translation(p.shift)*translation(p.p1)*rotation(p.p2-p.p1,p.angle)*translation(p.p1*-1)*rotation({0,0,1},p.euler.z)*rotation({0,1,0},p.euler.y)*rotation({1,0,0},p.euler.x)*scaling(p.scale);
}
double determinant3(const Mat4 &m) {
    const auto &a=m.m;
    return dot({a[0][0],a[1][0],a[2][0]},cross({a[0][1],a[1][1],a[2][1]},{a[0][2],a[1][2],a[2][2]}));
}
}
