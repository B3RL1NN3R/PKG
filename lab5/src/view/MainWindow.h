#pragma once
#include <QMainWindow>
#include "model/Scene.h"
#include "clipping/SpatialIndex.h"
#include <QElapsedTimer>
class QCheckBox;class QTimer;class QLabel;class QComboBox;class QDoubleSpinBox;class QTextEdit;class QGroupBox;class QPushButton;class ClippingWidget;
class MainWindow final : public QMainWindow {
 Q_OBJECT
public: explicit MainWindow(QWidget* parent=nullptr);
private:
 clip::Scene scene_; clip::Quadtree index_; std::vector<size_t> candidates_; QTimer* animation_; QElapsedTimer frameClock_; int frames_=0; double fps_=0; bool basicPolygon_=false; ClippingWidget* canvas_; QLabel* file_; QLabel* status_; QComboBox* algorithm_; QGroupBox* rectGroup_; QGroupBox* polyGroup_; QTextEdit* vertices_; QDoubleSpinBox* coords_[4]; QDoubleSpinBox* scale_; QPushButton* run_; QPushButton* animate_; QCheckBox* original_; bool ready_=false; bool testScene_=false; bool busy_=false; bool dirty_=false; bool invalidCoords_[4]{};
 void load(); void select(); void apply(); bool recalc(); void moved(double dx,double dy,bool window); void benchmark(); void stress(); void framePainted(); void refreshMotion(); void edited(); void stopMotion(); void configureAlgorithms(); void warn(const QString& title,const QString& message);
};
