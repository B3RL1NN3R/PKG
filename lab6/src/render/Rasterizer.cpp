#include "Rasterizer.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace lab {
namespace {
double plane(Vec4 v,int i) {
    switch(i) {
    case 0:return v.w+v.x; case 1:return v.w-v.x;
    case 2:return v.w+v.y; case 3:return v.w-v.y;
    case 4:return v.w+v.z; default:return v.w-v.z;
    }
}
Vec4 lerp(Vec4 a,Vec4 b,double t) { return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,a.w+(b.w-a.w)*t}; }
double edge(ScreenPoint a,ScreenPoint b,double x,double y) { return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x); }
struct ClipVertex {
    Vec4 position;
    Vec3 object;
};
ClipVertex lerp(ClipVertex a,ClipVertex b,double t) {
    return {lerp(a.position,b.position,t),a.object+(b.object-a.object)*t};
}
std::vector<ClipVertex> clipPolygon(std::vector<ClipVertex> p) {
    for (int i=0;i<6 && !p.empty();++i) {
        std::vector<ClipVertex> out;
        auto a=p.back(); double fa=plane(a.position,i);
        for (auto b:p) {
            double fb=plane(b.position,i);
            if ((fa>=0)!=(fb>=0)) { out.push_back(lerp(a,b,fa/(fa-fb))); }
            if (fb>=0) { out.push_back(b); }
            a=b; fa=fb;
        }
        p=std::move(out);
    }
    return p;
}
ScreenPoint texturedScreen(ClipVertex v,int width,int height) {
    auto result=screen(v.position,width,height);
    result.invW=1.0/v.position.w;
    result.objectOverW=v.object*result.invW;
    return result;
}
constexpr double textureSize=200.0;
std::uint32_t textureColor(const Texture &texture,Vec3 p,int axis,double intensity) {
    double u=(axis==0?p.y:p.x)/textureSize;
    double v=(axis==2?p.y:p.z)/textureSize;
    u-=std::floor(u);
    v-=std::floor(v);
    const int x=std::min(texture.width-1,static_cast<int>(u*texture.width));
    const int y=std::min(texture.height-1,static_cast<int>(v*texture.height));
    const auto texel=texture.pixels[static_cast<std::size_t>(y)*texture.width+x];
    const auto channel=[&](unsigned shift) {
        return static_cast<std::uint32_t>(std::clamp(std::lround(((texel>>shift)&255u)*intensity),0L,255L));
    };
    return 0xff000000u|(channel(16)<<16)|(channel(8)<<8)|channel(0);
}
int dominantAxis(Vec3 n) {
    const double x=std::abs(n.x),y=std::abs(n.y),z=std::abs(n.z);
    return x>=y && x>=z?0:y>=z?1:2;
}
}
Frame::Frame(int w,int h):width(w),height(h),pixels(static_cast<std::size_t>(w)*h,0),depth(pixels.size(),std::numeric_limits<double>::infinity()) {}
void Frame::triangle(ScreenPoint a,ScreenPoint b,ScreenPoint c,std::uint32_t color,
                     const Texture *texture,int textureAxis,double intensity) {
    const bool textured=texture && texture->valid();
    const double area=edge(a,b,c.x,c.y);
    if (std::abs(area)<1e-10) { return; }
    int minX=std::max(0,static_cast<int>(std::floor(std::min({a.x,b.x,c.x}))));
    int maxX=std::min(width-1,static_cast<int>(std::ceil(std::max({a.x,b.x,c.x}))));
    int minY=std::max(0,static_cast<int>(std::floor(std::min({a.y,b.y,c.y}))));
    int maxY=std::min(height-1,static_cast<int>(std::ceil(std::max({a.y,b.y,c.y}))));
    for (int y=minY;y<=maxY;++y) {
        for (int x=minX;x<=maxX;++x) {
            const double u=edge(b,c,x+0.5,y+0.5)/area, v=edge(c,a,x+0.5,y+0.5)/area, w=1-u-v;
            if (u<-1e-10||v<-1e-10||w<-1e-10) { continue; }
            const double z=u*a.z+v*b.z+w*c.z;
            const auto idx=static_cast<std::size_t>(y)*width+x;
            if (z<depth[idx]) {
                auto pixelColor=color;
                if (textured) {
                    const double invW=u*a.invW+v*b.invW+w*c.invW;
                    if (invW<=1e-12) { continue; }
                    const auto object=(a.objectOverW*u+b.objectOverW*v+c.objectOverW*w)*(1.0/invW);
                    pixelColor=textureColor(*texture,object,textureAxis,intensity);
                }
                depth[idx]=z;
                pixels[idx]=pixelColor;
            }
        }
    }
}
bool clipLine(Vec4 &a,Vec4 &b) {
    for (int i=0;i<6;++i) {
        const double fa=plane(a,i),fb=plane(b,i);
        if (fa<0 && fb<0) { return false; }
        if (fa<0) { a=lerp(a,b,fa/(fa-fb)); }
        else if (fb<0) { b=lerp(a,b,fa/(fa-fb)); }
    }
    return a.w>1e-12 && b.w>1e-12;
}
ScreenPoint screen(Vec4 p,int width,int height) {
    return {(p.x/p.w+1)*0.5*width,(1-p.y/p.w)*0.5*height,p.z/p.w};
}
Frame render(const PartMesh &mesh,const std::vector<Vec3> &world,const Mat4 &vp,Vec3 eye,Vec3 light,bool mirrored,int width,int height,bool culling,bool orthographic,const Texture *texture) {
    Frame frame(width,height);
    std::vector<Vec4> clip; clip.reserve(world.size());
    for (auto v:world) { clip.push_back(multiply(vp,{v.x,v.y,v.z,1})); }
    for (auto t:mesh.triangles) {
        auto a=world[t.a],b=world[t.b],c=world[t.c];
        auto normal=cross(b-a,c-a); const double n=length(normal);
        if (n<1e-12) { continue; }
        normal=normal*((mirrored?-1:1)/n);
        const auto center=(a+b+c)*(1.0/3);
        if (culling && dot(normal,orthographic?eye:eye-center)<=0) { continue; }
        const auto l=light-center; const double len=length(l);
        const double diffuse=len>1e-12?std::max(0.0,dot(normal,l)*(1/len)):0;
        const double intensity=0.18+0.82*std::min(1.0,diffuse);
        const auto color=0xff000000u|(static_cast<unsigned>(205*intensity)<<16)
                                    |(static_cast<unsigned>(210*intensity)<<8)
                                    |static_cast<unsigned>(216*intensity);
        const auto object=[&](std::size_t i) {
            const auto v=mesh.vertices[i];
            return Vec3{v.x,v.y,v.z};
        };
        const int textureAxis=dominantAxis(cross(object(t.b)-object(t.a),object(t.c)-object(t.a)));
        auto p=clipPolygon({{clip[t.a],object(t.a)},
                            {clip[t.b],object(t.b)},
                            {clip[t.c],object(t.c)}});
        if (p.size()<3) { continue; }
        for (std::size_t i=1;i+1<p.size();++i) {
            if (p[0].position.w<=1e-12||p[i].position.w<=1e-12||p[i+1].position.w<=1e-12) { continue; }
            frame.triangle(texturedScreen(p[0],width,height),texturedScreen(p[i],width,height),
                           texturedScreen(p[i+1],width,height),color,texture,textureAxis,intensity);
        }
    }
    return frame;
}
}
