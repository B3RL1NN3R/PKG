#pragma once
#include "model/PartMesh.h"
#include <cstdint>

namespace lab {
struct ScreenPoint {
    double x=0,y=0,z=0;
    Vec3 objectOverW{};
    double invW=1;
};
struct Texture {
    int width=0,height=0;
    std::vector<std::uint32_t> pixels;
    bool valid() const {
        return width>0 && height>0 && pixels.size()==static_cast<std::size_t>(width)*height;
    }
};
struct Frame {
    int width=0,height=0;
    std::vector<std::uint32_t> pixels;
    std::vector<double> depth;
    Frame(int w,int h);
    void triangle(ScreenPoint a,ScreenPoint b,ScreenPoint c,std::uint32_t color,
                  const Texture *texture=nullptr,int textureAxis=2,double intensity=1.0);
};
// Clip a line in homogeneous clip space, including the near plane.
bool clipLine(Vec4 &a,Vec4 &b);
ScreenPoint screen(Vec4 p,int width,int height);
Frame render(const PartMesh &mesh,const std::vector<Vec3> &world,const Mat4 &viewProjection,
             Vec3 eye,Vec3 light,bool mirrored,int width,int height,bool culling=true,bool orthographic=false,
             const Texture *texture=nullptr);
}
