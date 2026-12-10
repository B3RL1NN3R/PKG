#pragma once
#include "SceneWidget.h"
#include <QMainWindow>
#include <array>

class QDoubleSpinBox;
class QSpinBox;
class QTableWidget;
class QLabel;
class QGroupBox;
class QVBoxLayout;
class QPushButton;
class QCheckBox;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(QWidget *parent=nullptr);
private:
    using Triple=std::array<QDoubleSpinBox *,3>;
    lab::LetterMesh letter_=lab::makeLetter();
    lab::PartMesh part_=lab::makePart(42);
    lab::ModelParameters current_;
    lab::Vec3 currentLight_{-200,300,400};
    Triple scale_{},shift_{},p1_{},p2_{},euler_{},light_{};
    QDoubleSpinBox *angle_=nullptr,*azimuth_=nullptr,*elevation_=nullptr,*distance_=nullptr,*height_=nullptr,*fov_=nullptr;
    QSpinBox *seed_=nullptr,*detail_=nullptr;
    QLabel *warning_=nullptr,*diagnostics_=nullptr,*cameraInfo_=nullptr,*partInfo_=nullptr;
    QTableWidget *matrix_=nullptr;
    QGroupBox *generator_=nullptr,*lighting_=nullptr;
    QPushButton *letterButton_=nullptr,*partButton_=nullptr;
    QCheckBox *wire_=nullptr;
    SceneWidget *space_=nullptr,*xy_=nullptr,*xz_=nullptr,*yz_=nullptr;
    bool syncing_=false,cameraSync_=false,showPart_=false;
    CameraSettings camera_;
    QDoubleSpinBox *spin(double min,double max,double value,int decimals=2);
    Triple addTriple(QVBoxLayout *layout,lab::Vec3 value,double min,double max,int decimals=2);
    void connectTriple(const Triple &inputs);
    void setParameters(const lab::ModelParameters &p);
    void updateModel();
    void selectObject(bool part);
    void generate();
    void resetCamera();
    void setCamera(CameraSettings c);
    void copyMatrix();
};
