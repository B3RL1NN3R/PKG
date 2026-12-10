#pragma once
#include "model/PartMesh.h"
#include <QPointF>
#include <QWidget>
#include <functional>

struct CameraSettings {
    double azimuth=32, elevation=25, distance=15, fov=45;
};
class SceneWidget : public QWidget {
public:
    enum class View { Space, XY, XZ, YZ };
    explicit SceneWidget(View view,QWidget *parent=nullptr);
    void setScene(const std::vector<lab::Vec3> &points,const std::vector<lab::Edge> &edges,
                  const lab::PartMesh *part,lab::Vec3 p1,lab::Vec3 p2,lab::Vec3 light,bool mirrored,bool wire);
    void setCamera(CameraSettings settings);
    CameraSettings fittedCamera() const;
    lab::Vec3 eye() const;
    std::function<void(CameraSettings)> cameraChanged;
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void wheelEvent(QWheelEvent *) override;
private:
    View view_;
    std::vector<lab::Vec3> points_;
    std::vector<lab::Edge> edges_;
    const lab::PartMesh *part_=nullptr;
    lab::Vec3 p1_{},p2_{0,1,0},light_{-200,300,400},center_{};
    double radius_=1;
    bool mirrored_=false,wire_=false,dragging_=false;
    CameraSettings camera_;
    QPointF last_;
};
