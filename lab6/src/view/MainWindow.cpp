#include "MainWindow.h"
#include "SceneWidget.h"
#include <QApplication>
#include <QClipboard>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenuBar>
#include <QMenu>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStatusBar>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QLocale>
#include <cmath>
#include <algorithm>
#include <QSpinBox>
#include <QCheckBox>
#include <QMessageBox>
#include <QButtonGroup>
#include <limits>
#include <stdexcept>

namespace {
lab::Vec3 read(const std::array<QDoubleSpinBox *, 3> &s) {
    return {s[0]->value(), s[1]->value(), s[2]->value()};
}
void write(const std::array<QDoubleSpinBox *, 3> &s, lab::Vec3 v) {
    s[0]->setValue(v.x);
    s[1]->setValue(v.y);
    s[2]->setValue(v.z);
}
QLabel *hint(const QString &text) {
    auto *label = new QLabel(text);
    label->setWordWrap(true);
    label->setStyleSheet("color: #53657a; font-size: 9pt; font-weight: normal;");
    return label;
}
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("TransformLab");
    resize(1460, 900);
    setMinimumSize(1040, 700);
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background: #f4f7fb; color: #243247; font-family: 'Segoe UI'; font-size: 10pt; }"
        "QGroupBox { background: #ffffff; border: 1px solid #dce4ee; border-radius: 12px; margin-top: 12px; padding: 11px 9px 9px; font-weight: 600; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; color: #344861; }"
        "QGroupBox QLabel { background: transparent; }"
        "QDoubleSpinBox, QSpinBox { background: white; border: 1px solid #d4deea; border-radius: 6px; padding: 6px 3px; min-height: 23px; selection-background-color: #2878d0; }"
        "QDoubleSpinBox:focus { border: 1px solid #438ee0; }"
        "QPushButton { background: #2878d0; color: white; border: none; border-radius: 8px; padding: 9px 12px; font-weight: 600; }"
        "QPushButton:checked { background: #16794c; } QPushButton:hover { background: #1f69bb; } QPushButton:pressed { background: #19599f; }"
        "QPushButton#secondary { background: #eaf1f8; color: #31506f; } QPushButton#secondary:hover { background: #dce8f4; }"
        "QScrollArea { border: none; background: transparent; }"
        "QTableWidget { background: white; gridline-color: #dce4ee; border: 1px solid #dce4ee; alternate-background-color: #f4f7fb; }"
        "QStatusBar { background: #ffffff; border-top: 1px solid #dce4ee; color: #53657a; }"));

    auto *root = new QWidget(this);
    auto *layout = new QVBoxLayout(root);
    layout->setContentsMargins(14, 14, 14, 10);
    layout->setSpacing(10);
    auto *header = new QHBoxLayout;
    auto *title = new QLabel("TransformLab");
    title->setStyleSheet("font-size: 20pt; font-weight: 700; color: #1d3552;");
    header->addWidget(title);
    header->addStretch();
    layout->addLayout(header);

    auto *splitter = new QSplitter(Qt::Horizontal);
    splitter->setChildrenCollapsible(false);
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setMinimumWidth(290);
    scroll->setMaximumWidth(400);
    auto *panel = new QWidget;
    auto *side = new QVBoxLayout(panel);
    side->setContentsMargins(0, 0, 6, 0);
    side->setSpacing(7);

    auto *object = new QGroupBox("Объект");
    auto *ol = new QHBoxLayout(object);
    letterButton_ = new QPushButton("Буква Р");
    partButton_ = new QPushButton("Деталь");
    auto *buttons = new QButtonGroup(this);
    for (auto *button : {letterButton_, partButton_}) {
        button->setCheckable(true); buttons->addButton(button); ol->addWidget(button);
    }
    letterButton_->setChecked(true);
    side->addWidget(object);
    generator_ = new QGroupBox("Генерация детали");
    auto *gl = new QVBoxLayout(generator_);
    seed_ = new QSpinBox; seed_->setRange(std::numeric_limits<int>::min(),std::numeric_limits<int>::max()); seed_->setValue(42);
    auto *sr = new QHBoxLayout; sr->addWidget(new QLabel("Seed")); sr->addWidget(seed_,1); gl->addLayout(sr);
    detail_ = new QSpinBox; detail_->setRange(0,3);
    auto *dr = new QHBoxLayout; dr->addWidget(new QLabel("Детализация")); dr->addWidget(detail_,1); gl->addLayout(dr);
    auto *generateButton = new QPushButton("Сгенерировать"); gl->addWidget(generateButton);
    partInfo_ = hint(""); gl->addWidget(partInfo_);
    side->addWidget(generator_);
    generator_->hide();

    auto *scaleGroup = new QGroupBox("Масштабирование");
    auto *sl = new QVBoxLayout(scaleGroup);
    scale_ = addTriple(sl, current_.scale, -20, 20);
    sl->addWidget(hint("|s| ≥ 0,1. Отрицательные значения отражают объект."));
    side->addWidget(scaleGroup);
    auto *shiftGroup = new QGroupBox("Перенос");
    auto *tl = new QVBoxLayout(shiftGroup);
    shift_ = addTriple(tl, current_.shift, -10000, 10000);
    side->addWidget(shiftGroup);
    auto *eulerGroup = new QGroupBox("Поворот вокруг Ox, Oy, Oz (°)");
    auto *el = new QVBoxLayout(eulerGroup);
    euler_ = addTriple(el, {}, -360, 360);
    side->addWidget(eulerGroup);
    auto *rotationGroup = new QGroupBox("Вращение вокруг оси P1P2");
    auto *rl = new QVBoxLayout(rotationGroup);
    rl->addWidget(hint("Первая точка P1"));
    p1_ = addTriple(rl, current_.p1, -10000, 10000);
    rl->addWidget(hint("Вторая точка P2"));
    p2_ = addTriple(rl, current_.p2, -10000, 10000);
    auto *angleRow = new QHBoxLayout;
    angleRow->addWidget(new QLabel("Угол, °"));
    angle_ = spin(-360, 360, 0, 4);
    angleRow->addWidget(angle_, 1); rl->addLayout(angleRow);
    rl->addWidget(hint("P1 и P2 должны различаться. Шаг полей — 0,1."));
    side->addWidget(rotationGroup);
    auto *reset = new QPushButton("Сброс преобразований"); side->addWidget(reset);
    auto *camera = new QGroupBox("Камера · орбитальный вид");
    auto *cl = new QVBoxLayout(camera);
    auto cameraField = [&](const QString &name,double lo,double hi,double val) {
        auto *r=new QHBoxLayout; r->addWidget(new QLabel(name)); auto *b=spin(lo,hi,val,3); r->addWidget(b,1); cl->addLayout(r); return b;
    };
    azimuth_=cameraField("Азимут, °",-180,180,32);
    elevation_=cameraField("Угол высоты, °",-85,85,25);
    distance_=cameraField("Расстояние",0.1,100000,15);
    height_=cameraField("Высота над целью",-100000,100000,15*std::sin(25*3.141592653589793/180));
    fov_=cameraField("FOV, °",20,100,45);
    cameraInfo_=hint(""); cl->addWidget(cameraInfo_);
    auto *cameraReset = new QPushButton("Сброс камеры"); cameraReset->setObjectName("secondary"); cl->addWidget(cameraReset);
    cl->addWidget(hint("ЛКМ — облет, колесо — приближение. Цель — центр габаритов объекта. Вертикаль — Y."));
    side->addWidget(camera);
    lighting_=new QGroupBox("Освещение и отображение");
    auto *ll=new QVBoxLayout(lighting_);
    ll->addWidget(hint("Положение точечного источника света"));
    light_=addTriple(ll,{-200,300,400},-100000,100000);
    wire_=new QCheckBox("Каркас вместо поверхности"); ll->addWidget(wire_);
    side->addWidget(lighting_); lighting_->hide();
    warning_ = new QLabel;
    warning_->setWordWrap(true);
    warning_->setStyleSheet("color: #b23c3c; background: #fff3f2; border-radius: 6px; padding: 7px;");
    warning_->hide();
    side->addWidget(warning_);
    side->addStretch();
    scroll->setWidget(panel);
    splitter->addWidget(scroll);

    auto *center = new QWidget;
    auto *centerLayout = new QVBoxLayout(center);
    centerLayout->setContentsMargins(0, 0, 0, 0);
    centerLayout->setSpacing(7);
    space_ = new SceneWidget(SceneWidget::View::Space);
    centerLayout->addWidget(space_, 1);
    diagnostics_=hint(""); diagnostics_->setStyleSheet("background: white; color: #344861; padding: 5px;"); centerLayout->addWidget(diagnostics_);
    auto *matrixGroup = new QGroupBox("Итоговая матрица преобразования M (4 × 4)");
    auto *ml = new QVBoxLayout(matrixGroup);
    matrix_ = new QTableWidget(4, 4);
    matrix_->horizontalHeader()->hide();
    matrix_->verticalHeader()->hide();
    matrix_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    matrix_->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    matrix_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    matrix_->setSelectionMode(QAbstractItemView::NoSelection);
    matrix_->setFocusPolicy(Qt::NoFocus);
    matrix_->setFixedHeight(112);
    matrix_->setAlternatingRowColors(true);
    matrix_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    matrix_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            auto *item = new QTableWidgetItem;
            item->setTextAlignment(Qt::AlignCenter);
            matrix_->setItem(i, j, item);
        }
    }
    ml->addWidget(matrix_);
    auto *matrixRow = new QHBoxLayout;
    auto *copy = new QPushButton("Копировать");
    copy->setObjectName("secondary");
    matrixRow->addWidget(copy);
    ml->addLayout(matrixRow);
    centerLayout->addWidget(matrixGroup);
    splitter->addWidget(center);

    auto *projections = new QWidget;
    auto *pl = new QVBoxLayout(projections);
    pl->setContentsMargins(0, 0, 0, 0);
    pl->setSpacing(7);
    xy_ = new SceneWidget(SceneWidget::View::XY);
    xz_ = new SceneWidget(SceneWidget::View::XZ);
    yz_ = new SceneWidget(SceneWidget::View::YZ);
    pl->addWidget(xy_, 1);
    pl->addWidget(xz_, 1);
    pl->addWidget(yz_, 1);
    splitter->addWidget(projections);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 3);
    splitter->setStretchFactor(2, 1);
    splitter->setSizes({325, 750, 335});
    layout->addWidget(splitter, 1);
    setCentralWidget(root);

    for (const auto &triple : {scale_,shift_,euler_,p1_,p2_,light_}) { connectTriple(triple); }
    connect(angle_, &QDoubleSpinBox::valueChanged, this, [this](double) { updateModel(); });
    connect(angle_->findChild<QLineEdit *>(), &QLineEdit::textChanged, this, [this](const QString &) { updateModel(); });
    connect(reset,&QPushButton::clicked,this,[this]{setParameters({});});
    connect(cameraReset,&QPushButton::clicked,this,[this]{resetCamera();});
    connect(copy,&QPushButton::clicked,this,[this]{copyMatrix();});
    connect(letterButton_,&QPushButton::clicked,this,[this]{selectObject(false);});
    connect(partButton_,&QPushButton::clicked,this,[this]{selectObject(true);});
    connect(generateButton,&QPushButton::clicked,this,[this]{generate();});
    connect(wire_,&QCheckBox::toggled,this,[this]{updateModel();});
    for (auto *b : {azimuth_,elevation_,distance_,fov_}) {
        connect(b,&QDoubleSpinBox::valueChanged,this,[this](double){
            if(cameraSync_) { return; }
            setCamera({azimuth_->value(),elevation_->value(),distance_->value(),fov_->value()});
        });
    }
    connect(height_,&QDoubleSpinBox::valueChanged,this,[this](double value){
        if(cameraSync_) { return; }
        auto c=camera_; c.elevation=std::asin(std::clamp(value/c.distance,-0.996194698,0.996194698))*180/3.141592653589793;
        setCamera(c);
    });
    for(auto *b:{azimuth_,elevation_,distance_,height_,fov_}) {
        connect(b->findChild<QLineEdit *>(),&QLineEdit::textChanged,this,[this,b](const QString &){
            if(cameraSync_) { return; }
            b->setStyleSheet(b->hasAcceptableInput()?"":"QDoubleSpinBox { border: 1px solid #ca424b; }");
            if(!b->hasAcceptableInput()) { statusBar()->showMessage("Некорректный параметр камеры. Сохранено последнее допустимое значение."); }
        });
    }
    space_->cameraChanged=[this](CameraSettings c){setCamera(c);};
    auto *menu=menuBar()->addMenu("Объект");
    menu->addAction("Сброс преобразований",this,[this]{setParameters({});});
    menu->addAction("Сброс камеры",this,[this]{resetCamera();});
    updateModel(); resetCamera();
}

