#include "MainWindow.h"
#include "ClippingWidget.h"
#include "BenchmarkDialog.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QScrollArea>
#include <QSplitter>
#include <QStatusBar>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QTextEdit>
#include <QFileDialog>
#include <QFileInfo>
#include <QFile>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QScopedValueRollback>
#include <QApplication>
#include <QCursor>
#include <QCheckBox>
#include <QStandardItemModel>
#include <QMenuBar>
#include <QAction>
#include <QKeySequence>
#include <QElapsedTimer>
#include <QTimer>
#include <cmath>
#include <QDialog>
#include <QTextStream>
#include <sstream>
#include <random>
#include <algorithm>
#include <stdexcept>
#include <utility>
namespace {
constexpr double limit = 1e8;
bool inRange(clip::Point p) {
    return std::isfinite(p.x) && std::isfinite(p.y) && std::abs(p.x) <= limit && std::abs(p.y) <= limit;
}
bool canMove(clip::Point p, double dx, double dy) {
    return inRange({p.x + dx, p.y + dy});
}
struct WaitCursor {
    WaitCursor() {
        QApplication::setOverrideCursor(Qt::WaitCursor);
    }
    ~WaitCursor() {
        QApplication::restoreOverrideCursor();
    }
};

// The basic polygon variant accepts only convex figures without holes.
bool basicPolygonsAvailable(const clip::Scene &scene) {
    if (scene.polygons.empty() && scene.regions.empty()) {
        return false;
    }
    for (const auto &p : scene.polygons) {
        if (!clip::convex(p)) {
            return false;
        }
    }
    for (const auto &r : scene.regions) {
        if (r.size() != 1 || !clip::convex(r.front())) {
            return false;
        }
    }
    return true;
}
QString verticesText(const clip::Polygon &p) {
    QString s;
    QTextStream out(&s);
    out.setRealNumberPrecision(12);
    for (auto v : p) {
        out << v.x << ' ' << v.y << '\n';
    }
    return s;
}
} // namespace
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("ClippingLab");
    resize(1320, 860);
    setMinimumSize(980, 680);
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background: #f4f7fb; color: #243247; font-family: 'Segoe UI'; font-size: "
        "10pt; }"
        "QGroupBox { background: #ffffff; border: 1px solid #dce4ee; border-radius: 12px; margin-top: 14px; "
        "padding: 14px 10px 10px 10px; font-weight: 600; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; color: #344861; }"
        "QComboBox, QDoubleSpinBox { background: #ffffff; border: 1px solid #d4deea; border-radius: 8px; "
        "padding: 8px 10px; min-height: 22px; selection-background-color: #2878d0; }"
        "QComboBox { font-weight: 600; }"
        "QComboBox:focus, QDoubleSpinBox:focus { border: 1px solid #438ee0; }"
        "QComboBox QAbstractItemView { background: #ffffff; border: 1px solid #d4deea; "
        "selection-background-color: #e7f0fb; selection-color: #243247; padding: 5px; }"
        "QPushButton { background: #2878d0; color: white; border: none; border-radius: 8px; padding: 10px "
        "12px; font-weight: 600; }"
        "QPushButton:hover { background: #1f69bb; } QPushButton:pressed { background: #19599f; }"
        "QPushButton:disabled { background: #dce4ee; color: #8494a9; border: none; }"
        "QPushButton#motion:checked { background: #16794c; color: white; border: 2px solid #0e5836; padding: "
        "8px 10px; }"
        "QPushButton#motion:checked:hover { background: #11683f; }"
        "QPushButton#secondary { background: #eaf1f8; color: #31506f; } QPushButton#secondary:hover { "
        "background: #dce8f4; }"
        "QScrollArea { border: none; background: transparent; }"
        "QStatusBar { background: #ffffff; border-top: 1px solid #dce4ee; color: #53657a; }"));
    auto *root = new QWidget(this);
    auto *layout = new QVBoxLayout(root);
    layout->setContentsMargins(14, 14, 14, 10);
    layout->setSpacing(10);
    auto *header = new QHBoxLayout;
    auto *title = new QLabel("ClippingLab", root);
    title->setStyleSheet("font-size: 20pt; font-weight: 700; color: #1d3552;");
    header->addWidget(title);
    header->addStretch();
    header->addWidget(new QLabel("Лабораторная работа 5 · Отсечение", root));
    layout->addLayout(header);
    auto *splitter = new QSplitter(Qt::Horizontal, root);
    splitter->setChildrenCollapsible(false);
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setMinimumWidth(290);
    scroll->setMaximumWidth(360);
    auto *panel = new QWidget;
    auto *side = new QVBoxLayout(panel);
    side->setContentsMargins(0, 0, 8, 0);
    side->setSpacing(8);
    auto *fileGroup = new QGroupBox("Исходные данные");
    auto *fl = new QVBoxLayout(fileGroup);
    auto *open = new QPushButton("Выбрать файл…");
    file_ = new QLabel("Файл не выбран");
    file_->setTextFormat(Qt::PlainText);
    file_->setWordWrap(true);
    fl->addWidget(open);
    fl->addWidget(file_);
    side->addWidget(fileGroup);
    connect(open, &QPushButton::clicked, this, &MainWindow::load);
    auto *menu = menuBar()->addMenu("Файл");
    auto *action = menu->addAction("Открыть…");
    action->setShortcut(QKeySequence::Open);
    connect(action, &QAction::triggered, this, &MainWindow::load);
    auto *algGroup = new QGroupBox("Алгоритм отсечения");
    auto *al = new QVBoxLayout(algGroup);
    algorithm_ = new QComboBox;
    algorithm_->addItems({"Выберите алгоритм", "Лианга–Барски", "Сазерленда–Ходжмана", "Уайлера–Атертона"});
    algorithm_->setEnabled(false);
    al->addWidget(algorithm_);
    side->addWidget(algGroup);
    rectGroup_ = new QGroupBox("Прямоугольное окно");
    auto *rf = new QFormLayout(rectGroup_);
    const char *labels[] = {"X min", "Y min", "X max", "Y max"};
    double defaults[] = {-10, -8, 10, 8};
    for (int i = 0; i < 4; ++i) {
        coords_[i] = new QDoubleSpinBox;
        coords_[i]->setDecimals(7);
        coords_[i]->setRange(-1e8, 1e8);
        coords_[i]->setValue(defaults[i]);
        coords_[i]->setKeyboardTracking(false);
        coords_[i]->setToolTip("Допустимые координаты: от −100 000 000 до 100 000 000");
        rf->addRow(labels[i], coords_[i]);
    }
    side->addWidget(rectGroup_);
    rectGroup_->hide();
    polyGroup_ = new QGroupBox("Многоугольник-отсекатель");
    auto *pl = new QVBoxLayout(polyGroup_);
    auto *info = new QLabel("Вершины по порядку, по одной паре X Y на строку.");
    info->setWordWrap(true);
    pl->addWidget(info);
    vertices_ = new QTextEdit;
    vertices_->setPlainText("-10 -8\n10 -8\n12 4\n0 10\n-12 4");
    vertices_->setMinimumHeight(115);
    vertices_->setStyleSheet("QTextEdit {background:white;border:1px solid #d4deea;border-radius:8px;}");
    pl->addWidget(vertices_);
    side->addWidget(polyGroup_);
    polyGroup_->hide();
    run_ = new QPushButton("Выполнить отсечение");
    run_->setEnabled(false);
    run_->setToolTip("Сначала загрузите подходящие фигуры и выберите алгоритм.");
    side->addWidget(run_);
    connect(run_, &QPushButton::clicked, this, &MainWindow::apply);
    auto *vg = new QGroupBox("Масштаб");
    auto *vl = new QVBoxLayout(vg);
    auto *sf = new QFormLayout;
    scale_ = new QDoubleSpinBox;
    scale_->setDecimals(6);
    scale_->setRange(.000001, 10000000);
    scale_->setValue(12);
    scale_->setKeyboardTracking(true);
    sf->addRow("px / единицу", scale_);
    vl->addLayout(sf);
    auto *fit = new QPushButton("Сброс");
    fit->setObjectName("secondary");
    vl->addWidget(fit);
    auto *original = new QCheckBox("Исходные фигуры");
    original_ = original;
    original->setChecked(true);
    vl->addWidget(original);
    side->addWidget(vg);
    auto *testGroup = new QGroupBox("Тест");
    auto *tl = new QVBoxLayout(testGroup);
    auto *stressButton = new QPushButton("500 000 отрезков");
    tl->addWidget(stressButton);
    animate_ = new QPushButton("Движение окна");
    animate_->setObjectName("motion");
    animate_->setCheckable(true);
    animate_->setEnabled(false);
    animate_->setToolTip("Сначала сгенерируйте 500 000 отрезков");
    tl->addWidget(animate_);
    side->addWidget(testGroup);
    side->addStretch();
    scroll->setWidget(panel);
    auto *right = new QWidget;
    auto *rl = new QVBoxLayout(right);
    rl->setContentsMargins(0, 0, 0, 0);
    rl->setSpacing(8);
    auto *legend =
        new QLabel("<span style='color:#8494a9'>● Исходные</span> &nbsp; <span style='color:#e18a25'>● "
                   "Отсекатель</span> &nbsp; <span style='color:#2878d0'>● Видимая часть</span>");
    rl->addWidget(legend);
    canvas_ = new ClippingWidget;
    canvas_->scene = &scene_;
    canvas_->index = &index_;
    rl->addWidget(canvas_, 1);
    splitter->addWidget(scroll);
    splitter->addWidget(right);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({320, 900});
    layout->addWidget(splitter, 1);
    auto *footer = new QHBoxLayout;
    auto *bench = new QPushButton("Бенчмарк");
    bench->setObjectName("secondary");
    footer->addWidget(bench);
    animation_ = new QTimer(this);
    animation_->setTimerType(Qt::PreciseTimer);
    animation_->setInterval(16);
    connect(stressButton, &QPushButton::clicked, this, &MainWindow::stress);
    connect(animate_, &QPushButton::toggled, this, [this](bool on) {
        if (on) {
            if (busy_ || dirty_ || !testScene_ || canvas_->mode != 0 || !canvas_->hasWindow) {
                QSignalBlocker blocker(animate_);
                animate_->setChecked(false);
                refreshMotion();
                status_->setText("Сначала сгенерируйте отрезки и примените корректное окно.");
                return;
            }
            frames_ = 0;
            fps_ = 0;
            frameClock_.restart();
            animation_->start();
            animate_->setText("■ Остановить движение");
            status_->setText("Движение окна · FPS: …");
        } else {
            animation_->stop();
            animate_->setText("Движение окна");
            fps_ = 0;
            frames_ = 0;
            status_->setText("Движение остановлено");
        }
    });
    connect(animation_, &QTimer::timeout, this, [this] {
        if (busy_ || dirty_ || !testScene_ || canvas_->mode != 0 || !canvas_->hasWindow) {
            stopMotion();
            return;
        }
        auto r = canvas_->rectWindow;
        auto extent = index_.extent();
        double dx = std::max(0.5, (extent.xmax - extent.xmin) / 600);
        if (r.xmax + dx > extent.xmax) {
            dx = extent.xmin - r.xmin;
        }
        moved(dx, 0, true);
    });
    connect(canvas_, &ClippingWidget::framePainted, this, &MainWindow::framePainted);
    frameClock_.start();
    footer->addStretch();
    auto *hint = new QLabel("ЛКМ — сдвиг · ПКМ — отсекатель · Shift+ЛКМ — фигуры · Колесо — масштаб");
    hint->setStyleSheet("color:#718096;font-size:9pt;");
    footer->addWidget(hint);
    layout->addLayout(footer);
    setCentralWidget(root);
    status_ = new QLabel("Выберите файл");
    statusBar()->addWidget(status_, 1);
    connect(algorithm_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) {
        animate_->setChecked(false);
        select();
    });
    connect(fit, &QPushButton::clicked, canvas_, &ClippingWidget::fit);
    connect(scale_, qOverload<double>(&QDoubleSpinBox::valueChanged), canvas_, &ClippingWidget::setScale);
    connect(canvas_, &ClippingWidget::scaleChanged, this, [this](double s) {
        if (std::abs(scale_->value() - s) > 0.0000005) {
            QSignalBlocker b(scale_);
            scale_->setValue(s);
        }
    });
    connect(original, &QCheckBox::toggled, this, [this](bool b) {
        canvas_->showOriginal = b;
        canvas_->update();
    });
    connect(canvas_, &ClippingWidget::geometryMoved, this, &MainWindow::moved);
    connect(bench, &QPushButton::clicked, this, &MainWindow::benchmark);
    for (int i = 0; i < 4; ++i) {
        auto *c = coords_[i];
        connect(c, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &MainWindow::edited);
        if (auto *input = c->findChild<QLineEdit *>()) {
            connect(input, &QLineEdit::textEdited, this, [this, i, c](const QString &) {
                invalidCoords_[i] = !c->hasAcceptableInput();
                edited();
            });
        }
    }
    connect(vertices_, &QTextEdit::textChanged, this, &MainWindow::edited);
}
void MainWindow::warn(const QString &title, const QString &message) {
    QMessageBox box(QMessageBox::Warning, title, message, QMessageBox::Ok, this);
    box.setTextFormat(Qt::PlainText);
    box.exec();
}
void MainWindow::stopMotion() {
    animate_->setChecked(false);
    animation_->stop();
}
void MainWindow::configureAlgorithms() {
    auto *model = qobject_cast<QStandardItemModel *>(algorithm_->model());
    if (model) {
        model->item(1)->setEnabled(!scene_.segments.empty());
        model->item(1)->setToolTip("Требуются отрезки");
        model->item(2)->setEnabled(basicPolygonsAvailable(scene_));
        model->item(2)->setToolTip("Требуются выпуклые фигуры без отверстий");
        model->item(3)->setEnabled(!scene_.polygons.empty() || !scene_.regions.empty());
        model->item(3)->setToolTip("Требуются многоугольники");
    }
    algorithm_->setEnabled(ready_);
}
void MainWindow::load() {
    if (busy_) {
        return;
    }
    QScopedValueRollback<bool> lock(busy_, true);
    stopMotion();
    auto name = QFileDialog::getOpenFileName(this, "Выберите исходные данные", QString(),
                                             "Текстовые файлы (*.txt *.dat);;Все файлы (*)");
    if (name.isEmpty()) {
        return;
    }
    QFile f(name);
    if (!f.open(QIODevice::ReadOnly)) {
        warn("Ошибка файла", f.errorString());
        return;
    }
    try {
        WaitCursor wait;
        if (f.size() > 128LL * 1024 * 1024) {
            throw std::runtime_error("Файл превышает 128 МБ. Выберите файл меньшего размера.");
        }
        auto bytes = f.readAll();
        if (f.error() != QFileDevice::NoError) {
            throw std::runtime_error(f.errorString().toStdString());
        }
        if (bytes.startsWith("\xEF\xBB\xBF")) {
            bytes.remove(0, 3);
        }
        std::istringstream input(bytes.toStdString());
        auto next = clip::readScene(input);
        clip::Quadtree nextIndex;
        nextIndex.build(next.segments, 7);
        scene_ = std::move(next);
        index_ = std::move(nextIndex);
    } catch (const std::exception &e) {
        warn("Ошибка файла", QString::fromUtf8(e.what()) + "\nПредыдущая сцена сохранена.");
        return;
    }
    testScene_ = false;
    ready_ = true;
    file_->show();
    file_->setText(QFileInfo(name).fileName() +
                   QString("\nОтрезков: %1 · Многоугольников: %2")
                       .arg(qulonglong(scene_.segments.size()))
                       .arg(qulonglong(scene_.polygons.size() + scene_.regions.size())));
    file_->setToolTip(name);
    configureAlgorithms();
    {
        QSignalBlocker b(algorithm_);
        algorithm_->setCurrentIndex(0);
    }
    select();
    status_->setText("Файл загружен. Выберите алгоритм.");
}
void MainWindow::select() {
    stopMotion();
    int choice = algorithm_->currentIndex();
    if ((choice == 1 && scene_.segments.empty()) || (choice == 2 && !basicPolygonsAvailable(scene_)) ||
        (choice == 3 && scene_.polygons.empty() && scene_.regions.empty())) {
        QSignalBlocker b(algorithm_);
        algorithm_->setCurrentIndex(0);
        choice = 0;
        status_->setText("Алгоритм не подходит для загруженных фигур.");
    }
    basicPolygon_ = choice == 2;
    int mode = choice == 0 ? -1 : choice == 1 ? 0 : 1;
    canvas_->mode = mode;
    canvas_->hasWindow = false;
    dirty_ = false;
    for (auto &invalid : invalidCoords_) {
        invalid = false;
    }
    canvas_->visibleSegments.clear();
    canvas_->visiblePolygons.clear();
    rectGroup_->setVisible(mode == 0);
    polyGroup_->setVisible(mode == 1);
    run_->setEnabled(ready_ && mode >= 0);
    run_->setToolTip(mode >= 0 ? QString("Применить координаты отсекателя")
                               : QString("Сначала выберите подходящий алгоритм"));
    if (mode == 0) {
        auto r = scene_.suggestedRect.value_or(clip::Rect{});
        double v[] = {r.xmin, r.ymin, r.xmax, r.ymax};
        for (int i = 0; i < 4; ++i) {
            QSignalBlocker b(coords_[i]);
            coords_[i]->setValue(v[i]);
        }
    } else if (mode == 1) {
        QSignalBlocker b(vertices_);
        vertices_->setPlainText(verticesText(scene_.suggestedPolygon.value_or(
            clip::Polygon{{-10, -8}, {10, -8}, {12, 4}, {0, 10}, {-12, 4}})));
    }
    refreshMotion();
    status_->setText(mode < 0 ? "Выберите подходящий алгоритм." : "Задайте область отсечения.");
    canvas_->fit();
}
void MainWindow::edited() {
    if (!ready_ || canvas_->mode < 0) {
        return;
    }
    stopMotion();
    dirty_ = true;
    refreshMotion();
    status_->setText("Координаты изменены. Нажмите «Выполнить отсечение».");
}
void MainWindow::apply() {
    if (busy_) {
        return;
    }
    if (!ready_ || canvas_->mode < 0) {
        warn("Отсечение", "Сначала загрузите файл и выберите алгоритм.");
        return;
    }
    QScopedValueRollback<bool> lock(busy_, true);
    stopMotion();
    try {
        if (canvas_->mode == 0) {
            bool invalid = false;
            for (int i = 0; i < 4; ++i) {
                invalid = invalid || invalidCoords_[i] || !coords_[i]->hasAcceptableInput();
                invalidCoords_[i] = false;
            }
            if (invalid) {
                throw std::runtime_error(
                    "Некорректный ввод координат. Проверьте числа в полях (Qt может восстановить последнее "
                    "допустимое значение) и повторите отсечение.");
            }
            clip::Rect r{coords_[0]->value(), coords_[1]->value(), coords_[2]->value(), coords_[3]->value()};
            if (!clip::valid(r)) {
                throw std::runtime_error(
                    "X min и Y min должны быть меньше X max и Y max соответственно (разница больше 10⁻⁷).");
            }
            canvas_->rectWindow = r;
        } else {
            std::istringstream in(vertices_->toPlainText().toStdString());
            auto window = clip::readVertices(in);
            if (basicPolygon_ && !clip::convex(window)) {
                throw std::runtime_error("Для Сазерленда–Ходжмана отсекатель должен быть выпуклым. Для "
                                         "невыпуклого выберите Уайлера–Атертона.");
            }
            canvas_->polygonWindow = std::move(window);
        }
    } catch (const std::exception &e) {
        dirty_ = true;
        refreshMotion();
        warn("Ошибка отсекателя", QString::fromUtf8(e.what()));
        return;
    }
    bool first = !canvas_->hasWindow;
    canvas_->hasWindow = true;
    dirty_ = false;
    if (recalc() && first) {
        canvas_->fit();
    }
    refreshMotion();
    if (testScene_ && canvas_->hasWindow && !animate_->isEnabled() && !dirty_) {
        status_->setText("Окно слишком широкое для движения. Уменьшите его ширину.");
    }
}
bool MainWindow::recalc() {
    if (!canvas_->hasWindow) {
        return false;
    }
    try {
        auto segments = std::move(canvas_->visibleSegments);
        segments.clear();
        auto polygons = std::move(canvas_->visiblePolygons);
        polygons.clear();
        if (canvas_->mode == 0) {
            index_.query(canvas_->rectWindow, candidates_);
            segments.reserve(candidates_.size());
            for (auto i : candidates_) {
                auto v = clip::liangBarsky(scene_.segments[i], canvas_->rectWindow);
                if (v) {
                    segments.push_back(*v);
                }
            }
        } else if (basicPolygon_) {
            double work = 0;
            auto add = [&](const clip::Polygon &p) {
                work += double(p.size()) * canvas_->polygonWindow.size();
                if (work > 30000000) {
                    throw std::runtime_error("Слишком много рёбер для одного отсечения. Разделите исходные "
                                             "фигуры на несколько файлов.");
                }
                auto v = clip::sutherlandHodgman(p, canvas_->polygonWindow);
                if (!v.empty()) {
                    polygons.push_back(clip::Region{std::move(v)});
                }
            };
            for (const auto &p : scene_.polygons) {
                add(p);
            }
            for (const auto &r : scene_.regions) {
                if (r.size() == 1) {
                    add(r.front());
                }
            }
        } else {
            clip::Region window{canvas_->polygonWindow};
            double totalWork = 0;
            auto checkWork = [&](const clip::Region &p) {
                size_t n = window.front().size();
                for (const auto &ring : p) {
                    n += ring.size();
                }
                totalWork += double(n) * n;
                if (totalWork > 30000000) {
                    throw std::runtime_error("Слишком много рёбер для одного отсечения. Разделите исходные "
                                             "фигуры на несколько файлов.");
                }
            };
            auto add = [&](const clip::Region &p) {
                checkWork(p);
                auto v = clip::weilerAtherton(p, window);
                if (v.empty() && p.size() == 1 && clip::convex(p.front()) && clip::convex(window.front())) {
                    auto contact = clip::sutherlandHodgman(p.front(), window.front());
                    if (!contact.empty()) {
                        v.push_back(std::move(contact));
                    }
                }
                if (!v.empty()) {
                    polygons.push_back(std::move(v));
                }
            };
            for (const auto &p : scene_.polygons) {
                add({p});
            }
            for (const auto &p : scene_.regions) {
                add(p);
            }
        }
        canvas_->visibleSegments.swap(segments);
        canvas_->visiblePolygons.swap(polygons);
    } catch (const std::exception &e) {
        stopMotion();
        canvas_->hasWindow = false;
        canvas_->visibleSegments.clear();
        canvas_->visiblePolygons.clear();
        dirty_ = true;
        refreshMotion();
        canvas_->update();
        status_->setText("Отсечение не выполнено.");
        warn("Ошибка отсечения", QString::fromUtf8(e.what()));
        return false;
    }
    if (!animation_->isActive()) {
        status_->setText(dirty_ ? "Координаты изменены. Нажмите «Выполнить отсечение»."
                                : "Отсечение выполнено");
    }
    canvas_->update();
    return true;
}
void MainWindow::moved(double dx, double dy, bool window) {
    if (busy_ || !ready_ || canvas_->mode < 0) {
        return;
    }
    if (!std::isfinite(dx) || !std::isfinite(dy)) {
        return;
    }
    if (dirty_ && window) {
        status_->setText("Сначала примените изменённые координаты.");
        return;
    }
    if (!window && scene_.segments.size() > 20000 && canvas_->mode == 0) {
        status_->setText("Перенос большой базы отключён. Перемещайте окно или систему координат.");
        return;
    }
    auto outOfRange = [&] {
        stopMotion();
        status_->setText("Перемещение невозможно: координаты выходят за пределы ±100 000 000.");
    };
    try {
        if (window) {
            if (!canvas_->hasWindow) {
                return;
            }
            if (canvas_->mode == 0) {
                auto &r = canvas_->rectWindow;
                if (!canMove({r.xmin, r.ymin}, dx, dy) || !canMove({r.xmax, r.ymax}, dx, dy)) {
                    outOfRange();
                    return;
                }
                r.xmin += dx;
                r.xmax += dx;
                r.ymin += dy;
                r.ymax += dy;
                double a[] = {r.xmin, r.ymin, r.xmax, r.ymax};
                for (int i = 0; i < 4; ++i) {
                    QSignalBlocker b(coords_[i]);
                    coords_[i]->setValue(a[i]);
                }
            } else {
                for (auto p : canvas_->polygonWindow) {
                    if (!canMove(p, dx, dy)) {
                        outOfRange();
                        return;
                    }
                }
                for (auto &p : canvas_->polygonWindow) {
                    p.x += dx;
                    p.y += dy;
                }
                QSignalBlocker b(vertices_);
                vertices_->setPlainText(verticesText(canvas_->polygonWindow));
            }
        } else if (canvas_->mode == 0) {
            auto next = scene_.segments;
            for (auto &s : next) {
                if (!canMove(s.a, dx, dy) || !canMove(s.b, dx, dy)) {
                    outOfRange();
                    return;
                }
                s.a.x += dx;
                s.a.y += dy;
                s.b.x += dx;
                s.b.y += dy;
            }
            clip::Quadtree nextIndex;
            nextIndex.build(next, 7);
            scene_.segments.swap(next);
            index_ = std::move(nextIndex);
        } else {
            auto check = [&](const clip::Polygon &v) {
                for (auto p : v) {
                    if (!canMove(p, dx, dy)) {
                        return false;
                    }
                }
                return true;
            };
            for (const auto &v : scene_.polygons) {
                if (!check(v)) {
                    outOfRange();
                    return;
                }
            }
            for (const auto &r : scene_.regions) {
                for (const auto &v : r) {
                    if (!check(v)) {
                        outOfRange();
                        return;
                    }
                }
            }
            auto move = [&](clip::Polygon &v) {
                for (auto &p : v) {
                    p.x += dx;
                    p.y += dy;
                }
            };
            for (auto &v : scene_.polygons) {
                move(v);
            }
            for (auto &r : scene_.regions) {
                for (auto &v : r) {
                    move(v);
                }
            }
        }
        if (canvas_->hasWindow) {
            recalc();
        }
        canvas_->update();
    } catch (const std::exception &e) {
        stopMotion();
        status_->setText("Перемещение не выполнено: " + QString::fromUtf8(e.what()));
    }
}
void MainWindow::framePainted() {
    if (!animation_->isActive()) {
        return;
    }
    ++frames_;
    auto ms = frameClock_.elapsed();
    if (ms >= 1000) {
        fps_ = frames_ * 1000.0 / ms;
        frames_ = 0;
        frameClock_.restart();
        status_->setText(QString("Движение окна · FPS: %1").arg(fps_, 0, 'f', 1));
    }
}
void MainWindow::refreshMotion() {
    const auto r = canvas_->rectWindow;
    const auto extent = index_.extent();
    const bool fits = r.xmax - r.xmin < extent.xmax - extent.xmin - clip::eps;
    const bool enabled = testScene_ && canvas_->mode == 0 && canvas_->hasWindow && !dirty_ && fits;
    if (!enabled) {
        stopMotion();
    }
    animate_->setEnabled(enabled);
    animate_->setToolTip(
        enabled ? QString("Запустить или остановить движение тестового окна")
                : (testScene_ ? (canvas_->hasWindow && !dirty_ && !fits
                                     ? QString("Окно слишком широкое для движения. Уменьшите его ширину.")
                                     : QString("Сначала выполните отсечение прямоугольным окном"))
                              : QString("Сначала сгенерируйте 500 000 отрезков")));
}
void MainWindow::stress() {
    if (busy_) {
        return;
    }
    {
        QScopedValueRollback<bool> lock(busy_, true);
        stopMotion();
        try {
            WaitCursor wait;
            clip::Scene next;
            next.segments = clip::generateSegments(500000);
            next.suggestedRect = clip::Rect{-35, -25, 35, 25};
            clip::Quadtree nextIndex;
            nextIndex.build(next.segments, 7);
            scene_ = std::move(next);
            index_ = std::move(nextIndex);
        } catch (const std::exception &e) {
            warn("Ошибка генерации", QString::fromUtf8(e.what()) + "\nПредыдущая сцена сохранена.");
            return;
        }
        testScene_ = true;
        ready_ = true;
        file_->clear();
        file_->setToolTip(QString());
        file_->hide();
        configureAlgorithms();
        {
            QSignalBlocker b(algorithm_);
            algorithm_->setCurrentIndex(1);
        }
        select();
        original_->setChecked(true);
        canvas_->showOriginal = true;
    } // release the guard before applying the default window
    apply();
}
void MainWindow::benchmark() {
    if (busy_) {
        return;
    }
    QScopedValueRollback<bool> lock(busy_, true);
    stopMotion();
    try {
        BenchmarkDialog dialog(this);
        dialog.exec();
    } catch (const std::exception &e) {
        warn("Ошибка бенчмарка", QString::fromUtf8(e.what()));
    }
}
