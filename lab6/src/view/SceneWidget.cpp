#include "SceneWidget.h"
#include "render/Rasterizer.h"
#include <QImage>
#include <QCoreApplication>
#include <QDebug>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

namespace {
constexpr double pi=3.14159265358979323846;
const QColor red("#ca424b"),green("#22915e"),blue("#2878d0"),grid("#e9eef4"),ink("#53657a");
const QColor axisColor[]={red,green,blue};
const char *axisName[]={"X","Y","Z"};
lab::Vec3 axis(int i) { return {i==0?1.0:0.0,i==1?1.0:0.0,i==2?1.0:0.0}; }
double niceStep(double x) {
    x=std::max(1e-8,x); double b=std::pow(10.,std::floor(std::log10(x))),r=x/b;
    return b*(r<=1?1:r<=2?2:r<=5?5:10);
}
QString number(double n) { return QString::number(n,'g',4); }
const lab::Texture &steelTexture() {

    static const lab::Texture texture=[] {
        lab::Texture result;
        const QString path=QCoreApplication::applicationDirPath() + "/brushed-steel_albedo.png";
        const QImage image=QImage(path).convertToFormat(QImage::Format_RGB32);
        qDebug() << "Texture path:" << path;
        qDebug() << "Texture loaded:" << !image.isNull();
        qDebug() << "Texture size:" << image.width() << image.height();
        if (image.isNull()) {
            qWarning() << "Cannot load steel texture:" << path;
            return result;
        }
        result.width=image.width();
        result.height=image.height();
        result.pixels.resize(static_cast<std::size_t>(result.width)*result.height);
        for (int y=0;y<result.height;++y) {
            const auto *row=reinterpret_cast<const QRgb *>(image.constScanLine(y));
            for (int x=0;x<result.width;++x) {
                result.pixels[static_cast<std::size_t>(y)*result.width+x]=row[x];
            }
        }
        return result;
    }();
    return texture;
}
}
SceneWidget::SceneWidget(View v,QWidget *parent):QWidget(parent),view_(v) {
    setMinimumSize(v==View::Space?QSize(300,240):QSize(180,130));
    setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    if(v==View::Space) { setCursor(Qt::OpenHandCursor); }
}
void SceneWidget::setScene(const std::vector<lab::Vec3> &p,const std::vector<lab::Edge> &e,
                           const lab::PartMesh *part,lab::Vec3 a,lab::Vec3 b,lab::Vec3 light,bool mirror,bool wire) {
    points_=p; edges_=e; part_=part; p1_=a; p2_=b; light_=light; mirrored_=mirror; wire_=wire;
    if(!p.empty()) {
        auto lo=p.front(),hi=lo;
        for(auto v:p) {
            lo={std::min(lo.x,v.x),std::min(lo.y,v.y),std::min(lo.z,v.z)};
            hi={std::max(hi.x,v.x),std::max(hi.y,v.y),std::max(hi.z,v.z)};
        }
        center_=(lo+hi)*0.5; radius_=std::max(0.01,lab::length(hi-lo)*0.5);
    }
    update();
}
void SceneWidget::setCamera(CameraSettings c) { camera_=c; update(); }
CameraSettings SceneWidget::fittedCamera() const {
    const double aspect=static_cast<double>(std::max(1,width()-16))/std::max(1,height()-57);
    const double half=45*pi/360;
    const double limiting=std::min(half,std::atan(std::tan(half)*aspect));
    return {32,25,std::clamp(radius_*1.15/std::sin(limiting),0.1,100000.0),45};
}
lab::Vec3 SceneWidget::eye() const {
    const double a=camera_.azimuth*pi/180,e=camera_.elevation*pi/180,d=camera_.distance;
    return center_+lab::Vec3{d*std::cos(e)*std::sin(a),d*std::sin(e),d*std::cos(e)*std::cos(a)};
}
void SceneWidget::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(),Qt::white); p.setPen(QColor("#dce4ee")); p.drawRoundedRect(rect().adjusted(0,0,-1,-1),8,8);
    const bool space=view_==View::Space;
    const QString title=space?"3D · Перспектива":view_==View::XY?"Oxy · Вид спереди":view_==View::XZ?"Oxz · Вид сверху":"Oyz · Вид сбоку";
    p.setPen(ink); p.drawText(12,19,title);
    const QRectF viewport(8,27,std::max(1,width()-16),std::max(1,height()-(space?57:47)));
    p.save(); p.setClipRect(viewport); p.translate(viewport.topLeft());
    const double w=viewport.width(),h=viewport.height();
    lab::Mat4 vp; lab::Vec3 cameraEye;
    int ax=0,ay=1;
    double step=1,scale=1,cx=0,cy=0;
    if(space) {
        cameraEye=eye();
        const double near=std::max(0.005,camera_.distance*0.001),far=camera_.distance+radius_*4+lab::length(center_)*2+100;
        vp=lab::perspective(camera_.fov,w/h,near,far)*lab::lookAt(cameraEye,center_,{0,1,0});
    } else {
        if(view_==View::XZ) { ay=2; }
        if(view_==View::YZ) { ax=1; ay=2; }
        double lx=0,hx=0,ly=0,hy=0;
        for(auto v:points_) {
            double x=lab::dot(v,axis(ax)),y=lab::dot(v,axis(ay));
            lx=std::min(lx,x); hx=std::max(hx,x); ly=std::min(ly,y); hy=std::max(hy,y);
        }
        cx=(lx+hx)*0.5; cy=(ly+hy)*0.5;
        scale=std::min(w*0.8/std::max(0.1,hx-lx),h*0.8/std::max(0.1,hy-ly));
        const auto right=axis(ax),up=axis(ay),normal=lab::cross(right,up);
        const double depth=std::max(1.0,radius_+lab::length(center_))*2;
        vp=lab::Mat4::identity();
        vp.m[0]={right.x*2*scale/w,right.y*2*scale/w,right.z*2*scale/w,-cx*2*scale/w};
        vp.m[1]={up.x*2*scale/h,up.y*2*scale/h,up.z*2*scale/h,-cy*2*scale/h};
        vp.m[2]={-normal.x/depth,-normal.y/depth,-normal.z/depth,0};
        cameraEye=normal*depth;
        step=niceStep(34/scale);
    }
    auto clip=[&](lab::Vec3 v){return lab::multiply(vp,{v.x,v.y,v.z,1});};
    auto point=[&](lab::Vec4 v){return QPointF((v.x/v.w+1)*w/2,(1-v.y/v.w)*h/2);};
    auto line=[&](lab::Vec3 a,lab::Vec3 b,const QPen &pen){
        auto u=clip(a),v=clip(b); if(lab::clipLine(u,v)) { p.setPen(pen); p.drawLine(point(u),point(v)); }
    };
    auto label=[&](lab::Vec3 v,const QString &s,QColor color){
        auto a=clip(v); if(a.w>0 && std::abs(a.x)<=a.w && std::abs(a.y)<=a.w && std::abs(a.z)<=a.w) { p.setPen(color); p.drawText(point(a)+QPointF(4,-4),s); }
    };
    if(space) {
        const double span=niceStep(std::max(radius_,camera_.distance*0.5)); step=niceStep(span/6);
        const int n=std::min(18,static_cast<int>(std::ceil(span/step)));
        const double ext=n*step;
        for(int i=-n;i<=n;++i) {
            line({i*step,0,-ext},{i*step,0,ext},QPen(grid));
            line({-ext,0,i*step},{ext,0,i*step},QPen(grid));
        }
        for(int i=0;i<3;++i) {
            line(axis(i)*-ext,axis(i)*ext,QPen(axisColor[i],1.4));
            label(axis(i)*ext,axisName[i],axisColor[i]);
        }
    } else {
        const double xmin=cx-w/(2*scale),xmax=cx+w/(2*scale),ymin=cy-h/(2*scale),ymax=cy+h/(2*scale);
        auto world=[&](double x,double y){return axis(ax)*x+axis(ay)*y;};
        for(double x=std::ceil(xmin/step)*step;x<=xmax;x+=step) { line(world(x,ymin),world(x,ymax),QPen(grid)); }
        for(double y=std::ceil(ymin/step)*step;y<=ymax;y+=step) { line(world(xmin,y),world(xmax,y),QPen(grid)); }
        line(world(xmin,0),world(xmax,0),QPen(axisColor[ax],1.3));
        line(world(0,ymin),world(0,ymax),QPen(axisColor[ay],1.3));
        label(world(xmax-step*0.3,0),axisName[ax],axisColor[ax]); label(world(0,ymax-step*0.3),axisName[ay],axisColor[ay]);
        for(double x=std::ceil(xmin/step)*step;x<xmax;x+=step) { label(world(x,0),number(x),ink); }
        for(double y=std::ceil(ymin/step)*step;y<ymax;y+=step) { if(std::abs(y)>step*0.01) { label(world(0,y),number(y),ink); } }
    }
    if(part_ && !wire_ && !points_.empty()) {
        const double factor=std::min({1.0,1200/w,1000/h});
        const int rw=std::max(1,static_cast<int>(w*factor)),rh=std::max(1,static_cast<int>(h*factor));
        const auto frame=lab::render(*part_,points_,vp,cameraEye,light_,mirrored_,rw,rh,true,!space,&steelTexture());
        const QImage image(reinterpret_cast<const uchar *>(frame.pixels.data()),rw,rh,rw*4,QImage::Format_ARGB32);
        p.drawImage(QRectF(0,0,w,h),image);
    } else {
        for(auto e:edges_) { line(points_[e.a],points_[e.b],QPen(e.connector?QColor("#7198c4"):blue,part_?0.8:1.6)); }
    }
    const auto direction=p2_-p1_;
    const auto u=direction*(1/std::max(1e-12,lab::length(direction)));
    if(space) {
        const double extent=std::max(radius_*1.3,lab::length(direction));
        line(p1_-u*extent,p2_+u*extent,QPen(QColor("#d68a2d"),2,Qt::DashLine));
        label(p1_,"P1",QColor("#d68a2d")); label(p2_,"P2",QColor("#d68a2d"));
        if(part_) { label(light_,"L",QColor("#d68a2d")); }
        // Camera-relative triad stays visible even when the world origin is outside the viewport.
        const auto view=lab::lookAt(cameraEye,center_,{0,1,0});
        const QPointF base(w-46,45);
        for(int i=0;i<3;++i) {
            const QPointF tip=base+QPointF(view.m[0][i]*26,-view.m[1][i]*26);
            p.setPen(QPen(axisColor[i],2)); p.drawLine(base,tip); p.drawText(tip+QPointF(3,-2),axisName[i]);
        }
    }
    p.restore(); p.setPen(ink);
    if(space) { p.drawText(12,height()-11,"ЛКМ: орбита · Колесо: расстояние · Сетка: "+number(step)); }
    else { p.drawText(12,height()-8,"Шаг сетки: "+number(step)); }
}
void SceneWidget::mousePressEvent(QMouseEvent *e) {
    if(view_==View::Space && e->button()==Qt::LeftButton) { dragging_=true; last_=e->position(); setCursor(Qt::ClosedHandCursor); e->accept(); }
}
void SceneWidget::mouseMoveEvent(QMouseEvent *e) {
    if(!dragging_) { return; }
    const auto delta=e->position()-last_; last_=e->position();
    camera_.azimuth=std::remainder(camera_.azimuth-delta.x()*0.5,360.0);
    camera_.elevation=std::clamp(camera_.elevation+delta.y()*0.5,-85.0,85.0);
    if(cameraChanged) { cameraChanged(camera_); } update();
}
void SceneWidget::mouseReleaseEvent(QMouseEvent *e) {
    if(e->button()==Qt::LeftButton) { dragging_=false; setCursor(Qt::OpenHandCursor); }
}
void SceneWidget::wheelEvent(QWheelEvent *e) {
    if(view_!=View::Space) { e->ignore(); return; }
    camera_.distance=std::clamp(camera_.distance*std::pow(0.85,e->angleDelta().y()/120.0),0.1,100000.0);
    if(cameraChanged) { cameraChanged(camera_); } update(); e->accept();
}