QDoubleSpinBox *MainWindow::spin(double min, double max, double value, int decimals) {
    auto *box = new QDoubleSpinBox;
    box->setLocale(QLocale::c());
    box->setDecimals(decimals);
    box->setRange(min, max);
    box->setSingleStep(0.1);
    box->setKeyboardTracking(true);
    box->setCorrectionMode(QAbstractSpinBox::CorrectToPreviousValue);
    box->setValue(value);
    box->setMinimumWidth(77);
    box->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    box->setToolTip(QString("Диапазон: %1 … %2. Шаг: 0,1. Десятичный разделитель — точка.").arg(min).arg(max));
    return box;
}

MainWindow::Triple MainWindow::addTriple(QVBoxLayout *layout, lab::Vec3 value, double min, double max, int decimals) {
    Triple result{};
    const std::array<double, 3> values{value.x, value.y, value.z};
    const std::array<QString, 3> colors{"#ca424b", "#22915e", "#2878d0"};
    auto *row = new QHBoxLayout;
    row->setSpacing(5);
    for (int i = 0; i < 3; ++i) {
        auto *column = new QVBoxLayout;
        column->setSpacing(2);
        auto *label = new QLabel(QString("XYZ").mid(i, 1));
        label->setStyleSheet("color: " + colors[i] + "; font-weight: 600;");
        label->setAlignment(Qt::AlignCenter);
        result[i] = spin(min, max, values[i], decimals);
        column->addWidget(label);
        column->addWidget(result[i]);
        row->addLayout(column, 1);
    }
    layout->addLayout(row);
    return result;
}

