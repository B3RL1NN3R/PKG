#pragma once
#include <QWidget>
#include <QPointF>
#include "model/Scene.h"
#include "clipping/SpatialIndex.h"
class ClippingWidget final : public QWidget {
 Q_OBJECT
public:
 explicit ClippingWidget(QWidget* parent=nullptr);
 const clip::Scene* scene=nullptr; const clip::Quadtree* index=nullptr;
 int mode=-1; clip::Rect rectWindow; clip::Polygon polygonWindow;
 std::vector<clip::Segment> visibleSegments; std::vector<clip::Region> visiblePolygons;
 bool hasWindow=false, showOriginal=true;
 void fit();
 void setScale(double s); double scale() const{return scale_;}
signals:
 void scaleChanged(double scale);
 void framePainted();
 void geometryMoved(double dx,double dy,bool window);
protected:
 void paintEvent(QPaintEvent*) override;
 void wheelEvent(QWheelEvent*) override;
 void mousePressEvent(QMouseEvent*) override;
 void mouseMoveEvent(QMouseEvent*) override;
 void mouseReleaseEvent(QMouseEvent*) override;
 void keyPressEvent(QKeyEvent*) override;
private:
 void clampOffset(); QRectF plot() const; QPointF screen(clip::Point p) const;
 double scale_=12; QPointF offset_,last_; int drag_=0;
};