void MainWindow::connectTriple(const Triple &inputs) {
    for (auto *box : inputs) {
        connect(box, &QDoubleSpinBox::valueChanged, this, [this](double) { updateModel(); });
        connect(box->findChild<QLineEdit *>(), &QLineEdit::textChanged, this, [this](const QString &) { updateModel(); });
    }
}

void MainWindow::setParameters(const lab::ModelParameters &p) {
    syncing_=true;
    for(auto *b:light_) { if(!b->hasAcceptableInput()) { write(light_,currentLight_); break; } }
    write(scale_,p.scale); write(shift_,p.shift); write(euler_,p.euler); write(p1_,p.p1); write(p2_,p.p2); angle_->setValue(p.angle);
    syncing_=false; updateModel();
}
void MainWindow::updateModel() {
    if(syncing_) { return; }
    auto reject=[this](const QString &text){warning_->setText(text); warning_->show(); statusBar()->showMessage(text+" Последнее корректное состояние сохранено.");};
    bool ok=angle_->hasAcceptableInput();
    for(const auto &triple:{scale_,shift_,euler_,p1_,p2_}) {
        for(auto *b:triple) {
            bool v=b->hasAcceptableInput(); b->setStyleSheet(v?"":"QDoubleSpinBox { border: 1px solid #ca424b; }"); ok=ok&&v;
        }
    }
    if(showPart_) {
        for(auto *b:light_) {
            bool v=b->hasAcceptableInput(); b->setStyleSheet(v?"":"QDoubleSpinBox { border: 1px solid #ca424b; }"); ok=ok&&v;
        }
    }
    if(!ok) { reject("Введите корректные числовые значения."); return; }
    lab::ModelParameters params{read(scale_),read(shift_),read(euler_),read(p1_),read(p2_),angle_->value()};
    if(lab::length(params.p2-params.p1)<1e-9) { for(auto *b:p2_) { b->setStyleSheet("QDoubleSpinBox { border: 1px solid #ca424b; }"); } reject("Точки P1 и P2 не должны совпадать."); return; }
    if(!lab::valid(params)) { for(auto *b:scale_) { if(std::abs(b->value())<0.1) { b->setStyleSheet("QDoubleSpinBox { border: 1px solid #ca424b; }"); } } reject("Модуль каждого коэффициента масштаба должен быть не меньше 0,1."); return; }
    current_=params; if(showPart_) { currentLight_=read(light_); } warning_->hide();
    const auto m=lab::modelMatrix(current_);
    const auto points=showPart_?lab::transformed(part_,m):lab::transformed(letter_,m);
    const auto &edges=showPart_?part_.edges:letter_.edges;
    const auto a=params.p1+params.shift,b=params.p2+params.shift;
    for(auto *view:{space_,xy_,xz_,yz_}) { view->setScene(points,edges,showPart_?&part_:nullptr,a,b,currentLight_,lab::determinant3(m)<0,wire_->isChecked()); }
    if(showPart_) {
        auto d=lab::diagnose(part_,points);
        diagnostics_->setText(QString("V = %1   E = %2   F = %3   V − E + F = %4 (%5)\nЦентр вершин: (%6; %7; %8)   Площадь: %9")
            .arg(qulonglong(d.vertices)).arg(qulonglong(d.edges)).arg(qulonglong(d.faces)).arg(qlonglong(d.euler)).arg(d.closed&&d.euler==0?"OK":"ошибка")
            .arg(d.center.x,0,'f',3).arg(d.center.y,0,'f',3).arg(d.center.z,0,'f',3).arg(d.area,0,'f',3));
        const auto &p=part_.parameters;
        partInfo_->setText(QString("N = %1; M = %2; Rout = %3; Rin = %4\nrhole = %5; Δx = %6; Δy = %7\nH = %8; twist = %9°; taper = %10")
            .arg(p.teeth).arg(p.holeSides).arg(p.outer).arg(p.inner,0,'f',2).arg(p.hole,0,'f',2).arg(p.dx,0,'f',2).arg(p.dy,0,'f',2).arg(p.height,0,'f',2).arg(p.twist,0,'f',2).arg(p.taper,0,'f',3));
    } else {
        diagnostics_->setText(QString("Каркас буквы Р · %1 вершин · %2 рёбер").arg(qulonglong(points.size())).arg(qulonglong(edges.size())));
    }
    for(int i=0;i<4;++i) {
        for(int j=0;j<4;++j) { matrix_->item(i,j)->setText(QString::number(std::abs(m.m[i][j])<0.0000005?0:m.m[i][j],'f',6)); }
    }
    setCamera(camera_);
    statusBar()->showMessage("Все четыре вида синхронизированы");
}
void MainWindow::selectObject(bool part) {
    if(showPart_==part) { return; }
    showPart_=part; letterButton_->setChecked(!part); partButton_->setChecked(part);
    generator_->setVisible(part); lighting_->setVisible(part);
    syncing_=true; write(light_,currentLight_); syncing_=false;
    setParameters({}); resetCamera();
}
void MainWindow::generate() {
    if(!seed_->hasAcceptableInput()||!detail_->hasAcceptableInput()) { QMessageBox::warning(this,"Генерация","Введите целочисленный Seed и детализацию от 0 до 3."); return; }
    try {
        auto next=lab::makePart(static_cast<std::uint32_t>(seed_->value()),detail_->value());
        auto d=lab::diagnose(next,lab::transformed(next,lab::Mat4::identity()));
        if(!d.closed||d.euler!=0) { throw std::runtime_error("Topology validation failed"); }
        part_=std::move(next);
        if(showPart_) {
            syncing_=true; write(light_,currentLight_); syncing_=false;
            setParameters({}); resetCamera();
        } else { selectObject(true); }
    } catch(const std::exception &e) { QMessageBox::warning(this,"Генерация",QString::fromUtf8(e.what())); }
}
void MainWindow::setCamera(CameraSettings c) {
    cameraSync_=true;
    c.distance=std::clamp(c.distance,0.1,100000.0); c.elevation=std::clamp(c.elevation,-85.0,85.0);
    camera_=c; azimuth_->setValue(c.azimuth); elevation_->setValue(c.elevation); distance_->setValue(c.distance); fov_->setValue(c.fov);
    const double limit=c.distance*std::sin(85*3.141592653589793/180);
    height_->setRange(-limit,limit); height_->setValue(c.distance*std::sin(c.elevation*3.141592653589793/180));
    space_->setCamera(c); const auto eye=space_->eye();
    cameraInfo_->setText(QString("Eye: (%1; %2; %3)").arg(eye.x,0,'f',2).arg(eye.y,0,'f',2).arg(eye.z,0,'f',2));
    for(auto *b:{azimuth_,elevation_,distance_,height_,fov_}) { b->setStyleSheet(""); }
    cameraSync_=false;
}
void MainWindow::resetCamera() { setCamera(space_->fittedCamera()); }
void MainWindow::copyMatrix() {
    const auto m=lab::modelMatrix(current_); QString text;
    for(int i=0;i<4;++i) { for(int j=0;j<4;++j) { if(j) { text+='\t'; } text+=QString::number(m.m[i][j],'f',6); } text+='\n'; }
    QApplication::clipboard()->setText(text); statusBar()->showMessage("Матрица скопирована",3000);
}
